#include "connectdialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QVBoxLayout>

#include <KColorScheme>
#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>

namespace
{
constexpr auto BookmarksGroupName = "ServerBookmarks";
}

ConnectDialog::ConnectDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(i18n("Opret forbindelse til server"));
    setWindowIcon(QIcon::fromTheme(QStringLiteral("network-server")));
    resize(680, 400);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(8);

    auto *splitter = new QSplitter(Qt::Horizontal, this);

    // Venstre side: Gemte server-bogmærker og handlingsknapper
    auto *leftWidget = new QWidget(splitter);
    auto *leftLayout = new QVBoxLayout(leftWidget);
    leftLayout->setContentsMargins(0, 0, 4, 0);
    leftLayout->setSpacing(6);

    auto *listHeader = new QLabel(i18n("Gemte server-bogmærker:"), leftWidget);
    leftLayout->addWidget(listHeader);

    m_bookmarkList = new QListWidget(leftWidget);
    m_bookmarkList->setSelectionMode(QAbstractItemView::SingleSelection);
    leftLayout->addWidget(m_bookmarkList, 1);

    auto *bookmarkButtonLayout = new QHBoxLayout();
    bookmarkButtonLayout->setSpacing(4);

    m_saveButton = new QPushButton(QIcon::fromTheme(QStringLiteral("document-save")),
                                   i18n("Tilføj/Gem"),
                                   leftWidget);
    m_deleteButton = new QPushButton(QIcon::fromTheme(QStringLiteral("edit-delete")),
                                     i18n("Slet"),
                                     leftWidget);
    m_deleteButton->setEnabled(false);

    bookmarkButtonLayout->addWidget(m_saveButton);
    bookmarkButtonLayout->addWidget(m_deleteButton);
    leftLayout->addLayout(bookmarkButtonLayout);

    m_connectSideButton = new QPushButton(QIcon::fromTheme(QStringLiteral("network-connect")),
                                          i18n("Opret forbindelse"),
                                          leftWidget);
    leftLayout->addWidget(m_connectSideButton);

    // Højre side: Forbindelsesdetaljer (QFormLayout)
    auto *rightWidget = new QWidget(splitter);
    auto *rightLayout = new QVBoxLayout(rightWidget);
    rightLayout->setContentsMargins(4, 0, 0, 0);
    rightLayout->setSpacing(8);

    auto *detailsHeader = new QLabel(i18n("Forbindelsesdetaljer:"), rightWidget);
    rightLayout->addWidget(detailsHeader);

    auto *formLayout = new QFormLayout();
    formLayout->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_nameEdit = new QLineEdit(rightWidget);
    m_nameEdit->setPlaceholderText(i18n("F.eks. Min server"));
    m_nameEdit->setClearButtonEnabled(true);

    m_protocolCombo = new QComboBox(rightWidget);
    m_protocolCombo->addItem(i18n("SFTP (sftp://)"), QStringLiteral("sftp"));
    m_protocolCombo->addItem(i18n("FISH/SSH (fish://)"), QStringLiteral("fish"));

    m_hostEdit = new QLineEdit(rightWidget);
    m_hostEdit->setPlaceholderText(i18n("eksempel.dk eller 192.168.1.10"));
    m_hostEdit->setClearButtonEnabled(true);

    m_portSpin = new QSpinBox(rightWidget);
    m_portSpin->setRange(1, 65535);
    m_portSpin->setValue(22);

    m_userEdit = new QLineEdit(rightWidget);
    m_userEdit->setPlaceholderText(i18n("Valgfrit"));
    m_userEdit->setClearButtonEnabled(true);

    m_pathEdit = new QLineEdit(rightWidget);
    m_pathEdit->setText(QStringLiteral("/"));
    m_pathEdit->setPlaceholderText(QStringLiteral("/"));
    m_pathEdit->setClearButtonEnabled(true);

    formLayout->addRow(i18n("Bogmærkenavn:"), m_nameEdit);
    formLayout->addRow(i18n("Protokol:"), m_protocolCombo);
    formLayout->addRow(i18n("Værtsnavn/IP:"), m_hostEdit);
    formLayout->addRow(i18n("Port:"), m_portSpin);
    formLayout->addRow(i18n("Brugernavn:"), m_userEdit);
    formLayout->addRow(i18n("Fjernmappe:"), m_pathEdit);

    rightLayout->addLayout(formLayout);

    auto *securityNote = new QLabel(
        i18n("Adgangskoder gemmes ikke her — KIO og KWallet håndterer login automatisk."),
        rightWidget
    );
    securityNote->setWordWrap(true);
    {
        KColorScheme scheme(QPalette::Active, KColorScheme::Window);
        QPalette pal = securityNote->palette();
        pal.setColor(QPalette::WindowText, scheme.foreground(KColorScheme::InactiveText).color());
        securityNote->setPalette(pal);
    }
    rightLayout->addWidget(securityNote);
    rightLayout->addStretch(1);

    splitter->addWidget(leftWidget);
    splitter->addWidget(rightWidget);
    splitter->setStretchFactor(0, 2);
    splitter->setStretchFactor(1, 3);

    mainLayout->addWidget(splitter, 1);

    // Standard knaplinje nederst
    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
    auto *connectButton = buttonBox->addButton(i18n("Forbind"), QDialogButtonBox::AcceptRole);
    connectButton->setIcon(QIcon::fromTheme(QStringLiteral("network-connect")));
    connectButton->setDefault(true);

    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(connectButton, &QPushButton::clicked, this, &ConnectDialog::tryConnect);

    mainLayout->addWidget(buttonBox);

    // Signaler for bogmærker
    connect(m_bookmarkList, &QListWidget::currentRowChanged,
            this, &ConnectDialog::onBookmarkSelected);
    connect(m_bookmarkList, &QListWidget::itemDoubleClicked,
            this, &ConnectDialog::onBookmarkDoubleClicked);
    connect(m_saveButton, &QPushButton::clicked,
            this, &ConnectDialog::saveCurrentBookmark);
    connect(m_deleteButton, &QPushButton::clicked,
            this, &ConnectDialog::deleteSelectedBookmark);
    connect(m_connectSideButton, &QPushButton::clicked,
            this, &ConnectDialog::tryConnect);

    loadBookmarks();
    refreshBookmarkList(m_bookmarks.isEmpty() ? -1 : 0);

    if (m_bookmarks.isEmpty()) {
        m_hostEdit->setFocus();
    }
}

