#include "filepane.h"

#include <QDir>
#include <QEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QItemSelectionModel>
#include <QKeyEvent>
#include <QLabel>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

#include <KColorScheme>
#include <KDirLister>
#include <KDirModel>
#include <KDirSortFilterProxyModel>
#include <KFileItem>
#include <KFilePlacesModel>
#include <KFormat>
#include <KIO/Global>
#include <KIO/JobUiDelegateFactory>
#include <KIO/OpenUrlJob>
#include <KJobUiDelegate>
#include <KLocalizedString>
#include <KUrlNavigator>

// --- ParentDirProxyModel ---

ParentDirProxyModel::ParentDirProxyModel(QObject *parent)
: QAbstractProxyModel(parent)
{
}

void ParentDirProxyModel::setSourceModel(QAbstractItemModel *newSourceModel)
{
    if (sourceModel() == newSourceModel) {
        return;
    }

    beginResetModel();

    if (sourceModel()) {
        disconnect(sourceModel(), nullptr, this, nullptr);
    }

    QAbstractProxyModel::setSourceModel(newSourceModel);

    if (newSourceModel) {
        connect(newSourceModel, &QAbstractItemModel::rowsAboutToBeInserted,
                this, [this](const QModelIndex &parent, int first, int last) {
                    if (!parent.isValid()) {
                        beginInsertRows(QModelIndex(), first + rowOffset(), last + rowOffset());
                    }
                });
        connect(newSourceModel, &QAbstractItemModel::rowsInserted,
                this, [this](const QModelIndex &parent, int, int) {
                    if (!parent.isValid()) {
                        endInsertRows();
                    }
                });

        connect(newSourceModel, &QAbstractItemModel::rowsAboutToBeRemoved,
                this, [this](const QModelIndex &parent, int first, int last) {
                    if (!parent.isValid()) {
                        beginRemoveRows(QModelIndex(), first + rowOffset(), last + rowOffset());
                    }
                });
        connect(newSourceModel, &QAbstractItemModel::rowsRemoved,
                this, [this](const QModelIndex &parent, int, int) {
                    if (!parent.isValid()) {
                        endRemoveRows();
                    }
                });

        connect(newSourceModel, &QAbstractItemModel::rowsAboutToBeMoved,
                this, [this](const QModelIndex &srcParent, int start, int end,
                             const QModelIndex &dstParent, int row) {
                    if (!srcParent.isValid() && !dstParent.isValid()) {
                        beginMoveRows(QModelIndex(), start + rowOffset(), end + rowOffset(),
                                      QModelIndex(), row + rowOffset());
                    }
                             });
        connect(newSourceModel, &QAbstractItemModel::rowsMoved,
                this, [this](const QModelIndex &srcParent, int, int,
                             const QModelIndex &dstParent, int) {
                    if (!srcParent.isValid() && !dstParent.isValid()) {
                        endMoveRows();
                    }
                             });

        connect(newSourceModel, &QAbstractItemModel::dataChanged,
                this, [this](const QModelIndex &topLeft, const QModelIndex &bottomRight,
                             const QList<int> &roles) {
                    if (!topLeft.parent().isValid() && !bottomRight.parent().isValid()) {
                        Q_EMIT dataChanged(mapFromSource(topLeft), mapFromSource(bottomRight), roles);
                    }
                             });

        connect(newSourceModel, &QAbstractItemModel::headerDataChanged,
                this, &ParentDirProxyModel::headerDataChanged);
        connect(newSourceModel, &QAbstractItemModel::modelAboutToBeReset,
                this, &ParentDirProxyModel::beginResetModel);
        connect(newSourceModel, &QAbstractItemModel::modelReset,
                this, &ParentDirProxyModel::endResetModel);
        connect(newSourceModel, &QAbstractItemModel::layoutAboutToBeChanged,
                this, &ParentDirProxyModel::onSourceLayoutAboutToBeChanged);
        connect(newSourceModel, &QAbstractItemModel::layoutChanged,
                this, &ParentDirProxyModel::onSourceLayoutChanged);
    }

    endResetModel();
}

