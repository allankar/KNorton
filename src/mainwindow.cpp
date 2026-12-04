#include "mainwindow.h"
#include "connectdialog.h"
#include "filepane.h"
#include "quickviewdialog.h"

#include <QAction>
#include <QDir>
#include <QEvent>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QIcon>
#include <QInputDialog>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QVBoxLayout>

#include <KActionCollection>
#include <KFilePlacesModel>
#include <KIO/CommandLauncherJob>
#include <KIO/CopyJob>
#include <KIO/DeleteJob>
#include <KIO/JobUiDelegateFactory>
#include <KIO/MkdirJob>
#include <KIO/OpenUrlJob>
#include <KJobUiDelegate>
#include <KJobWidgets>
#include <KLocalizedString>
#include <KStandardAction>

MainWindow::MainWindow(QWidget *parent)
    : KXmlGuiWindow(parent)
{
    m_placesModel = new KFilePlacesModel(this);

    auto *central = new QWidget(this);
    auto *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(4, 4, 4, 4);
    mainLayout->setSpacing(4);

    // Dual-pane splitter
    auto *splitter = new QSplitter(Qt::Horizontal, central);
    m_leftPane = new FilePane(m_placesModel, splitter);
    m_rightPane = new FilePane(m_placesModel, splitter);

    m_leftPane->setUrl(QUrl::fromLocalFile(QDir::homePath()));
    m_rightPane->setUrl(QUrl::fromLocalFile(QDir::rootPath()));

    splitter->addWidget(m_leftPane);
    splitter->addWidget(m_rightPane);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(splitter, 1);

    setupActions();
    mainLayout->addWidget(createCommandBar());
    mainLayout->addWidget(createFunctionBar());

    setCentralWidget(central);
    setupGUI(Default, QStringLiteral("knortonui.rc"));

    connect(m_leftPane, &FilePane::activated, this, &MainWindow::setActivePane);
    connect(m_rightPane, &FilePane::activated, this, &MainWindow::setActivePane);
    connect(m_leftPane, &FilePane::urlChanged, this, [this](const QUrl &) {
        if (activePane() == m_leftPane) {
            updateCommandPrompt();
            updateNetworkActions();
        }
    });
    connect(m_rightPane, &FilePane::urlChanged, this, [this](const QUrl &) {
        if (activePane() == m_rightPane) {
            updateCommandPrompt();
            updateNetworkActions();
        }
    });

    setActivePane(m_leftPane);
    m_leftPane->focusView();
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_commandLine && event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);

        if (keyEvent->key() == Qt::Key_Escape) {
            m_commandLine->clear();
            m_historyIndex = m_commandHistory.size();
            activePane()->focusView();
            return true;
        }

        if (keyEvent->key() == Qt::Key_Up && !m_commandHistory.isEmpty()) {
            if (m_historyIndex > 0) {
                --m_historyIndex;
            }
            m_commandLine->setText(m_commandHistory.at(m_historyIndex));
            return true;
        }

        if (keyEvent->key() == Qt::Key_Down && !m_commandHistory.isEmpty()) {
            if (m_historyIndex < m_commandHistory.size() - 1) {
                ++m_historyIndex;
                m_commandLine->setText(m_commandHistory.at(m_historyIndex));
            } else {
                m_historyIndex = m_commandHistory.size();
                m_commandLine->clear();
            }
            return true;
        }
    }

    return KXmlGuiWindow::eventFilter(watched, event);
}