QUrl ConnectDialog::selectedUrl() const
{
    return m_resultUrl;
}

void ConnectDialog::onBookmarkSelected(int row)
{
    const bool valid = (row >= 0 && row < m_bookmarks.size());
    m_deleteButton->setEnabled(valid);

    if (valid) {
        populateForm(m_bookmarks.at(row));
    }
}

void ConnectDialog::onBookmarkDoubleClicked(QListWidgetItem *item)
{
    if (!item) {
        return;
    }

    const int row = m_bookmarkList->row(item);
    if (row >= 0 && row < m_bookmarks.size()) {
        populateForm(m_bookmarks.at(row));
        tryConnect();
    }
}

void ConnectDialog::saveCurrentBookmark()
{
    ServerBookmark bm = readForm();
    if (bm.host.isEmpty()) {
        QMessageBox::warning(this,
                             i18n("Manglende værtsnavn"),
                             i18n("Indtast et værtsnavn eller en IP-adresse før bogmærket gemmes."));
        m_hostEdit->setFocus();
        return;
    }

    if (bm.name.isEmpty()) {
        bm.name = bm.user.isEmpty()
            ? bm.host
            : QStringLiteral("%1@%2").arg(bm.user, bm.host);
        m_nameEdit->setText(bm.name);
    }

    // Opdater eksisterende bogmærke med samme navn, eller tilføj et nyt
    int existingIndex = -1;
    for (int i = 0; i < m_bookmarks.size(); ++i) {
        if (m_bookmarks.at(i).name.compare(bm.name, Qt::CaseInsensitive) == 0) {
            existingIndex = i;
            break;
        }
    }

    if (existingIndex >= 0) {
        m_bookmarks[existingIndex] = bm;
        saveBookmarks();
        refreshBookmarkList(existingIndex);
    } else {
        m_bookmarks.append(bm);
        saveBookmarks();
        refreshBookmarkList(m_bookmarks.size() - 1);
    }
}

void ConnectDialog::deleteSelectedBookmark()
{
    const int row = m_bookmarkList->currentRow();
    if (row < 0 || row >= m_bookmarks.size()) {
        return;
    }

    const QString name = m_bookmarks.at(row).name;
    const auto reply = QMessageBox::question(
        this,
        i18n("Slet bogmærke"),
        i18n("Vil du slette server-bogmærket «%1»?", name)
    );

    if (reply != QMessageBox::Yes) {
        return;
    }

    m_bookmarks.removeAt(row);
    saveBookmarks();

    const int nextRow = m_bookmarks.isEmpty() ? -1 : qMin(row, m_bookmarks.size() - 1);
    refreshBookmarkList(nextRow);
}

void ConnectDialog::tryConnect()
{
    const ServerBookmark bm = readForm();
    if (bm.host.isEmpty()) {
        QMessageBox::warning(this,
                             i18n("Manglende værtsnavn"),
                             i18n("Indtast venligst et værtsnavn eller en IP-adresse."));
        m_hostEdit->setFocus();
        return;
    }

    const QUrl url = buildUrl(bm);
    if (!url.isValid() || url.host().isEmpty()) {
        QMessageBox::warning(this,
                             i18n("Ugyldig adresse"),
                             i18n("Kunne ikke opbygge en gyldig serveradresse ud fra de indtastede oplysninger."));
        m_hostEdit->setFocus();
        return;
    }

    m_resultUrl = url;
    accept();
}

