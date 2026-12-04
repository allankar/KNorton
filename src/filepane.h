#pragma once

#include <QAbstractProxyModel>
#include <QHash>
#include <QList>
#include <QPersistentModelIndex>
#include <QPointer>
#include <QUrl>
#include <QWidget>

#include <KIO/DirectorySizeJob>
#include <KIO/FileSystemFreeSpaceJob>

class QLabel;
class QModelIndex;
class QToolButton;
class QTreeView;
class KDirModel;
class KDirSortFilterProxyModel;
class KFileItem;
class KFilePlacesModel;
class KUrlNavigator;

class ParentDirProxyModel : public QAbstractProxyModel
{
    Q_OBJECT

public:
    explicit ParentDirProxyModel(QObject *parent = nullptr);

    void setSourceModel(QAbstractItemModel *newSourceModel) override;

    void setHasParentDir(bool hasParentDir);
    bool hasParentDir() const;
    bool isParentDirIndex(const QModelIndex &proxyIndex) const;

    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex &child) const override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    bool hasChildren(const QModelIndex &parent = QModelIndex()) const override;

    QModelIndex mapToSource(const QModelIndex &proxyIndex) const override;
    QModelIndex mapFromSource(const QModelIndex &sourceIndex) const override;

    QVariant data(const QModelIndex &proxyIndex, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &proxyIndex) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    void sort(int column, Qt::SortOrder order = Qt::AscendingOrder) override;

private Q_SLOTS:
    void onSourceLayoutAboutToBeChanged(const QList<QPersistentModelIndex> &parents,
                                        QAbstractItemModel::LayoutChangeHint hint);
    void onSourceLayoutChanged(const QList<QPersistentModelIndex> &parents,
                               QAbstractItemModel::LayoutChangeHint hint);

private:
    int rowOffset() const;

    bool m_hasParentDir = false;
    QList<QPersistentModelIndex> m_layoutChangeProxyIndexes;
    QList<QPersistentModelIndex> m_layoutChangeSourceIndexes;
};

class FilePane : public QWidget
{
    Q_OBJECT

public:
    explicit FilePane(KFilePlacesModel *placesModel, QWidget *parent = nullptr);
    ~FilePane() override;

    void setUrl(const QUrl &url);
    QUrl currentUrl() const;
    QList<QUrl> selectedUrls() const;

    void setActive(bool active);
    bool isActive() const;
    void focusView();

    void setShowHiddenFiles(bool show);
    bool showHiddenFiles() const;

Q_SIGNALS:
    void activated(FilePane *pane);
    void urlChanged(const QUrl &url);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private Q_SLOTS:
    void onUrlChanged(const QUrl &url);
    void handleItemActivated(const QModelIndex &index);
    void onDirectoryListingCompleted();
    void onProxyRowsInserted(const QModelIndex &parent, int first, int last);
    void goUp();
    void updateStatusBar();

private:
    KFileItem itemForViewIndex(const QModelIndex &viewIndex) const;
    QModelIndexList realSelectedRows() const;
    void applyPendingSelection(bool listingFinished);
    void updateFreeSpace();
    void updateVisualState();
    void toggleCurrentSelectionAndAdvance();
    void handleSpaceKey();
    void calculateDirectorySize(const KFileItem &item);
    void cancelDirectorySizeJob();
    void cancelFreeSpaceJob();

    QToolButton *m_upButton = nullptr;
    KUrlNavigator *m_urlNavigator = nullptr;
    QTreeView *m_treeView = nullptr;
    KDirModel *m_dirModel = nullptr;
    KDirSortFilterProxyModel *m_sortProxyModel = nullptr;
    ParentDirProxyModel *m_parentProxyModel = nullptr;
    QLabel *m_statusLabel = nullptr;

    QWidget *m_statusBarWidget = nullptr;
    QLabel *m_freeSpaceLabel = nullptr;

    QPointer<KIO::DirectorySizeJob> m_dirSizeJob;
    QPointer<KIO::FileSystemFreeSpaceJob> m_freeSpaceJob;
    QUrl m_currentUrl;
    QUrl m_pendingSelectUrl;
    QUrl m_lastFreeSpaceUrl;
    QHash<QUrl, KIO::filesize_t> m_calculatedDirSizes;
    bool m_needsInitialFocus = false;
    bool m_isActive = false;
};