void ParentDirProxyModel::setHasParentDir(bool hasParentDir)
{
    if (m_hasParentDir == hasParentDir) {
        return;
    }

    if (hasParentDir) {
        beginInsertRows(QModelIndex(), 0, 0);
        m_hasParentDir = true;
        endInsertRows();
    } else {
        beginRemoveRows(QModelIndex(), 0, 0);
        m_hasParentDir = false;
        endRemoveRows();
    }
}

bool ParentDirProxyModel::hasParentDir() const
{
    return m_hasParentDir;
}

bool ParentDirProxyModel::isParentDirIndex(const QModelIndex &proxyIndex) const
{
    return m_hasParentDir
    && proxyIndex.isValid()
    && !proxyIndex.parent().isValid()
    && proxyIndex.row() == 0;
}

int ParentDirProxyModel::rowOffset() const
{
    return m_hasParentDir ? 1 : 0;
}

QModelIndex ParentDirProxyModel::index(int row, int column, const QModelIndex &parent) const
{
    if (parent.isValid() || !sourceModel()) {
        return {};
    }
    if (row < 0 || row >= rowCount() || column < 0 || column >= columnCount()) {
        return {};
    }
    return createIndex(row, column);
}

QModelIndex ParentDirProxyModel::parent(const QModelIndex &) const
{
    return {};
}

int ParentDirProxyModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid() || !sourceModel()) {
        return 0;
    }
    return sourceModel()->rowCount() + rowOffset();
}

int ParentDirProxyModel::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid() || !sourceModel()) {
        return 0;
    }
    return sourceModel()->columnCount();
}

bool ParentDirProxyModel::hasChildren(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return false;
    }
    return rowCount() > 0;
}

QModelIndex ParentDirProxyModel::mapToSource(const QModelIndex &proxyIndex) const
{
    if (!proxyIndex.isValid() || !sourceModel() || proxyIndex.model() != this) {
        return {};
    }
    if (isParentDirIndex(proxyIndex)) {
        return {};
    }
    const int srcRow = proxyIndex.row() - rowOffset();
    if (srcRow < 0 || srcRow >= sourceModel()->rowCount()) {
        return {};
    }
    return sourceModel()->index(srcRow, proxyIndex.column());
}

QModelIndex ParentDirProxyModel::mapFromSource(const QModelIndex &sourceIndex) const
{
    if (!sourceIndex.isValid() || !sourceModel() || sourceIndex.parent().isValid()) {
        return {};
    }
    return createIndex(sourceIndex.row() + rowOffset(), sourceIndex.column());
}

QVariant ParentDirProxyModel::data(const QModelIndex &proxyIndex, int role) const
{
    if (isParentDirIndex(proxyIndex)) {
        if (proxyIndex.column() == KDirModel::Name) {
            if (role == Qt::DisplayRole) {
                return QStringLiteral("..");
            }
            if (role == Qt::DecorationRole) {
                return QIcon::fromTheme(QStringLiteral("go-up"));
            }
            if (role == Qt::ToolTipRole) {
                return i18n("Op til overordnet mappe");
            }
        }
        return {};
    }

    return QAbstractProxyModel::data(proxyIndex, role);
}

Qt::ItemFlags ParentDirProxyModel::flags(const QModelIndex &proxyIndex) const
{
    if (isParentDirIndex(proxyIndex)) {
        return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
    }
    return QAbstractProxyModel::flags(proxyIndex);
}

QVariant ParentDirProxyModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (!sourceModel()) {
        return {};
    }
    return sourceModel()->headerData(section, orientation, role);
}

void ParentDirProxyModel::sort(int column, Qt::SortOrder order)
{
    if (sourceModel()) {
        sourceModel()->sort(column, order);
    }
}

void ParentDirProxyModel::onSourceLayoutAboutToBeChanged(const QList<QPersistentModelIndex> &parents,
                                                         QAbstractItemModel::LayoutChangeHint hint)
{
    if (!parents.isEmpty() && !parents.contains(QModelIndex())) {
        return;
    }

    Q_EMIT layoutAboutToBeChanged({}, hint);

    m_layoutChangeProxyIndexes.clear();
    m_layoutChangeSourceIndexes.clear();

    const QModelIndexList persistentList = persistentIndexList();
    for (const QModelIndex &proxyIdx : persistentList) {
        if (isParentDirIndex(proxyIdx)) {
            continue;
        }
        m_layoutChangeProxyIndexes.append(QPersistentModelIndex(proxyIdx));
        m_layoutChangeSourceIndexes.append(QPersistentModelIndex(mapToSource(proxyIdx)));
    }
}