void ConnectDialog::loadBookmarks()
{
    m_bookmarks.clear();

    const KConfigGroup rootGroup(KSharedConfig::openConfig(), QString::fromLatin1(BookmarksGroupName));
    const int count = rootGroup.readEntry(QStringLiteral("Count"), 0);

    for (int i = 0; i < count; ++i) {
        const KConfigGroup entry(&rootGroup, QStringLiteral("Bookmark_%1").arg(i));
        if (!entry.exists()) {
            continue;
        }

        ServerBookmark bm;
        bm.name = entry.readEntry(QStringLiteral("Name"), QString());
        bm.protocol = entry.readEntry(QStringLiteral("Protocol"), QStringLiteral("sftp"));
        bm.host = entry.readEntry(QStringLiteral("Host"), QString());
        bm.port = entry.readEntry(QStringLiteral("Port"), 22);
        bm.user = entry.readEntry(QStringLiteral("User"), QString());
        bm.path = entry.readEntry(QStringLiteral("Path"), QStringLiteral("/"));

        if (!bm.host.isEmpty()) {
            if (bm.name.isEmpty()) {
                bm.name = bm.host;
            }
            m_bookmarks.append(bm);
        }
    }
}

void ConnectDialog::saveBookmarks() const
{
    KSharedConfig::Ptr config = KSharedConfig::openConfig();
    KConfigGroup rootGroup(config, QString::fromLatin1(BookmarksGroupName));

    // Ryd tidligere undergrupper, så slettede bogmærker fjernes helt
    const QStringList existingSubGroups = rootGroup.groupList();
    for (const QString &subGroup : existingSubGroups) {
        rootGroup.deleteGroup(subGroup);
    }

    rootGroup.writeEntry(QStringLiteral("Count"), m_bookmarks.size());
    for (int i = 0; i < m_bookmarks.size(); ++i) {
        const ServerBookmark &bm = m_bookmarks.at(i);
        KConfigGroup entry(&rootGroup, QStringLiteral("Bookmark_%1").arg(i));
        entry.writeEntry(QStringLiteral("Name"), bm.name);
        entry.writeEntry(QStringLiteral("Protocol"), bm.protocol);
        entry.writeEntry(QStringLiteral("Host"), bm.host);
        entry.writeEntry(QStringLiteral("Port"), bm.port);
        entry.writeEntry(QStringLiteral("User"), bm.user);
        entry.writeEntry(QStringLiteral("Path"), bm.path);
    }

    config->sync();
}

void ConnectDialog::refreshBookmarkList(int selectRow)
{
    m_bookmarkList->blockSignals(true);
    m_bookmarkList->clear();

    const QIcon serverIcon = QIcon::fromTheme(QStringLiteral("network-server"));
    for (const ServerBookmark &bm : m_bookmarks) {
        auto *item = new QListWidgetItem(serverIcon, bm.name, m_bookmarkList);
        item->setToolTip(buildUrl(bm).toDisplayString());
    }

    m_bookmarkList->blockSignals(false);

    if (selectRow >= 0 && selectRow < m_bookmarkList->count()) {
        m_bookmarkList->setCurrentRow(selectRow);
        onBookmarkSelected(selectRow);
    } else {
        m_deleteButton->setEnabled(false);
    }
}

void ConnectDialog::populateForm(const ServerBookmark &bookmark)
{
    m_nameEdit->setText(bookmark.name);

    const int protoIdx = m_protocolCombo->findData(bookmark.protocol);
    m_protocolCombo->setCurrentIndex(protoIdx >= 0 ? protoIdx : 0);

    m_hostEdit->setText(bookmark.host);
    m_portSpin->setValue(qBound(1, bookmark.port, 65535));
    m_userEdit->setText(bookmark.user);
    m_pathEdit->setText(bookmark.path.isEmpty() ? QStringLiteral("/") : bookmark.path);
}

ServerBookmark ConnectDialog::readForm() const
{
    ServerBookmark bm;
    bm.name = m_nameEdit->text().trimmed();
    bm.protocol = m_protocolCombo->currentData().toString();
    bm.host = m_hostEdit->text().trimmed();
    bm.port = m_portSpin->value();
    bm.user = m_userEdit->text().trimmed();
    bm.path = m_pathEdit->text().trimmed();
    if (bm.path.isEmpty()) {
        bm.path = QStringLiteral("/");
    }
    return bm;
}

QUrl ConnectDialog::buildUrl(const ServerBookmark &bookmark) const
{
    QUrl url;
    url.setScheme(bookmark.protocol.isEmpty() ? QStringLiteral("sftp") : bookmark.protocol);

    QString host = bookmark.host;
    if (host.startsWith(QLatin1Char('[')) && host.endsWith(QLatin1Char(']'))) {
        host = host.mid(1, host.size() - 2);
    }
    url.setHost(host);
    url.setPort(bookmark.port);

    if (!bookmark.user.isEmpty()) {
        url.setUserName(bookmark.user);
    }

    QString remotePath = bookmark.path;
    if (remotePath.isEmpty()) {
        remotePath = QStringLiteral("/");
    } else if (!remotePath.startsWith(QLatin1Char('/'))) {
        remotePath.prepend(QLatin1Char('/'));
    }
    url.setPath(remotePath);

    return url;
}
