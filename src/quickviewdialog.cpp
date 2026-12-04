#include "quickviewdialog.h"

#include <QDialogButtonBox>
#include <QFontDatabase>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QMimeDatabase>
#include <QPlainTextEdit>
#include <QResizeEvent>
#include <QShortcut>
#include <QShowEvent>
#include <QStackedWidget>
#include <QVBoxLayout>

#include <KColorScheme>
#include <KFormat>
#include <KJobWidgets>
#include <KLocalizedString>

namespace
{
constexpr qsizetype MaxTextPreviewBytes = 2 * 1024 * 1024; // 2 MiB
}

QuickViewDialog::QuickViewDialog(const QUrl &url, QWidget *parent)
    : QDialog(parent)
    , m_url(url)
{
    const QString displayName = m_url.fileName().isEmpty()
        ? m_url.toDisplayString()
        : m_url.fileName();

    setWindowTitle(i18n("Hurtigvisning — %1", displayName));
    setWindowIcon(QIcon::fromTheme(QStringLiteral("document-preview")));
    resize(840, 620);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(6);

    // Info-bjælke øverst med systemets temafarver
    m_infoLabel = new QLabel(m_url.toDisplayString(), this);
    m_infoLabel->setContentsMargins(6, 4, 6, 4);
    m_infoLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    {
        KColorScheme scheme(QPalette::Active, KColorScheme::View);
        QPalette pal = m_infoLabel->palette();
        pal.setColor(QPalette::Window, scheme.background(KColorScheme::AlternateBackground).color());
        pal.setColor(QPalette::WindowText, scheme.foreground().color());
        m_infoLabel->setAutoFillBackground(true);
        m_infoLabel->setPalette(pal);
    }
    layout->addWidget(m_infoLabel);

    // Indholdsområde (besked / tekst / billede)
    m_stack = new QStackedWidget(this);

    m_messageLabel = new QLabel(m_stack);
    m_messageLabel->setAlignment(Qt::AlignCenter);
    m_messageLabel->setWordWrap(true);
    m_stack->addWidget(m_messageLabel);

    m_textEdit = new QPlainTextEdit(m_stack);
    m_textEdit->setReadOnly(true);
    m_textEdit->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_textEdit->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_stack->addWidget(m_textEdit);

    m_imageLabel = new QLabel(m_stack);
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    m_stack->addWidget(m_imageLabel);

    layout->addWidget(m_stack, 1);

    // Knaplinje (Luk)
    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttonBox);

    // F3 lukker dialogen uanset hvilket under-widget der har fokus
    auto *closeF3Shortcut = new QShortcut(QKeySequence(Qt::Key_F3), this);
    connect(closeF3Shortcut, &QShortcut::activated, this, &QDialog::accept);

    startLoading();
}

QuickViewDialog::~QuickViewDialog()
{
    if (m_transferJob) {
        m_transferJob->kill(KJob::Quietly);
        m_transferJob.clear();
    }
}

void QuickViewDialog::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape || event->key() == Qt::Key_F3) {
        accept();
        return;
    }
    QDialog::keyPressEvent(event);
}

void QuickViewDialog::resizeEvent(QResizeEvent *event)
{
    QDialog::resizeEvent(event);
    updateImageScale();
}

void QuickViewDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    updateImageScale();
}

void QuickViewDialog::startLoading()
{
    showMessage(i18n("Indlæser %1...", m_url.fileName().isEmpty() ? m_url.toDisplayString() : m_url.fileName()));

    m_transferJob = KIO::storedGet(m_url, KIO::NoReload, KIO::HideProgressInfo);
    KJobWidgets::setWindow(m_transferJob, this);
    connect(m_transferJob, &KJob::result, this, &QuickViewDialog::onTransferFinished);
}

void QuickViewDialog::onTransferFinished(KJob *job)
{
    auto *transferJob = qobject_cast<KIO::StoredTransferJob *>(job);
    if (!transferJob) {
        return;
    }

    if (m_transferJob == transferJob) {
        m_transferJob.clear();
    }

    if (transferJob->error() != 0) {
        showMessage(i18n("Kunne ikke indlæse filen:\n%1", transferJob->errorString()));
        return;
    }

    const QByteArray data = transferJob->data();
    KFormat fmt;
    QMimeDatabase mimeDb;
    const QMimeType mime = mimeDb.mimeTypeForFileNameAndData(m_url.fileName(), data);

    // Forsøg billedvisning først, hvis MIME-typen er et billede
    if (mime.name().startsWith(QLatin1String("image/")) && m_originalPixmap.loadFromData(data)) {
        m_infoLabel->setText(i18n("%1 — %2 × %3 px (%4)",
                                  m_url.toDisplayString(),
                                  m_originalPixmap.width(),
                                  m_originalPixmap.height(),
                                  fmt.formatByteSize(data.size())));
        m_stack->setCurrentWidget(m_imageLabel);
        updateImageScale();
        return;
    }

    // Undgå at sende rå binære filer i QPlainTextEdit
    const bool looksLikeBinary = !mime.inherits(QStringLiteral("text/plain"))
        && !mime.name().contains(QLatin1String("xml"))
        && !mime.name().contains(QLatin1String("json"))
        && data.left(8192).contains('\0');

    if (looksLikeBinary) {
        m_infoLabel->setText(i18n("%1 — %2 (%3)",
                                  m_url.toDisplayString(),
                                  mime.comment(),
                                  fmt.formatByteSize(data.size())));
        showMessage(i18n("Filtypen «%1» understøttes ikke i hurtigvisning.", mime.comment()));
        return;
    }

    // Tekstvisning (afkort meget store filer for hurtig respons)
    if (data.size() > MaxTextPreviewBytes) {
        m_infoLabel->setText(i18n("%1 — %2 (viser første %3)",
                                  m_url.toDisplayString(),
                                  fmt.formatByteSize(data.size()),
                                  fmt.formatByteSize(MaxTextPreviewBytes)));
        m_textEdit->setPlainText(QString::fromUtf8(data.left(MaxTextPreviewBytes)));
    } else {
        m_infoLabel->setText(i18n("%1 — %2",
                                  m_url.toDisplayString(),
                                  fmt.formatByteSize(data.size())));
        m_textEdit->setPlainText(QString::fromUtf8(data));
    }

    m_stack->setCurrentWidget(m_textEdit);
    m_textEdit->setFocus();
}

void QuickViewDialog::showMessage(const QString &message)
{
    m_messageLabel->setText(message);
    m_stack->setCurrentWidget(m_messageLabel);
}

void QuickViewDialog::updateImageScale()
{
    if (m_originalPixmap.isNull() || m_stack->currentWidget() != m_imageLabel) {
        return;
    }

    const QSize targetSize = m_stack->contentsRect().size();
    if (targetSize.isEmpty()) {
        return;
    }

    if (m_originalPixmap.width() > targetSize.width()
        || m_originalPixmap.height() > targetSize.height()) {
        m_imageLabel->setPixmap(m_originalPixmap.scaled(
            targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        m_imageLabel->setPixmap(m_originalPixmap);
    }
}
