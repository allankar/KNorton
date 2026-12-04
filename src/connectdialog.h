#pragma once

#include <QDialog>
#include <QList>
#include <QString>
#include <QUrl>

class QComboBox;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QSpinBox;

struct ServerBookmark
{
    QString name;
    QString protocol = QStringLiteral("sftp");
    QString host;
    int port = 22;
    QString user;
    QString path = QStringLiteral("/");
};

class ConnectDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ConnectDialog(QWidget *parent = nullptr);

    QUrl selectedUrl() const;

private Q_SLOTS:
    void onBookmarkSelected(int row);
    void onBookmarkDoubleClicked(QListWidgetItem *item);
    void saveCurrentBookmark();
    void deleteSelectedBookmark();
    void tryConnect();

private:
    void loadBookmarks();
    void saveBookmarks() const;
    void refreshBookmarkList(int selectRow = -1);
    void populateForm(const ServerBookmark &bookmark);
    ServerBookmark readForm() const;
    QUrl buildUrl(const ServerBookmark &bookmark) const;

    QListWidget *m_bookmarkList = nullptr;
    QPushButton *m_saveButton = nullptr;
    QPushButton *m_deleteButton = nullptr;
    QPushButton *m_connectSideButton = nullptr;

    QLineEdit *m_nameEdit = nullptr;
    QComboBox *m_protocolCombo = nullptr;
    QLineEdit *m_hostEdit = nullptr;
    QSpinBox *m_portSpin = nullptr;
    QLineEdit *m_userEdit = nullptr;
    QLineEdit *m_pathEdit = nullptr;

    QList<ServerBookmark> m_bookmarks;
    QUrl m_resultUrl;
};