void ParentDirProxyModel::onSourceLayoutChanged(const QList<QPersistentModelIndex> &parents,
                                                QAbstractItemModel::LayoutChangeHint hint)
{
    if (!parents.isEmpty() && !parents.contains(QModelIndex())) {
        return;
    }

    for (int i = 0; i < m_layoutChangeProxyIndexes.size(); ++i) {
        const QPersistentModelIndex &oldProxyIdx = m_layoutChangeProxyIndexes.at(i);
        const QPersistentModelIndex &srcIdx = m_layoutChangeSourceIndexes.at(i);
        changePersistentIndex(oldProxyIdx, srcIdx.isValid() ? mapFromSource(srcIdx) : QModelIndex());
    }

    m_layoutChangeProxyIndexes.clear();
    m_layoutChangeSourceIndexes.clear();

    Q_EMIT layoutChanged({}, hint);
}

// --- FilePane ---

FilePane::FilePane(KFilePlacesModel *placesModel, QWidget *parent)
: QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(2, 2, 2, 2);
    layout->setSpacing(2);

    // Topbjælke: Kompakt "Op"-knap + KUrlNavigator
    auto *topBarLayout = new QHBoxLayout();
    topBarLayout->setContentsMargins(0, 0, 0, 0);
    topBarLayout->setSpacing(2);

    m_upButton = new QToolButton(this);
    m_upButton->setIcon(QIcon::fromTheme(QStringLiteral("go-up")));
    m_upButton->setToolTip(i18n("Op til overordnet mappe (Backspace)"));
    m_upButton->setAutoRaise(true);
    m_upButton->setFocusPolicy(Qt::NoFocus);

    m_urlNavigator = new KUrlNavigator(placesModel, QUrl::fromLocalFile(QDir::homePath()), this);

    topBarLayout->addWidget(m_upButton);
    topBarLayout->addWidget(m_urlNavigator, 1);
    layout->addLayout(topBarLayout);

    // KIO Model -> Sortering (mapper først) -> Virtuel ".." forældremappe øverst
    m_dirModel = new KDirModel(this);
    m_sortProxyModel = new KDirSortFilterProxyModel(this);
    m_sortProxyModel->setSourceModel(m_dirModel);
    m_sortProxyModel->setSortFoldersFirst(true);
    m_sortProxyModel->setDynamicSortFilter(true);

    m_parentProxyModel = new ParentDirProxyModel(this);
    m_parentProxyModel->setSourceModel(m_sortProxyModel);

    // Filvisning
    m_treeView = new QTreeView(this);
    m_treeView->setModel(m_parentProxyModel);
    m_treeView->setRootIsDecorated(false);
    m_treeView->setItemsExpandable(false);
    m_treeView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_treeView->setSortingEnabled(true);
    m_treeView->sortByColumn(KDirModel::Name, Qt::AscendingOrder);
    m_treeView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_treeView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_treeView->setAllColumnsShowFocus(true);
    m_treeView->setUniformRowHeights(true);

    // Skjul unødvendige kolonner for klassisk NC-overblik (behold Navn, Størrelse, Dato)
    m_treeView->header()->setStretchLastSection(false);
    m_treeView->header()->setSectionResizeMode(KDirModel::Name, QHeaderView::Stretch);
    m_treeView->hideColumn(KDirModel::Permissions);
    m_treeView->hideColumn(KDirModel::Owner);
    m_treeView->hideColumn(KDirModel::Group);
    m_treeView->hideColumn(KDirModel::Type);

    layout->addWidget(m_treeView, 1);

    // Klassisk NC-statuslinje: venstre = markering/mappeindhold, højre = fri diskplads
    m_statusBarWidget = new QWidget(this);
    auto *statusLayout = new QHBoxLayout(m_statusBarWidget);
    statusLayout->setContentsMargins(6, 2, 6, 2);
    statusLayout->setSpacing(12);

    m_statusLabel = new QLabel(m_statusBarWidget);
    m_statusLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    m_freeSpaceLabel = new QLabel(m_statusBarWidget);
    m_freeSpaceLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_freeSpaceLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);

    statusLayout->addWidget(m_statusLabel, 1);
    statusLayout->addWidget(m_freeSpaceLabel, 0);
    layout->addWidget(m_statusBarWidget);

    // Signaler: Dobbeltklik (uafhængig af Plasma enkelt-/dobbeltklik) + indlæsning/markering
    connect(m_upButton, &QToolButton::clicked, this, &FilePane::goUp);
    connect(m_urlNavigator, &KUrlNavigator::urlChanged, this, &FilePane::onUrlChanged);
    connect(m_treeView, &QTreeView::doubleClicked, this, &FilePane::handleItemActivated);
    connect(m_treeView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &FilePane::updateStatusBar);
    connect(m_parentProxyModel, &QAbstractItemModel::rowsInserted,
            this, &FilePane::onProxyRowsInserted);
    connect(m_parentProxyModel, &QAbstractItemModel::modelReset,
            this, &FilePane::updateStatusBar);
    connect(m_parentProxyModel, &QAbstractItemModel::rowsRemoved,
            this, &FilePane::updateStatusBar);
    connect(m_dirModel->dirLister(), &KCoreDirLister::completed,
            this, &FilePane::onDirectoryListingCompleted);

    // Fang fokus- og tastatur-events så panelet bliver aktivt og understøtter NC-taster
    m_treeView->installEventFilter(this);
    m_treeView->viewport()->installEventFilter(this);
    m_urlNavigator->installEventFilter(this);

    onUrlChanged(m_urlNavigator->locationUrl());
    updateVisualState();
}

