#pragma once

#include <QDialog>
#include <QPixmap>
#include <QPointer>
#include <QUrl>

#include <KIO/StoredTransferJob>

class QKeyEvent;
class QLabel;
class QPlainTextEdit;
class QResizeEvent;
class QShowEvent;
class QStackedWidget;
class KJob;

class QuickViewDialog : public QDialog
{
    Q_OBJECT

public:
    explicit QuickViewDialog(const QUrl &url, QWidget *parent = nullptr);
    ~QuickViewDialog() override;

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private Q_SLOTS:
    void onTransferFinished(KJob *job);

private:
    void startLoading();
    void showMessage(const QString &message);
    void updateImageScale();

    QUrl m_url;
    QLabel *m_infoLabel = nullptr;
    QStackedWidget *m_stack = nullptr;
    QLabel *m_messageLabel = nullptr;
    QPlainTextEdit *m_textEdit = nullptr;
    QLabel *m_imageLabel = nullptr;
    QPixmap m_originalPixmap;
    QPointer<KIO::StoredTransferJob> m_transferJob;
};
