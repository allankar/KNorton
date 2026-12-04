#pragma once

#include <QStringList>

#include <KXmlGuiWindow>

class QAction;
class QLabel;
class QLineEdit;
class FilePane;
class KFilePlacesModel;
class KJob;
class KMessageWidget;

class MainWindow : public KXmlGuiWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private Q_SLOTS:
    void setActivePane(FilePane *pane);
    void switchPane();
    void updateCommandPrompt();
    void updateNetworkActions();
    void executeCommand();

    void actionView();
    void actionEdit();
    void actionCopy();
    void actionMove();
    void actionMkdir();
    void actionDelete();
    void actionDeletePermanent();
    void actionConnectServer();
    void actionDisconnectServer();
    void actionToggleHiddenFiles(bool checked);

private:
    void setupActions();
    QWidget *createCommandBar();
    QWidget *createFunctionBar();
    void attachJobErrorHandling(KJob *job, const QString &operationTitle);
    void showErrorMessage(const QString &message);
    FilePane *activePane() const;
    FilePane *inactivePane() const;

    KFilePlacesModel *m_placesModel = nullptr;
    KMessageWidget *m_messageWidget = nullptr;
    FilePane *m_leftPane = nullptr;
    FilePane *m_rightPane = nullptr;
    FilePane *m_activePane = nullptr;

    QAction *m_disconnectAction = nullptr;
    QAction *m_showHiddenAction = nullptr;
    QLabel *m_commandPrompt = nullptr;
    QLineEdit *m_commandLine = nullptr;
    QStringList m_commandHistory;
    int m_historyIndex = -1;
};