FilePane::~FilePane()
{
    cancelDirectorySizeJob();
    cancelFreeSpaceJob();
}

void FilePane::setUrl(const QUrl &url)
{
    m_urlNavigator->setLocationUrl(url);
}

QUrl FilePane::currentUrl() const
{
    return m_urlNavigator->locationUrl();
}

QList<QUrl> FilePane::selectedUrls() const
{
    QList<QUrl> urls;
    const QModelIndexList indexes = realSelectedRows();
    for (const QModelIndex &viewIdx : indexes) {
        const KFileItem item = itemForViewIndex(viewIdx);
        if (!item.isNull()) {
            urls.append(item.url());
        }
    }

    // Hvis intet gyldigt er markeret, brug elementet under markøren (aldrig "..")
    if (urls.isEmpty() && m_treeView->currentIndex().isValid()
        && !m_parentProxyModel->isParentDirIndex(m_treeView->currentIndex())) {
        const KFileItem item = itemForViewIndex(m_treeView->currentIndex());
    if (!item.isNull()) {
        urls.append(item.url());
    }
        }
        return urls;
}

void FilePane::setActive(bool active)
{
    if (m_isActive == active) {
        return;
    }
    m_isActive = active;
    updateVisualState();
}

bool FilePane::isActive() const
{
    return m_isActive;
}

void FilePane::focusView()
{
    m_treeView->setFocus();
}

void FilePane::setShowHiddenFiles(bool show)
{
    if (m_dirModel->dirLister()->showHiddenFiles() == show) {
        return;
    }
    m_dirModel->dirLister()->setShowHiddenFiles(show);
    if (m_currentUrl.isValid()) {
        m_dirModel->dirLister()->openUrl(m_currentUrl, KCoreDirLister::Reload);
    }
    updateStatusBar();
}

bool FilePane::showHiddenFiles() const
{
    return m_dirModel->dirLister()->showHiddenFiles();
}