void MainWindow::setupActions()
{
    KActionCollection *ac = actionCollection();
    KStandardAction::quit(this, &QWidget::close, ac);

    auto *switchAct = ac->addAction(QStringLiteral("switch_pane"), this, &MainWindow::switchPane);
    switchAct->setText(i18n("Skift aktivt panel"));
    switchAct->setIcon(QIcon::fromTheme(QStringLiteral("view-split-left-right")));
    ac->setDefaultShortcut(switchAct, Qt::Key_Tab);

    auto *viewAct = ac->addAction(QStringLiteral("nc_view"), this, &MainWindow::actionView);
    viewAct->setText(i18n("F3 Vis"));
    viewAct->setIcon(QIcon::fromTheme(QStringLiteral("document-preview")));
    ac->setDefaultShortcut(viewAct, Qt::Key_F3);

    auto *editAct = ac->addAction(QStringLiteral("nc_edit"), this, &MainWindow::actionEdit);
    editAct->setText(i18n("F4 Rediger"));
    editAct->setIcon(QIcon::fromTheme(QStringLiteral("document-edit")));
    ac->setDefaultShortcut(editAct, Qt::Key_F4);

    auto *copyAct = ac->addAction(QStringLiteral("nc_copy"), this, &MainWindow::actionCopy);
    copyAct->setText(i18n("F5 Kopier"));
    copyAct->setIcon(QIcon::fromTheme(QStringLiteral("edit-copy")));
    ac->setDefaultShortcut(copyAct, Qt::Key_F5);

    auto *moveAct = ac->addAction(QStringLiteral("nc_move"), this, &MainWindow::actionMove);
    moveAct->setText(i18n("F6 Flyt"));
    moveAct->setIcon(QIcon::fromTheme(QStringLiteral("edit-cut")));
    ac->setDefaultShortcut(moveAct, Qt::Key_F6);

    auto *mkdirAct = ac->addAction(QStringLiteral("nc_mkdir"), this, &MainWindow::actionMkdir);
    mkdirAct->setText(i18n("F7 Ny mappe"));
    mkdirAct->setIcon(QIcon::fromTheme(QStringLiteral("folder-new")));
    ac->setDefaultShortcut(mkdirAct, Qt::Key_F7);

    auto *delAct = ac->addAction(QStringLiteral("nc_delete"), this, &MainWindow::actionDelete);
    delAct->setText(i18n("F8 Slet"));
    delAct->setIcon(QIcon::fromTheme(QStringLiteral("edit-delete")));
    ac->setDefaultShortcut(delAct, Qt::Key_F8);

    auto *connectAct = ac->addAction(QStringLiteral("connect_server"), this, &MainWindow::actionConnectServer);
    connectAct->setText(i18n("Opret forbindelse til server..."));
    connectAct->setIcon(QIcon::fromTheme(QStringLiteral("network-server")));
    ac->setDefaultShortcut(connectAct, QKeySequence(Qt::CTRL | Qt::Key_F));

    m_disconnectAction = ac->addAction(QStringLiteral("disconnect_server"), this, &MainWindow::actionDisconnectServer);
    m_disconnectAction->setText(i18n("Afbryd forbindelse"));
    m_disconnectAction->setIcon(QIcon::fromTheme(QStringLiteral("network-disconnect")));
}

QWidget *MainWindow::createCommandBar()
{
    auto *bar = new QWidget(this);
    auto *layout = new QHBoxLayout(bar);
    layout->setContentsMargins(2, 0, 2, 0);
    layout->setSpacing(6);

    const QFont monoFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);

    m_commandPrompt = new QLabel(bar);
    m_commandPrompt->setFont(monoFont);
    m_commandPrompt->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);

    m_commandLine = new QLineEdit(bar);
    m_commandLine->setFont(monoFont);
    m_commandLine->setPlaceholderText(i18n("Indtast shell-kommando..."));
    m_commandLine->setClearButtonEnabled(true);
    m_commandLine->installEventFilter(this);

    connect(m_commandLine, &QLineEdit::returnPressed, this, &MainWindow::executeCommand);

    layout->addWidget(m_commandPrompt);
    layout->addWidget(m_commandLine, 1);

    return bar;
}

QWidget *MainWindow::createFunctionBar()
{
    auto *bar = new QWidget(this);
    auto *layout = new QHBoxLayout(bar);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    const QStringList actionNames = {
        QStringLiteral("nc_view"),
        QStringLiteral("nc_edit"),
        QStringLiteral("nc_copy"),
        QStringLiteral("nc_move"),
        QStringLiteral("nc_mkdir"),
        QStringLiteral("nc_delete")
    };

    for (const QString &name : actionNames) {
        QAction *act = actionCollection()->action(name);
        if (!act) {
            continue;
        }
        auto *btn = new QPushButton(act->icon(), act->text(), bar);
        btn->setFocusPolicy(Qt::NoFocus);
        connect(btn, &QPushButton::clicked, act, &QAction::trigger);
        layout->addWidget(btn, 1);
    }

    return bar;
}

void MainWindow::setActivePane(FilePane *pane)
{
    m_activePane = pane;
    m_leftPane->setActive(pane == m_leftPane);
    m_rightPane->setActive(pane == m_rightPane);
    updateCommandPrompt();
    updateNetworkActions();
}

void MainWindow::switchPane()
{
    FilePane *target = inactivePane();
    setActivePane(target);
    target->focusView();
}

void MainWindow::updateCommandPrompt()
{
    if (!m_commandPrompt) {
        return;
    }

    const QUrl url = activePane()->currentUrl();
    const QString fullPath = url.isLocalFile() ? url.toLocalFile() : url.toDisplayString();
    const QFontMetrics fm(m_commandPrompt->font());
    const QString elidedPath = fm.elidedText(fullPath, Qt::ElideLeft, 340);

    m_commandPrompt->setText(QStringLiteral("%1 $").arg(elidedPath));
    m_commandPrompt->setToolTip(fullPath);
}

void MainWindow::updateNetworkActions()
{
    if (!m_disconnectAction) {
        return;
    }

    m_disconnectAction->setEnabled(!activePane()->currentUrl().isLocalFile());
}