bool FilePane::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::FocusIn || event->type() == QEvent::MouseButtonPress) {
        Q_EMIT activated(this);
    }

    if (watched == m_treeView && event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        const Qt::KeyboardModifiers nonKeypadMods = keyEvent->modifiers() & ~Qt::KeypadModifier;

        if ((keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter)
            && nonKeypadMods == Qt::NoModifier) {
            const QModelIndex currentIdx = m_treeView->currentIndex();
        if (currentIdx.isValid()) {
            handleItemActivated(currentIdx);
        }
        return true;
            }

            if (keyEvent->key() == Qt::Key_Backspace && nonKeypadMods == Qt::NoModifier) {
                goUp();
                return true;
            }

            if (keyEvent->key() == Qt::Key_Insert && nonKeypadMods == Qt::NoModifier) {
                toggleCurrentSelectionAndAdvance();
                return true;
            }

            if (keyEvent->key() == Qt::Key_Space && keyEvent->modifiers() == Qt::NoModifier) {
                handleSpaceKey();
                return true;
            }
    }

    return QWidget::eventFilter(watched, event);
}

void FilePane::onUrlChanged(const QUrl &url)
{
    // Hvis brugeren navigerer op via KUrlNavigator (fx sti-brødkrummer), husk den forrige mappe
    if (!m_pendingSelectUrl.isValid() && m_currentUrl.isValid()) {
        const QUrl parentOfPrevious = KIO::upUrl(m_currentUrl);
        if (parentOfPrevious.isValid()
            && parentOfPrevious.adjusted(QUrl::StripTrailingSlash)
            == url.adjusted(QUrl::StripTrailingSlash)) {
            m_pendingSelectUrl = m_currentUrl;
            }
    }

    m_currentUrl = url;
    m_needsInitialFocus = true;

    cancelDirectorySizeJob();
    cancelFreeSpaceJob();
    m_lastFreeSpaceUrl.clear();
    m_calculatedDirSizes.clear();
    m_treeView->selectionModel()->clearSelection();

    const QUrl parentUrl = KIO::upUrl(url);
    const bool hasParent = parentUrl.isValid() && parentUrl != url;
    m_upButton->setEnabled(hasParent);
    m_parentProxyModel->setHasParentDir(hasParent);

    m_dirModel->dirLister()->openUrl(url);
    updateStatusBar();
    updateFreeSpace();
    Q_EMIT urlChanged(url);

}

void FilePane::handleItemActivated(const QModelIndex &index)
{
    if (!index.isValid()) {
        return;
    }

    if (m_parentProxyModel->isParentDirIndex(index)) {
        goUp();
        return;
    }

    const KFileItem item = itemForViewIndex(index);
    if (item.isNull()) {
        return;
    }

    if (item.isDir()) {
        m_pendingSelectUrl.clear();
        m_urlNavigator->setLocationUrl(item.url());
    } else {
        auto *job = new KIO::OpenUrlJob(item.url(), this);
        job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, this));
        job->start();
    }
}

void FilePane::onDirectoryListingCompleted()
{
    applyPendingSelection(true);
    updateStatusBar();
    updateFreeSpace();
}

void FilePane::onProxyRowsInserted(const QModelIndex &parent, int, int)
{
    if (!parent.isValid() && m_pendingSelectUrl.isValid()) {
        applyPendingSelection(false);
    }
}

void FilePane::goUp()
{
    const QUrl current = currentUrl();
    const QUrl parentUrl = KIO::upUrl(current);
    if (parentUrl.isValid() && parentUrl != current) {
        m_pendingSelectUrl = current;
        m_urlNavigator->setLocationUrl(parentUrl);
    }
    Q_EMIT activated(this);
    focusView();
}

void FilePane::applyPendingSelection(bool listingFinished)
{
    if (!m_needsInitialFocus && !m_pendingSelectUrl.isValid()) {
        return;
    }

    if (m_parentProxyModel->rowCount() == 0) {
        if (listingFinished) {
            m_pendingSelectUrl.clear();
            m_needsInitialFocus = false;
        }
        return;
    }

    QItemSelectionModel *selModel = m_treeView->selectionModel();

    if (m_pendingSelectUrl.isValid()) {
        const QUrl targetNormalized = m_pendingSelectUrl.adjusted(QUrl::StripTrailingSlash);
        QModelIndex foundViewIdx;

        // Hurtigt opslag via KDirModel::indexForUrl
        const QModelIndex dirIdx = m_dirModel->indexForUrl(m_pendingSelectUrl);
        if (dirIdx.isValid()) {
            const QModelIndex sortIdx = m_sortProxyModel->mapFromSource(dirIdx);
            if (sortIdx.isValid()) {
                foundViewIdx = m_parentProxyModel->mapFromSource(sortIdx);
            }
        }

        // Fallback til normaliseret URL-sammenligning (håndterer evt. trailing slash-forskelle)
        if (!foundViewIdx.isValid()) {
            const int count = m_parentProxyModel->rowCount();
            for (int row = 0; row < count; ++row) {
                const QModelIndex viewIdx = m_parentProxyModel->index(row, KDirModel::Name);
                const KFileItem item = itemForViewIndex(viewIdx);
                if (!item.isNull()
                    && item.url().adjusted(QUrl::StripTrailingSlash) == targetNormalized) {
                    foundViewIdx = viewIdx;
                break;
                    }
            }
        }

        if (foundViewIdx.isValid()) {
            selModel->setCurrentIndex(
                foundViewIdx,
                QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows
            );
            m_treeView->scrollTo(foundViewIdx, QAbstractItemView::PositionAtCenter);
            m_pendingSelectUrl.clear();
            m_needsInitialFocus = false;
            return;
        }

        if (!listingFinished) {
            return;
        }

        m_pendingSelectUrl.clear();
    }

    if (m_needsInitialFocus && listingFinished) {
        // Sæt række 0 som aktiv og markeret, hvis brugeren ikke allerede har valgt noget
        if (!m_treeView->currentIndex().isValid() || selModel->selectedRows().isEmpty()) {
            const QModelIndex firstIdx = m_parentProxyModel->index(0, KDirModel::Name);
            if (firstIdx.isValid()) {
                selModel->setCurrentIndex(
                    firstIdx,
                    QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows
                );
                m_treeView->scrollTo(firstIdx, QAbstractItemView::EnsureVisible);
            }
        }
        m_needsInitialFocus = false;
    }
}

KFileItem FilePane::itemForViewIndex(const QModelIndex &viewIndex) const
{
    if (!viewIndex.isValid() || m_parentProxyModel->isParentDirIndex(viewIndex)) {
        return {};
    }
    const QModelIndex sortIdx = m_parentProxyModel->mapToSource(viewIndex);
    if (!sortIdx.isValid()) {
        return {};
    }
    const QModelIndex dirIdx = m_sortProxyModel->mapToSource(sortIdx);
    if (!dirIdx.isValid()) {
        return {};
    }
    return m_dirModel->itemForIndex(dirIdx);
}

QModelIndexList FilePane::realSelectedRows() const
{
    QModelIndexList rows;
    const QModelIndexList rawRows = m_treeView->selectionModel()->selectedRows();
    for (const QModelIndex &viewIdx : rawRows) {
        if (!m_parentProxyModel->isParentDirIndex(viewIdx)) {
            rows.append(viewIdx);
        }
    }
    return rows;
}

void FilePane::toggleCurrentSelectionAndAdvance()
{
    if (m_parentProxyModel->rowCount() == 0) {
        return;
    }

    QItemSelectionModel *selModel = m_treeView->selectionModel();
    QModelIndex currentIdx = m_treeView->currentIndex();
    if (!currentIdx.isValid()) {
        currentIdx = m_parentProxyModel->index(0, 0);
        selModel->setCurrentIndex(currentIdx, QItemSelectionModel::NoUpdate);
    }

    // ".." må aldrig markeres som filoperation – ryk blot videre ned
    if (!m_parentProxyModel->isParentDirIndex(currentIdx)) {
        selModel->select(currentIdx, QItemSelectionModel::Toggle | QItemSelectionModel::Rows);
    }

    const int nextRow = currentIdx.row() + 1;
    if (nextRow < m_parentProxyModel->rowCount(currentIdx.parent())) {
        const QModelIndex nextIdx = m_parentProxyModel->index(nextRow, currentIdx.column(), currentIdx.parent());
        selModel->setCurrentIndex(nextIdx, QItemSelectionModel::NoUpdate);
        m_treeView->scrollTo(nextIdx);
    }
}