void MainWindow::executeCommand()
{
    const QString command = m_commandLine->text().trimmed();
    if (command.isEmpty()) {
        activePane()->focusView();
        return;
    }

    if (m_commandHistory.isEmpty() || m_commandHistory.constLast() != command) {
        m_commandHistory.append(command);
    }
    m_historyIndex = m_commandHistory.size();

    const QUrl currentUrl = activePane()->currentUrl();
    const QString workingDir = currentUrl.isLocalFile() ? currentUrl.toLocalFile() : QDir::homePath();

    // Håndter enkle cd-kommandoer direkte i det aktive panel
    const bool isSimpleCd = (command == QLatin1String("cd") || command.startsWith(QLatin1String("cd ")))
        && !command.contains(QLatin1String("&&"))
        && !command.contains(QLatin1String("||"))
        && !command.contains(QLatin1Char(';'))
        && !command.contains(QLatin1Char('|'));

    if (isSimpleCd) {
        QString target = command.mid(2).trimmed();
        if (target.isEmpty() || target == QLatin1String("~")) {
            target = QDir::homePath();
        } else if (target.startsWith(QLatin1String("~/"))) {
            target = QDir::homePath() + target.mid(1);
        }

        if (target.size() >= 2
            && ((target.front() == QLatin1Char('"') && target.back() == QLatin1Char('"'))
                || (target.front() == QLatin1Char('\'') && target.back() == QLatin1Char('\'')))) {
            target = target.mid(1, target.size() - 2);
        }

        const QDir baseDir(workingDir);
        const QString resolvedPath = QDir::cleanPath(baseDir.absoluteFilePath(target));
        if (QDir(resolvedPath).exists()) {
            activePane()->setUrl(QUrl::fromLocalFile(resolvedPath));
        } else {
            QMessageBox::warning(this,
                                 i18n("Mappe ikke fundet"),
                                 i18n("Mappen «%1» findes ikke.", resolvedPath));
        }

        m_commandLine->clear();
        activePane()->focusView();
        return;
    }

    // Eksekver shell-kommandoen i det aktive panels arbejdsmappe via KIO::CommandLauncherJob
    auto *job = new KIO::CommandLauncherJob(QStringLiteral("/bin/sh"),
                                            {QStringLiteral("-c"), command},
                                            this);
    job->setWorkingDirectory(workingDir);
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, this));
    job->start();

    m_commandLine->clear();
    activePane()->focusView();
}

FilePane *MainWindow::activePane() const
{
    return m_activePane ? m_activePane : m_leftPane;
}

FilePane *MainWindow::inactivePane() const
{
    return (activePane() == m_leftPane) ? m_rightPane : m_leftPane;
}

void MainWindow::actionView()
{
    const auto urls = activePane()->selectedUrls();
    if (urls.isEmpty()) {
        return;
    }
    QuickViewDialog dialog(urls.first(), this);
    dialog.exec();
}

void MainWindow::actionEdit()
{
    const auto urls = activePane()->selectedUrls();
    if (urls.isEmpty()) {
        return;
    }
    auto *job = new KIO::OpenUrlJob(urls.first(), QStringLiteral("text/plain"), this);
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, this));
    job->start();
}

void MainWindow::actionCopy()
{
    const auto urls = activePane()->selectedUrls();
    if (urls.isEmpty()) {
        return;
    }
    KIO::CopyJob *job = KIO::copy(urls, inactivePane()->currentUrl());
    KJobWidgets::setWindow(job, this);
}

void MainWindow::actionMove()
{
    const auto urls = activePane()->selectedUrls();
    if (urls.isEmpty()) {
        return;
    }
    KIO::CopyJob *job = KIO::move(urls, inactivePane()->currentUrl());
    KJobWidgets::setWindow(job, this);
}

void MainWindow::actionMkdir()
{
    bool ok = false;
    const QString name = QInputDialog::getText(
        this,
        i18n("Ny mappe"),
        i18n("Opret mappen:"),
        QLineEdit::Normal,
        QString(),
        &ok
    );

    if (ok && !name.isEmpty()) {
        QUrl targetUrl = activePane()->currentUrl();
        QString path = targetUrl.path();
        if (!path.endsWith(QLatin1Char('/'))) {
            path += QLatin1Char('/');
        }
        targetUrl.setPath(path + name);
        KIO::MkdirJob *job = KIO::mkdir(targetUrl);
        KJobWidgets::setWindow(job, this);
    }
}

void MainWindow::actionDelete()
{
    const auto urls = activePane()->selectedUrls();
    if (urls.isEmpty()) {
        return;
    }

    const auto reply = QMessageBox::question(
        this,
        i18n("Flyt til papirkurv"),
        i18np("Vil du flytte 1 valgt element til papirkurven?",
              "Vil du flytte %1 valgte elementer til papirkurven?",
              urls.size())
    );

    if (reply == QMessageBox::Yes) {
        KIO::CopyJob *job = KIO::trash(urls);
        KJobWidgets::setWindow(job, this);
    }
}

void MainWindow::actionConnectServer()
{
    ConnectDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        const QUrl url = dialog.selectedUrl();
        if (url.isValid()) {
            activePane()->setUrl(url);
            activePane()->focusView();
        }
    }
}

void MainWindow::actionDisconnectServer()
{
    if (!activePane()->currentUrl().isLocalFile()) {
        activePane()->setUrl(QUrl::fromLocalFile(QDir::homePath()));
        activePane()->focusView();
    }
}