void FilePane::handleSpaceKey()
{
    if (m_parentProxyModel->rowCount() == 0) {
        return;
    }

    QItemSelectionModel *selModel = m_treeView->selectionModel();
    QModelIndex currentIdx = m_treeView->currentIndex();
    if (!currentIdx.isValid()) {
        currentIdx = m_parentProxyModel->index(0, 0);
        selModel->setCurrentIndex(currentIdx, QItemSelectionModel::NoUpdate);
    }

    if (m_parentProxyModel->isParentDirIndex(currentIdx)) {
        return;
    }

    const KFileItem item = itemForViewIndex(currentIdx);
    if (item.isNull()) {
        return;
    }

    if (item.isDir()) {
        selModel->select(currentIdx, QItemSelectionModel::Select | QItemSelectionModel::Rows);
        calculateDirectorySize(item);
    } else {
        selModel->select(currentIdx, QItemSelectionModel::Toggle | QItemSelectionModel::Rows);
    }
}

void FilePane::calculateDirectorySize(const KFileItem &item)
{
    cancelDirectorySizeJob();

    const QUrl dirUrl = item.url();
    const QString dirName = item.name();

    m_statusLabel->setText(i18n("Beregner størrelse for %1...", dirName));

    m_dirSizeJob = KIO::directorySize(dirUrl);
    connect(m_dirSizeJob, &KJob::result, this, [this, dirUrl, dirName](KJob *job) {
        auto *sizeJob = qobject_cast<KIO::DirectorySizeJob *>(job);
        if (!sizeJob) {
            return;
        }

        if (m_dirSizeJob == sizeJob) {
            m_dirSizeJob.clear();
        }

        if (sizeJob->error() != 0) {
            updateStatusBar();
            return;
        }

        const KIO::filesize_t dirSize = sizeJob->totalSize();
        m_calculatedDirSizes.insert(dirUrl, dirSize);

        KFormat fmt;
        const QModelIndexList selectedRows = realSelectedRows();

        if (selectedRows.size() > 1) {
            KIO::filesize_t totalSelectedSize = 0;
            for (const QModelIndex &viewIdx : selectedRows) {
                const KFileItem selItem = itemForViewIndex(viewIdx);
                if (selItem.isNull()) {
                    continue;
                }
                if (selItem.isDir()) {
                    totalSelectedSize += m_calculatedDirSizes.value(selItem.url(), 0);
                } else {
                    totalSelectedSize += selItem.size();
                }
            }

            m_statusLabel->setText(i18np(
                "1 element valgt (%2) — %3: %4",
                                         "%1 elementer valgt (%2) — %3: %4",
                                         selectedRows.size(),
                                         fmt.formatByteSize(totalSelectedSize),
                                         dirName,
                                         fmt.formatByteSize(dirSize)
            ));
        } else {
            const QString filesText = i18np("1 fil", "%1 filer", sizeJob->totalFiles());
            const QString dirsText = i18np("1 mappe", "%1 mapper", sizeJob->totalSubdirs());
            m_statusLabel->setText(i18n("%1: %2 (%3, %4)",
                                        dirName,
                                        fmt.formatByteSize(dirSize),
                                        filesText,
                                        dirsText));
        }
    });
}

void FilePane::cancelDirectorySizeJob()
{
    if (m_dirSizeJob) {
        m_dirSizeJob->kill(KJob::Quietly);
        m_dirSizeJob.clear();
    }
}

void FilePane::cancelFreeSpaceJob()
{
    if (m_freeSpaceJob) {
        m_freeSpaceJob->kill(KJob::Quietly);
        m_freeSpaceJob.clear();
    }
}

void FilePane::updateStatusBar()
{
    KFormat fmt;
    const QModelIndexList selectedRows = realSelectedRows();

    if (!selectedRows.isEmpty()) {
        KIO::filesize_t totalSize = 0;
        int fileCount = 0;
        int dirCount = 0;

        for (const QModelIndex &viewIdx : selectedRows) {
            const KFileItem item = itemForViewIndex(viewIdx);
            if (item.isNull()) {
                continue;
            }
            if (item.isDir()) {
                ++dirCount;
                totalSize += m_calculatedDirSizes.value(item.url(), 0);
            } else {
                ++fileCount;
                totalSize += item.size();
            }
        }

        const int totalCount = fileCount + dirCount;
        if (totalCount > 0) {
            if (dirCount == 0) {
                m_statusLabel->setText(i18np(
                    "1 fil valgt (%2)",
                                             "%1 filer valgt (%2)",
                                             fileCount,
                                             fmt.formatByteSize(totalSize)
                ));
            } else if (fileCount == 0) {
                m_statusLabel->setText(i18np(
                    "1 mappe valgt (%2)",
                                             "%1 mapper valgt (%2)",
                                             dirCount,
                                             fmt.formatByteSize(totalSize)
                ));
            } else {
                m_statusLabel->setText(i18np(
                    "1 element valgt (%2)",
                                             "%1 elementer valgt (%2)",
                                             totalCount,
                                             fmt.formatByteSize(totalSize)
                ));
            }
            return;
        }
    }

    // Intet valgt: vis samlet antal filer, mapper og filstørrelse i mappen
    KIO::filesize_t totalFileSize = 0;
    int fileCount = 0;
    int dirCount = 0;

    const int rows = m_parentProxyModel->rowCount();
    for (int row = 0; row < rows; ++row) {
        const QModelIndex idx = m_parentProxyModel->index(row, 0);
        if (m_parentProxyModel->isParentDirIndex(idx)) {
            continue;
        }
        const KFileItem item = itemForViewIndex(idx);
        if (item.isNull()) {
            continue;
        }
        if (item.isDir()) {
            ++dirCount;
        } else {
            ++fileCount;
            totalFileSize += item.size();
        }
    }

    if (fileCount == 0 && dirCount == 0) {
        m_statusLabel->setText(i18n("Tom mappe"));
    } else if (dirCount == 0) {
        m_statusLabel->setText(i18np(
            "1 fil (%2)",
                                     "%1 filer (%2)",
                                     fileCount,
                                     fmt.formatByteSize(totalFileSize)
        ));
    } else if (fileCount == 0) {
        m_statusLabel->setText(i18np(
            "1 mappe",
            "%1 mapper",
            dirCount
        ));
    } else {
        const QString filesText = i18np("1 fil", "%1 filer", fileCount);
        const QString dirsText = i18np("1 mappe", "%1 mapper", dirCount);
        m_statusLabel->setText(i18n("%1, %2 (%3)",
                                    filesText,
                                    dirsText,
                                    fmt.formatByteSize(totalFileSize)));
    }
}

void FilePane::updateFreeSpace()
{
    cancelFreeSpaceJob();

    const QUrl url = currentUrl();
    if (!url.isValid()) {
        m_freeSpaceLabel->clear();
        return;
    }

    if (url != m_lastFreeSpaceUrl) {
        m_freeSpaceLabel->clear();
    }

    m_freeSpaceJob = KIO::fileSystemFreeSpace(url);
    connect(m_freeSpaceJob, &KJob::result, this, [this, url](KJob *job) {
        auto *spaceJob = qobject_cast<KIO::FileSystemFreeSpaceJob *>(job);
        if (!spaceJob) {
            return;
        }

        if (m_freeSpaceJob == spaceJob) {
            m_freeSpaceJob.clear();
        }

        if (url != currentUrl()) {
            return;
        }

        if (spaceJob->error() == 0 && spaceJob->size() > 0) {
            m_lastFreeSpaceUrl = url;
            KFormat fmt;
            m_freeSpaceLabel->setText(i18n("%1 ledig af %2",
                                           fmt.formatByteSize(spaceJob->availableSize()),
                                           fmt.formatByteSize(spaceJob->size())));
        } else {
            m_lastFreeSpaceUrl.clear();
            m_freeSpaceLabel->clear();
        }
    });
}

void FilePane::updateVisualState()
{
    // Brug KColorScheme til at fremhæve det aktive panels statuslinje efter Plasma-temaet
    KColorScheme scheme(QPalette::Active, m_isActive ? KColorScheme::Selection : KColorScheme::Window);
    QPalette pal = m_statusBarWidget->palette();
    pal.setColor(QPalette::Window, scheme.background().color());
    pal.setColor(QPalette::WindowText, scheme.foreground().color());

    m_statusBarWidget->setAutoFillBackground(true);
    m_statusBarWidget->setPalette(pal);
    m_statusLabel->setPalette(pal);
    m_freeSpaceLabel->setPalette(pal);
}
