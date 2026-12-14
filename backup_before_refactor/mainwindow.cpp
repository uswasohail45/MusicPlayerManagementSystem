#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAction>
#include <QBrush>
#include <QButtonGroup>
#include <QCloseEvent>
#include <QColor>
#include <QComboBox>
#include <QCompleter>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QMediaMetaData>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QSize>
#include <QSpinBox>
#include <QStandardPaths>
#include <QStyle>
#include <QTableWidgetItem>
#include <QUrl>
#include <QVBoxLayout>

// ============================================================================
// Constructor & Destructor
// ============================================================================

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    ui = new Ui::MainWindow;
    navButtonGroup = new QButtonGroup(this);
    audioPlayer = new AudioPlayer(this);
    metadataProbePlayer = new QMediaPlayer(this);

    playingSongId = -1;
    activeProbeSongId = -1;
    lastProbedSongId = 0;
    isUserSeeking = false;
    repeatAllEnabled = false;
    isPerformingUndo = false;
    hasUnsavedPlaylistChanges = false;

    ui->setupUi(this);

    setWindowTitle("MusicFlow — Music Player Management System");
    setWindowIcon(QIcon(":/icons/logo.svg"));

    // Initialize visual styling, icons, navigation, tables, audio, and signals
    loadStyleSheet();
    setupIcons();
    setupNavigation();
    setupTables();
    setupAudio();
    setupConnections();

    // Open on My Playlist by default, then restore the previous saved session if present
    switchToPage(PlaylistPage);
    restorePreviousSession();
    refreshPlaylistTable();
    refreshRequestsTable();
    refreshRepeatAllPage();
    refreshHistoryTable();
    updateUndoButtonsState();
    updateAllEmptyStates();
}

MainWindow::~MainWindow()
{
    if (audioPlayer != nullptr) {
        audioPlayer->stop();
    }
    if (metadataProbePlayer != nullptr) {
        metadataProbePlayer->stop();
    }
    delete ui;
}

// Automatically saves the current session when MusicFlow is closed normally
void MainWindow::closeEvent(QCloseEvent *event)
{
    if (audioPlayer != nullptr) {
        audioPlayer->stop();
    }
    if (metadataProbePlayer != nullptr) {
        metadataProbePlayer->stop();
    }

    saveCurrentSession();
    event->accept();
}

// ============================================================================
// Modular GUI & Audio Initialization Helpers
// ============================================================================

void MainWindow::loadStyleSheet()
{
    QFile styleFile(":/styles/musicflow.qss");
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString styleSheet = QString::fromUtf8(styleFile.readAll());
        setStyleSheet(styleSheet);
        styleFile.close();
    }
}

QPixmap MainWindow::loadSvgPixmap(const QString &resourcePath, int width, int height) const
{
    QIcon icon(resourcePath);
    return icon.pixmap(QSize(width, height));
}

void MainWindow::setupIcons()
{
    // Branding & artwork placeholders
    ui->brandLogoLabel->setPixmap(loadSvgPixmap(":/icons/logo.svg", 42, 42));
    resetAlbumArtworkPlaceholder();
    ui->repeatDiscIconLabel->setPixmap(loadSvgPixmap(":/icons/disc.svg", 52, 52));
    ui->repeatLoopIconLabel->setPixmap(loadSvgPixmap(":/icons/loop.svg", 20, 20));

    // Empty-state illustrations
    ui->playlistEmptyIconLabel->setPixmap(loadSvgPixmap(":/icons/playlist.svg", 54, 54));
    ui->requestsEmptyIconLabel->setPixmap(loadSvgPixmap(":/icons/requests.svg", 50, 50));
    ui->repeatEmptyIconLabel->setPixmap(loadSvgPixmap(":/icons/loop.svg", 48, 48));
    ui->historyEmptyIconLabel->setPixmap(loadSvgPixmap(":/icons/history.svg", 50, 50));

    // Sidebar navigation icons
    QSize navIconSize(19, 19);
    ui->navPlaylistButton->setIcon(QIcon(":/icons/playlist.svg"));
    ui->navPlaylistButton->setIconSize(navIconSize);

    ui->navRequestsButton->setIcon(QIcon(":/icons/requests.svg"));
    ui->navRequestsButton->setIconSize(navIconSize);

    ui->navRepeatAllButton->setIcon(QIcon(":/icons/repeat.svg"));
    ui->navRepeatAllButton->setIconSize(navIconSize);

    ui->navHistoryButton->setIcon(QIcon(":/icons/history.svg"));
    ui->navHistoryButton->setIconSize(navIconSize);

    // Search input leading icons
    ui->playlistSearchEdit->addAction(QIcon(":/icons/search.svg"), QLineEdit::LeadingPosition);
    ui->requestSearchEdit->addAction(QIcon(":/icons/search.svg"), QLineEdit::LeadingPosition);

    // Playlist page button icons
    QSize btnIconSize(16, 16);
    ui->importAudioButton->setIcon(QIcon(":/icons/import.svg"));
    ui->importAudioButton->setIconSize(btnIconSize);

    ui->savePlaylistButton->setIcon(QIcon(":/icons/save.svg"));
    ui->savePlaylistButton->setIconSize(btnIconSize);

    ui->loadPlaylistButton->setIcon(QIcon(":/icons/folder.svg"));
    ui->loadPlaylistButton->setIconSize(btnIconSize);

    ui->playlistUndoButton->setIcon(QIcon(":/icons/undo.svg"));
    ui->playlistUndoButton->setIconSize(btnIconSize);

    ui->addSongButton->setIcon(QIcon(":/icons/add.svg"));
    ui->addSongButton->setIconSize(btnIconSize);

    ui->editSongButton->setIcon(QIcon(":/icons/edit.svg"));
    ui->editSongButton->setIconSize(btnIconSize);

    ui->deleteSongButton->setIcon(QIcon(":/icons/delete.svg"));
    ui->deleteSongButton->setIconSize(btnIconSize);

    ui->insertFrontButton->setIcon(QIcon(":/icons/insert-front.svg"));
    ui->insertFrontButton->setIconSize(btnIconSize);

    ui->insertEndButton->setIcon(QIcon(":/icons/insert-end.svg"));
    ui->insertEndButton->setIconSize(btnIconSize);

    ui->insertAfterButton->setIcon(QIcon(":/icons/insert-after.svg"));
    ui->insertAfterButton->setIconSize(btnIconSize);

    // Song Requests page button icons
    ui->searchRequestButton->setIcon(QIcon(":/icons/search.svg"));
    ui->searchRequestButton->setIconSize(btnIconSize);

    ui->addRequestButton->setIcon(QIcon(":/icons/add.svg"));
    ui->addRequestButton->setIconSize(btnIconSize);

    ui->editRequestButton->setIcon(QIcon(":/icons/edit.svg"));
    ui->editRequestButton->setIconSize(btnIconSize);

    ui->deleteRequestButton->setIcon(QIcon(":/icons/delete.svg"));
    ui->deleteRequestButton->setIconSize(btnIconSize);

    ui->processFirstRequestButton->setIcon(QIcon(":/icons/process.svg"));
    ui->processFirstRequestButton->setIconSize(btnIconSize);

    // Repeat-All & Playback History button icons
    ui->repeatAllToggleButton->setIcon(QIcon(":/icons/repeat.svg"));
    ui->repeatAllToggleButton->setIconSize(btnIconSize);

    ui->historyUndoButton->setIcon(QIcon(":/icons/undo.svg"));
    ui->historyUndoButton->setIconSize(btnIconSize);

    ui->clearHistoryButton->setIcon(QIcon(":/icons/delete.svg"));
    ui->clearHistoryButton->setIconSize(btnIconSize);

    // Persistent bottom playback bar icons
    ui->shuffleButton->setIcon(QIcon(":/icons/shuffle.svg"));
    ui->shuffleButton->setIconSize(QSize(16, 16));

    ui->previousButton->setIcon(QIcon(":/icons/previous.svg"));
    ui->previousButton->setIconSize(QSize(18, 18));

    updatePlayPauseButtonIcon(false);
    ui->playPauseButton->setIconSize(QSize(20, 20));

    ui->stopButton->setIcon(QIcon(":/icons/stop.svg"));
    ui->stopButton->setIconSize(QSize(16, 16));

    ui->nextButton->setIcon(QIcon(":/icons/next.svg"));
    ui->nextButton->setIconSize(QSize(18, 18));

    ui->repeatButton->setIcon(QIcon(":/icons/repeat.svg"));
    ui->repeatButton->setIconSize(QSize(16, 16));

    updateVolumeIcon();
    ui->volumeIconButton->setIconSize(QSize(18, 18));

    // Polished final application information in sidebar footer
    ui->sidebarFooterTitle->setText("MusicFlow Desktop");
    ui->sidebarFooterDesc->setText("C++17 • Qt 6 Widgets\nAll Core Modules Active");
}

void MainWindow::setupNavigation()
{
    navButtonGroup->setExclusive(true);
    navButtonGroup->addButton(ui->navPlaylistButton, PlaylistPage);
    navButtonGroup->addButton(ui->navRequestsButton, RequestsPage);
    navButtonGroup->addButton(ui->navRepeatAllButton, RepeatAllPage);
    navButtonGroup->addButton(ui->navHistoryButton, HistoryPage);

    connect(navButtonGroup, &QButtonGroup::idClicked, this, &MainWindow::switchToPage);
}

void MainWindow::configureBaseTable(QTableWidget *table)
{
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(44);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setFocusPolicy(Qt::NoFocus);
    table->horizontalHeader()->setHighlightSections(false);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
}

void MainWindow::setupTables()
{
    // 1. My Playlist table: ID, Title, Artist, Duration
    configureBaseTable(ui->playlistTableWidget);
    ui->playlistTableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    ui->playlistTableWidget->setColumnWidth(0, 80);
    ui->playlistTableWidget->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    ui->playlistTableWidget->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    ui->playlistTableWidget->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);
    ui->playlistTableWidget->setColumnWidth(3, 120);

    // 2. Song Requests table: Request ID, Song Title, Artist, Requester, Queue Position
    configureBaseTable(ui->requestsTableWidget);
    ui->requestsTableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    ui->requestsTableWidget->setColumnWidth(0, 105);
    ui->requestsTableWidget->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    ui->requestsTableWidget->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    ui->requestsTableWidget->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    ui->requestsTableWidget->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
    ui->requestsTableWidget->setColumnWidth(4, 130);

    // 3. Repeat-All Circular Order table: Loop #, Song Title, Artist, Next in Loop
    configureBaseTable(ui->repeatOrderTableWidget);
    ui->repeatOrderTableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    ui->repeatOrderTableWidget->setColumnWidth(0, 85);
    ui->repeatOrderTableWidget->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    ui->repeatOrderTableWidget->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    ui->repeatOrderTableWidget->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);

    // 4. Playback History table: Song Title, Artist, Duration, Playback Date, Playback Time
    configureBaseTable(ui->historyTableWidget);
    ui->historyTableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    ui->historyTableWidget->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    ui->historyTableWidget->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Fixed);
    ui->historyTableWidget->setColumnWidth(2, 95);
    ui->historyTableWidget->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);
    ui->historyTableWidget->setColumnWidth(3, 120);
    ui->historyTableWidget->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
    ui->historyTableWidget->setColumnWidth(4, 120);
}

void MainWindow::setupAudio()
{
    int initialVolume = ui->volumeSlider->value();
    audioPlayer->setVolumePercent(initialVolume);
    ui->volumeValueLabel->setText(QString::number(initialVolume) + "%");
    ui->progressSlider->setRange(0, 0);
    ui->progressSlider->setValue(0);

    connect(audioPlayer, &AudioPlayer::positionUpdated,
            this, &MainWindow::handleAudioPositionUpdated);
    connect(audioPlayer, &AudioPlayer::durationUpdated,
            this, &MainWindow::handleAudioDurationUpdated);
    connect(audioPlayer, &AudioPlayer::playbackStateUpdated,
            this, &MainWindow::handlePlaybackStateUpdated);
    connect(audioPlayer, &AudioPlayer::trackFinished,
            this, &MainWindow::handleTrackFinished);
    connect(audioPlayer, &AudioPlayer::metadataUpdated,
            this, &MainWindow::handleAudioMetadataUpdated);
    connect(audioPlayer, &AudioPlayer::errorMessageOccurred,
            this, &MainWindow::handleAudioError);

    connect(metadataProbePlayer, &QMediaPlayer::mediaStatusChanged,
            this, &MainWindow::handleMetadataProbeStatusChanged);
    connect(metadataProbePlayer, &QMediaPlayer::errorOccurred,
            this, &MainWindow::handleMetadataProbeError);
}

void MainWindow::setupConnections()
{
    // ===== Phase 3: Playlist (Doubly Linked List) Actions =====
    connect(ui->importAudioButton, &QPushButton::clicked, this, &MainWindow::handleImportAudio);
    connect(ui->addSongButton, &QPushButton::clicked, this, &MainWindow::handleAddSong);
    connect(ui->editSongButton, &QPushButton::clicked, this, &MainWindow::handleEditSong);
    connect(ui->deleteSongButton, &QPushButton::clicked, this, &MainWindow::handleDeleteSong);
    connect(ui->insertFrontButton, &QPushButton::clicked, this, &MainWindow::handleInsertAtFront);
    connect(ui->insertEndButton, &QPushButton::clicked, this, &MainWindow::handleInsertAtEnd);
    connect(ui->insertAfterButton, &QPushButton::clicked, this, &MainWindow::handleInsertAfterSelected);

    connect(ui->playlistSearchEdit, &QLineEdit::textChanged,
            this, &MainWindow::handlePlaylistSearchChanged);
    connect(ui->playlistTableWidget, &QTableWidget::cellClicked,
            this, &MainWindow::handlePlaylistRowClicked);
    connect(ui->playlistTableWidget, &QTableWidget::cellDoubleClicked,
            this, &MainWindow::handlePlaylistRowDoubleClicked);

    // ===== Phase 4: Actual Qt 6 Multimedia Playback Controls =====
    connect(ui->playPauseButton, &QPushButton::clicked, this, &MainWindow::handlePlayPause);
    connect(ui->stopButton, &QPushButton::clicked, this, &MainWindow::handleStop);
    connect(ui->nextButton, &QPushButton::clicked, this, &MainWindow::handleNextSong);
    connect(ui->previousButton, &QPushButton::clicked, this, &MainWindow::handlePreviousSong);

    connect(ui->progressSlider, &QSlider::sliderPressed,
            this, &MainWindow::handleProgressSliderPressed);
    connect(ui->progressSlider, &QSlider::sliderMoved,
            this, &MainWindow::handleProgressSliderMoved);
    connect(ui->progressSlider, &QSlider::sliderReleased,
            this, &MainWindow::handleProgressSliderReleased);

    connect(ui->volumeSlider, &QSlider::valueChanged,
            this, &MainWindow::handleVolumeSliderChanged);
    connect(ui->volumeIconButton, &QPushButton::clicked,
            this, &MainWindow::handleToggleMute);

    // ===== Phase 5: Song Requests (Singly Linked List FIFO) Actions =====
    connect(ui->addRequestButton, &QPushButton::clicked, this, &MainWindow::handleAddRequest);
    connect(ui->editRequestButton, &QPushButton::clicked, this, &MainWindow::handleEditRequest);
    connect(ui->deleteRequestButton, &QPushButton::clicked, this, &MainWindow::handleDeleteRequest);
    connect(ui->searchRequestButton, &QPushButton::clicked, this, &MainWindow::handleSearchRequest);
    connect(ui->requestSearchEdit, &QLineEdit::textChanged,
            this, &MainWindow::handleRequestSearchChanged);
    connect(ui->processFirstRequestButton, &QPushButton::clicked,
            this, &MainWindow::handleProcessFirstRequest);

    // ===== Phase 6: Repeat-All (Circular Singly Linked List) Actions =====
    connect(ui->repeatAllToggleButton, &QPushButton::toggled,
            this, &MainWindow::handleRepeatAllToggled);
    connect(ui->repeatButton, &QPushButton::toggled,
            this, &MainWindow::handleBottomRepeatToggled);
    connect(ui->repeatOrderTableWidget, &QTableWidget::cellDoubleClicked,
            this, &MainWindow::handleRepeatOrderRowDoubleClicked);

    // ===== Phase 7: Playback History & Undo (Linked Stacks) Actions =====
    connect(ui->playlistUndoButton, &QPushButton::clicked, this, &MainWindow::handleUndo);
    connect(ui->historyUndoButton, &QPushButton::clicked, this, &MainWindow::handleUndo);
    connect(ui->clearHistoryButton, &QPushButton::clicked, this, &MainWindow::handleClearHistory);

    // ===== Phase 8: File Handling (Save & Load Playlist) Actions =====
    connect(ui->savePlaylistButton, &QPushButton::clicked, this, &MainWindow::handleSavePlaylist);
    connect(ui->loadPlaylistButton, &QPushButton::clicked, this, &MainWindow::handleLoadPlaylist);

    connect(ui->shuffleButton, &QPushButton::toggled,
            this, &MainWindow::handleShufflePreviewToggled);
}

// ============================================================================
// Navigation & Visual Helpers
// ============================================================================

void MainWindow::switchToPage(int pageIndex)
{
    ui->pagesStackedWidget->setCurrentIndex(pageIndex);

    switch (pageIndex) {
    case PlaylistPage:
        ui->navPlaylistButton->setChecked(true);
        ui->statusbar->showMessage("Viewing: My Playlist  •  Doubly Linked List & Undo Active");
        break;
    case RequestsPage:
        ui->navRequestsButton->setChecked(true);
        refreshRequestsTable();
        ui->statusbar->showMessage("Viewing: Song Requests  •  Singly Linked List (FIFO) Active");
        break;
    case RepeatAllPage:
        ui->navRepeatAllButton->setChecked(true);
        refreshRepeatAllPage();
        ui->statusbar->showMessage("Viewing: Repeat-All  •  Circular Singly Linked List Active");
        break;
    case HistoryPage:
        ui->navHistoryButton->setChecked(true);
        refreshHistoryTable();
        ui->statusbar->showMessage("Viewing: Playback History  •  Linked Stack (LIFO) Active");
        break;
    default:
        break;
    }
}

void MainWindow::updateEmptyStateForTable(QTableWidget *table, QFrame *emptyStateFrame)
{
    bool isEmpty = (table->rowCount() == 0);
    emptyStateFrame->setVisible(isEmpty);

    if (isEmpty) {
        int headerHeight = table->horizontalHeader()->sizeHint().height();
        if (headerHeight > 0) {
            table->setFixedHeight(headerHeight + 2);
        } else {
            table->setFixedHeight(40);
        }
    } else {
        table->setMinimumHeight(0);
        table->setMaximumHeight(QWIDGETSIZE_MAX);
    }
}

void MainWindow::updateAllEmptyStates()
{
    updateEmptyStateForTable(ui->playlistTableWidget, ui->playlistEmptyStateFrame);
    updateEmptyStateForTable(ui->requestsTableWidget, ui->requestsEmptyStateFrame);
    updateEmptyStateForTable(ui->repeatOrderTableWidget, ui->repeatEmptyStateFrame);
    updateEmptyStateForTable(ui->historyTableWidget, ui->historyEmptyStateFrame);
}

void MainWindow::showUnimplementedNotice(const QString &featureName)
{
    ui->statusbar->showMessage(
        QString("\"%1\" is not connected yet and will be implemented in the next phase.")
            .arg(featureName),
        5000);
}

void MainWindow::handleUnimplementedButtonClicked()
{
    QObject *senderObj = sender();
    if (senderObj != nullptr) {
        QString featureName = senderObj->property("futureFeature").toString();
        if (!featureName.isEmpty()) {
            showUnimplementedNotice(featureName);
        }
    }
}

void MainWindow::handleShufflePreviewToggled(bool /*enabled*/)
{
    showUnimplementedNotice("Shuffle Playback");
}

// ============================================================================
// Playlist Table & Dialog Helpers (Doubly Linked List <-> GUI)
// ============================================================================

QString MainWindow::formatDurationMs(long long durationMs) const
{
    if (durationMs < 0) {
        durationMs = 0;
    }

    long long totalSeconds = durationMs / 1000;
    long long hours = totalSeconds / 3600;
    long long minutes = (totalSeconds % 3600) / 60;
    long long seconds = totalSeconds % 60;

    if (hours > 0) {
        return QString("%1:%2:%3")
            .arg(hours)
            .arg(minutes, 2, 10, QChar('0'))
            .arg(seconds, 2, 10, QChar('0'));
    }

    return QString("%1:%2")
        .arg(minutes, 2, 10, QChar('0'))
        .arg(seconds, 2, 10, QChar('0'));
}

int MainWindow::getSelectedPlaylistSongId() const
{
    int selectedRow = ui->playlistTableWidget->currentRow();
    if (selectedRow < 0) {
        return -1;
    }

    QTableWidgetItem *idItem = ui->playlistTableWidget->item(selectedRow, 0);
    if (idItem == nullptr) {
        return -1;
    }

    return idItem->text().toInt();
}

void MainWindow::refreshPlaylistTable()
{
    ui->playlistTableWidget->setRowCount(0);

    QString query = ui->playlistSearchEdit->text().trimmed();
    Node *currentNode = playlist.getCurrent();
    int rowToSelect = -1;

    Node *temp = playlist.getHead();
    while (temp != nullptr) {
        QString idText = QString::number(temp->data.id);
        QString titleText = QString::fromStdString(temp->data.title);
        QString artistText = QString::fromStdString(temp->data.artist);
        QString durationText = formatDurationMs(temp->data.durationMs);

        bool matchesSearch = false;
        if (query.isEmpty()) {
            matchesSearch = true;
        } else if (idText.contains(query, Qt::CaseInsensitive)
                   || titleText.contains(query, Qt::CaseInsensitive)
                   || artistText.contains(query, Qt::CaseInsensitive)) {
            matchesSearch = true;
        }

        if (matchesSearch) {
            int row = ui->playlistTableWidget->rowCount();
            ui->playlistTableWidget->insertRow(row);

            bool audioMissing = false;
            if (!temp->data.filePath.empty()) {
                QString pathStr = QString::fromStdString(temp->data.filePath);
                if (!QFileInfo::exists(pathStr)) {
                    audioMissing = true;
                }
            }

            QTableWidgetItem *idItem = new QTableWidgetItem(idText);
            QTableWidgetItem *titleItem = new QTableWidgetItem(
                audioMissing ? (titleText + "  [Audio Unavailable]") : titleText);
            QTableWidgetItem *artistItem = new QTableWidgetItem(artistText);
            QTableWidgetItem *durItem = new QTableWidgetItem(durationText);

            if (audioMissing) {
                titleItem->setForeground(QBrush(QColor("#FCA5A5")));
                titleItem->setToolTip(
                    "Audio file not found on disk. Select this song and click Edit Song to locate a replacement file.");
            }

            ui->playlistTableWidget->setItem(row, 0, idItem);
            ui->playlistTableWidget->setItem(row, 1, titleItem);
            ui->playlistTableWidget->setItem(row, 2, artistItem);
            ui->playlistTableWidget->setItem(row, 3, durItem);

            if (playingSongId != -1 && temp->data.id == playingSongId) {
                rowToSelect = row;
            } else if (playingSongId == -1 && temp == currentNode) {
                rowToSelect = row;
            }
        }

        temp = temp->next;
    }

    if (rowToSelect >= 0) {
        ui->playlistTableWidget->selectRow(rowToSelect);
    }

    int totalSongs = playlist.getSize();
    if (totalSongs == 1) {
        ui->playlistTotalSongsLabel->setText("1 Track");
    } else {
        ui->playlistTotalSongsLabel->setText(QString("%1 Tracks").arg(totalSongs));
    }
    ui->playlistTotalDurationLabel->setText(formatDurationMs(playlist.getTotalDurationMs()));

    if (playlist.isEmpty()) {
        ui->playlistEmptyTitleLabel->setText("Your playlist is currently empty");
        ui->playlistEmptyDescLabel->setText(
            "Click Import Audio to load MP3/WAV files or use Add Song to populate your Doubly Linked List.");
    } else if (ui->playlistTableWidget->rowCount() == 0) {
        ui->playlistEmptyTitleLabel->setText("No matching songs found");
        ui->playlistEmptyDescLabel->setText(
            QString("No tracks matched \"%1\". Clear the search bar to view all %2 tracks.")
                .arg(query)
                .arg(totalSongs));
    }

    updateEmptyStateForTable(ui->playlistTableWidget, ui->playlistEmptyStateFrame);
    updateNowPlayingSection();
}

void MainWindow::updateNowPlayingSection()
{
    Node *displayNode = nullptr;
    if (playingSongId != -1) {
        displayNode = playlist.searchById(playingSongId);
    }
    if (displayNode == nullptr) {
        displayNode = playlist.getCurrent();
    }

    if (displayNode == nullptr) {
        ui->nowPlayingTitleLabel->setText("Nothing Playing");
        ui->nowPlayingArtistLabel->setText("Select a track to begin");
        ui->totalTimeLabel->setText("00:00");
        resetAlbumArtworkPlaceholder();
        return;
    }

    ui->nowPlayingTitleLabel->setText(QString::fromStdString(displayNode->data.title));
    ui->nowPlayingArtistLabel->setText(QString::fromStdString(displayNode->data.artist));

    if (!audioPlayer->isPlaying() && !audioPlayer->isPaused()) {
        ui->totalTimeLabel->setText(formatDurationMs(displayNode->data.durationMs));
    }
}

void MainWindow::updatePlayPauseButtonIcon(bool playing)
{
    if (playing) {
        ui->playPauseButton->setIcon(QIcon(":/icons/pause.svg"));
        ui->playPauseButton->setToolTip("Pause");
    } else {
        ui->playPauseButton->setIcon(QIcon(":/icons/play.svg"));
        ui->playPauseButton->setToolTip("Play");
    }
}

void MainWindow::updateVolumeIcon()
{
    if (audioPlayer->isMuted() || ui->volumeSlider->value() == 0) {
        ui->volumeIconButton->setIcon(QIcon(":/icons/volume-mute.svg"));
        ui->volumeIconButton->setToolTip("Unmute");
    } else {
        ui->volumeIconButton->setIcon(QIcon(":/icons/volume.svg"));
        ui->volumeIconButton->setToolTip("Mute");
    }
}

void MainWindow::resetAlbumArtworkPlaceholder()
{
    ui->albumArtLabel->setPixmap(loadSvgPixmap(":/icons/album-art.svg", 56, 56));
}

bool MainWindow::openSongDialog(const QString &dialogTitle, Song &songOut,
                                bool allowPositionChoice, int &chosenPositionOut)
{
    QDialog dialog(this);
    dialog.setWindowTitle(dialogTitle);
    dialog.setMinimumWidth(460);
    dialog.setStyleSheet(styleSheet());

    QVBoxLayout *mainLayout = new QVBoxLayout(&dialog);
    mainLayout->setSpacing(14);
    mainLayout->setContentsMargins(22, 20, 22, 20);

    QFormLayout *formLayout = new QFormLayout();
    formLayout->setSpacing(10);

    QLineEdit *titleEdit = new QLineEdit(QString::fromStdString(songOut.title), &dialog);
    titleEdit->setPlaceholderText("Enter song title");

    QLineEdit *artistEdit = new QLineEdit(QString::fromStdString(songOut.artist), &dialog);
    artistEdit->setPlaceholderText("Enter artist name");

    QWidget *fileRowWidget = new QWidget(&dialog);
    QHBoxLayout *fileRowLayout = new QHBoxLayout(fileRowWidget);
    fileRowLayout->setContentsMargins(0, 0, 0, 0);
    fileRowLayout->setSpacing(8);

    QLineEdit *filePathEdit = new QLineEdit(QString::fromStdString(songOut.filePath), fileRowWidget);
    filePathEdit->setPlaceholderText("Select a local audio file (MP3, WAV, OGG, FLAC, M4A)...");

    QPushButton *browseButton = new QPushButton("Browse...", fileRowWidget);
    browseButton->setProperty("variant", "toolbar");
    fileRowLayout->addWidget(filePathEdit, 1);
    fileRowLayout->addWidget(browseButton);

    connect(browseButton, &QPushButton::clicked, &dialog, [&dialog, filePathEdit, titleEdit]() {
        QString selectedFile = QFileDialog::getOpenFileName(
            &dialog,
            "Select Local Audio File",
            QString(),
            "Audio Files (*.mp3 *.wav *.ogg *.flac *.m4a *.aac *.wma);;All Files (*.*)");
        if (!selectedFile.isEmpty()) {
            filePathEdit->setText(selectedFile);
            if (titleEdit->text().trimmed().isEmpty()) {
                titleEdit->setText(QFileInfo(selectedFile).completeBaseName());
            }
        }
    });

    QWidget *durationWidget = new QWidget(&dialog);
    QHBoxLayout *durationLayout = new QHBoxLayout(durationWidget);
    durationLayout->setContentsMargins(0, 0, 0, 0);
    durationLayout->setSpacing(8);

    long long totalSeconds = songOut.durationMs / 1000;
    QSpinBox *minutesSpin = new QSpinBox(durationWidget);
    minutesSpin->setRange(0, 59);
    minutesSpin->setSuffix(" min");
    minutesSpin->setValue(static_cast<int>(totalSeconds / 60));

    QSpinBox *secondsSpin = new QSpinBox(durationWidget);
    secondsSpin->setRange(0, 59);
    secondsSpin->setSuffix(" sec");
    secondsSpin->setValue(static_cast<int>(totalSeconds % 60));

    durationLayout->addWidget(minutesSpin);
    durationLayout->addWidget(secondsSpin);
    durationLayout->addStretch();

    formLayout->addRow("Song Title:", titleEdit);
    formLayout->addRow("Artist:", artistEdit);
    formLayout->addRow("Audio File:", fileRowWidget);
    formLayout->addRow("Duration:", durationWidget);

    QSpinBox *positionSpin = nullptr;
    if (allowPositionChoice) {
        int maxPosition = playlist.getSize() + 1;
        positionSpin = new QSpinBox(&dialog);
        positionSpin->setRange(1, maxPosition);
        positionSpin->setValue(maxPosition);
        formLayout->addRow(
            QString("Position (1-%1):").arg(maxPosition),
            positionSpin);
    }

    mainLayout->addLayout(formLayout);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttonBox->button(QDialogButtonBox::Ok)->setText("Save Song");
    buttonBox->button(QDialogButtonBox::Ok)->setProperty("variant", "primary");
    mainLayout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, [&dialog, titleEdit]() {
        if (titleEdit->text().trimmed().isEmpty()) {
            QMessageBox::warning(&dialog, "Missing Title", "Please enter a song title.");
            titleEdit->setFocus();
            return;
        }
        dialog.accept();
    });

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    QString finalArtist = artistEdit->text().trimmed();
    if (finalArtist.isEmpty()) {
        finalArtist = "Unknown Artist";
    }

    songOut.title = titleEdit->text().trimmed().toStdString();
    songOut.artist = finalArtist.toStdString();
    songOut.filePath = filePathEdit->text().trimmed().toStdString();
    songOut.durationMs = (static_cast<long long>(minutesSpin->value()) * 60
                          + static_cast<long long>(secondsSpin->value())) * 1000LL;

    if (allowPositionChoice && positionSpin != nullptr) {
        chosenPositionOut = positionSpin->value();
    }

    return true;
}

// ============================================================================
// Playlist Button Handlers (Synchronized with CircularList, Requests & UndoStack)
// ============================================================================

// Imports local audio files. For beginner-friendly simplicity, each successfully
// imported song is pushed as its own individual UNDO_INSERT action on undoStack.
void MainWindow::handleImportAudio()
{
    QStringList files = QFileDialog::getOpenFileNames(
        this,
        "Import Local Audio Files",
        QString(),
        "Audio Files (*.mp3 *.wav *.ogg *.flac *.m4a *.aac *.wma);;All Files (*.*)");

    if (files.isEmpty()) {
        return;
    }

    int addedCount = 0;
    for (int i = 0; i < files.size(); i++) {
        QFileInfo info(files[i]);
        Song newSong(
            playlist.getNextAvailableId(),
            info.completeBaseName().toStdString(),
            "Unknown Artist",
            files[i].toStdString(),
            0);

        if (playlist.insertAtEnd(newSong)) {
            circularList.insertAtEnd(newSong.id);
            if (!isPerformingUndo) {
                UndoAction action(UNDO_INSERT, newSong.id, playlist.getSize(),
                                  newSong, Song(), "Import Audio");
                undoStack.push(action);
            }
            addedCount++;
        }
    }

    if (addedCount > 0) {
        hasUnsavedPlaylistChanges = true;
    }

    refreshPlaylistTable();
    refreshRepeatAllPage();
    updateUndoButtonsState();
    startNextMetadataProbe();

    ui->statusbar->showMessage(
        QString("Imported %1 audio file(s) into Playlist and Circular Repeat-All list.")
            .arg(addedCount),
        5000);
}

void MainWindow::handleAddSong()
{
    Song newSong;
    newSong.id = playlist.getNextAvailableId();
    int position = playlist.getSize() + 1;

    if (!openSongDialog("Add Song to Playlist", newSong, true, position)) {
        return;
    }

    if (playlist.insertAtPosition(newSong, position)) {
        circularList.insertAtPosition(newSong.id, position);
        if (!isPerformingUndo) {
            UndoAction action(UNDO_INSERT, newSong.id, position,
                              newSong, Song(), "Add Song");
            undoStack.push(action);
        }
        hasUnsavedPlaylistChanges = true;

        refreshPlaylistTable();
        refreshRepeatAllPage();
        updateUndoButtonsState();
        startNextMetadataProbe();
        ui->statusbar->showMessage(
            QString("Added \"%1\" (ID %2) at position %3.")
                .arg(QString::fromStdString(newSong.title))
                .arg(newSong.id)
                .arg(position),
            4000);
    } else {
        QMessageBox::warning(this, "Insert Failed",
                             "Could not insert the song at the specified position.");
    }
}

void MainWindow::handleInsertAtFront()
{
    Song newSong;
    newSong.id = playlist.getNextAvailableId();
    int unusedPos = 1;

    if (!openSongDialog("Insert Song at Front", newSong, false, unusedPos)) {
        return;
    }

    if (playlist.insertAtFront(newSong)) {
        circularList.insertAtFront(newSong.id);
        if (!isPerformingUndo) {
            UndoAction action(UNDO_INSERT, newSong.id, 1,
                              newSong, Song(), "Insert at Front");
            undoStack.push(action);
        }
        hasUnsavedPlaylistChanges = true;

        refreshPlaylistTable();
        refreshRepeatAllPage();
        updateUndoButtonsState();
        startNextMetadataProbe();
        ui->statusbar->showMessage(
            QString("Inserted \"%1\" (ID %2) at the front of the playlist.")
                .arg(QString::fromStdString(newSong.title))
                .arg(newSong.id),
            4000);
    }
}

void MainWindow::handleInsertAtEnd()
{
    Song newSong;
    newSong.id = playlist.getNextAvailableId();
    int unusedPos = 1;

    if (!openSongDialog("Insert Song at End", newSong, false, unusedPos)) {
        return;
    }

    if (playlist.insertAtEnd(newSong)) {
        circularList.insertAtEnd(newSong.id);
        if (!isPerformingUndo) {
            UndoAction action(UNDO_INSERT, newSong.id, playlist.getSize(),
                              newSong, Song(), "Insert at End");
            undoStack.push(action);
        }
        hasUnsavedPlaylistChanges = true;

        refreshPlaylistTable();
        refreshRepeatAllPage();
        updateUndoButtonsState();
        startNextMetadataProbe();
        ui->statusbar->showMessage(
            QString("Inserted \"%1\" (ID %2) at the end of the playlist.")
                .arg(QString::fromStdString(newSong.title))
                .arg(newSong.id),
            4000);
    }
}

void MainWindow::handleInsertAfterSelected()
{
    int targetId = getSelectedPlaylistSongId();
    if (targetId == -1) {
        QMessageBox::information(this, "No Song Selected",
                                 "Please select an existing song in the playlist first.");
        return;
    }

    Song newSong;
    newSong.id = playlist.getNextAvailableId();
    int unusedPos = 1;

    if (!openSongDialog(QString("Insert Song After ID %1").arg(targetId),
                        newSong, false, unusedPos)) {
        return;
    }

    if (playlist.insertAfter(targetId, newSong)) {
        circularList.insertAfter(targetId, newSong.id);
        if (!isPerformingUndo) {
            int insertedPos = playlist.getPositionById(newSong.id);
            UndoAction action(UNDO_INSERT, newSong.id, insertedPos,
                              newSong, Song(), "Insert After Selected Song");
            undoStack.push(action);
        }
        hasUnsavedPlaylistChanges = true;

        refreshPlaylistTable();
        refreshRepeatAllPage();
        updateUndoButtonsState();
        startNextMetadataProbe();
        ui->statusbar->showMessage(
            QString("Inserted \"%1\" (ID %2) after song ID %3.")
                .arg(QString::fromStdString(newSong.title))
                .arg(newSong.id)
                .arg(targetId),
            4000);
    } else {
        QMessageBox::warning(this, "Insert Failed",
                             "Selected song could not be found in the Doubly Linked List.");
    }
}

void MainWindow::handleEditSong()
{
    int selectedId = getSelectedPlaylistSongId();
    if (selectedId == -1) {
        QMessageBox::information(this, "No Song Selected",
                                 "Please select a song to edit.");
        return;
    }

    Node *existing = playlist.searchById(selectedId);
    if (existing == nullptr) {
        return;
    }

    // Save exact previous song state and position before updating (for Undo)
    Song previousCopy = existing->data;
    int originalPos = playlist.getPositionById(selectedId);
    std::string oldFilePath = existing->data.filePath;
    Song editedSong = existing->data;
    int unusedPos = 1;

    if (!openSongDialog(QString("Edit Song (ID %1)").arg(selectedId),
                        editedSong, false, unusedPos)) {
        return;
    }

    if (playlist.updateSong(selectedId, editedSong.title, editedSong.artist,
                            editedSong.filePath, editedSong.durationMs)) {
        if (!isPerformingUndo) {
            UndoAction action(UNDO_EDIT, selectedId, originalPos,
                              editedSong, previousCopy, "Edit Song");
            undoStack.push(action);
        }
        hasUnsavedPlaylistChanges = true;

        requestQueue.syncSongTitleBySongId(selectedId, editedSong.title);
        circularList.updateSong(selectedId, selectedId);

        if (selectedId == playingSongId && oldFilePath != editedSong.filePath) {
            bool wasPlaying = audioPlayer->isPlaying();
            stopAndResetPlaybackUi();
            if (wasPlaying && !editedSong.filePath.empty()) {
                Node *updatedNode = playlist.searchById(selectedId);
                playSongNode(updatedNode);
            }
        }

        refreshPlaylistTable();
        refreshRequestsTable();
        refreshRepeatAllPage();
        updateUndoButtonsState();
        ui->statusbar->showMessage(
            QString("Updated song ID %1 (\"%2\").")
                .arg(selectedId)
                .arg(QString::fromStdString(editedSong.title)),
            4000);
    }
}

// Deletes a song from Playlist and CircularLinkedList, pushes UNDO_DELETE onto undoStack,
// and removes orphaned pending requests. (Note: History records are stored by value and
// remain preserved; removed song requests are outside the scope of playlist undo.)
void MainWindow::handleDeleteSong()
{
    int selectedId = getSelectedPlaylistSongId();
    if (selectedId == -1) {
        QMessageBox::information(this, "No Song Selected",
                                 "Please select a song to delete.");
        return;
    }

    Node *existing = playlist.searchById(selectedId);
    if (existing == nullptr) {
        return;
    }

    // Capture full Song copy and original 1-based position BEFORE deleting
    Song deletedCopy = existing->data;
    int originalPos = playlist.getPositionById(selectedId);

    QString songTitle = QString::fromStdString(deletedCopy.title);
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "Confirm Delete",
        QString("Remove \"%1\" (ID %2) from the playlist?").arg(songTitle).arg(selectedId),
        QMessageBox::Yes | QMessageBox::No);

    if (reply != QMessageBox::Yes) {
        return;
    }

    bool deletingPlayingSong = (selectedId == playingSongId);
    if (playlist.deleteById(selectedId)) {
        if (!isPerformingUndo) {
            UndoAction action(UNDO_DELETE, deletedCopy.id, originalPos,
                              deletedCopy, Song(), "Delete Song");
            undoStack.push(action);
        }
        hasUnsavedPlaylistChanges = true;

        circularList.deleteById(selectedId);
        int removedRequests = requestQueue.deleteRequestsBySongId(selectedId);

        if (deletingPlayingSong) {
            stopAndResetPlaybackUi();
        }

        Node *newCurrent = playlist.getCurrent();
        if (newCurrent != nullptr) {
            circularList.setCurrentById(newCurrent->data.id);
        }

        refreshPlaylistTable();
        refreshRequestsTable();
        refreshRepeatAllPage();
        updateUndoButtonsState();

        if (removedRequests > 0) {
            QString notice = QString("Deleted \"%1\" (ID %2) and removed %3 pending song request(s) referencing it.")
                                 .arg(songTitle)
                                 .arg(selectedId)
                                 .arg(removedRequests);
            ui->statusbar->showMessage(notice, 6000);
            QMessageBox::information(this, "Requests Updated", notice);
        } else {
            ui->statusbar->showMessage(
                QString("Deleted \"%1\" (ID %2) from Playlist and Repeat-All loop.")
                    .arg(songTitle)
                    .arg(selectedId),
                4000);
        }
    }
}

void MainWindow::handlePlaylistSearchChanged(const QString &/*text*/)
{
    refreshPlaylistTable();
}

void MainWindow::handlePlaylistRowClicked(int row, int /*column*/)
{
    if (row < 0) {
        return;
    }

    QTableWidgetItem *idItem = ui->playlistTableWidget->item(row, 0);
    if (idItem == nullptr) {
        return;
    }

    int songId = idItem->text().toInt();
    if (playlist.setCurrentById(songId)) {
        circularList.setCurrentById(songId);
        updateNowPlayingSection();
        refreshRepeatAllPage();
    }
}

void MainWindow::handlePlaylistRowDoubleClicked(int row, int /*column*/)
{
    if (row < 0) {
        return;
    }

    QTableWidgetItem *idItem = ui->playlistTableWidget->item(row, 0);
    if (idItem == nullptr) {
        return;
    }

    int songId = idItem->text().toInt();
    Node *targetNode = playlist.searchById(songId);
    playSongNode(targetNode);
}

// ============================================================================
// Phase 4 & Phase 6: Audio Playback + Repeat-All + History Recording
// ============================================================================

bool MainWindow::playSongNode(Node *songNode)
{
    if (songNode == nullptr) {
        ui->statusbar->showMessage("No song selected to play.", 3500);
        return false;
    }

    playlist.setCurrentById(songNode->data.id);
    circularList.setCurrentById(songNode->data.id);
    resetAlbumArtworkPlaceholder();

    QString filePath = QString::fromStdString(songNode->data.filePath);
    bool started = audioPlayer->loadAndPlay(filePath);

    if (started) {
        playingSongId = songNode->data.id;
        ui->progressSlider->blockSignals(true);
        ui->progressSlider->setValue(0);
        ui->progressSlider->blockSignals(false);
        ui->elapsedTimeLabel->setText("00:00");
        ui->totalTimeLabel->setText(formatDurationMs(songNode->data.durationMs));

        // Phase 7: Push a snapshot of this song onto the Playback History Stack
        recordPlaybackHistory(songNode->data);

        refreshPlaylistTable();
        refreshRepeatAllPage();
        ui->statusbar->showMessage(
            QString("Playing: %1 — %2")
                .arg(QString::fromStdString(songNode->data.title))
                .arg(QString::fromStdString(songNode->data.artist)),
            4000);
        return true;
    } else {
        stopAndResetPlaybackUi();
        refreshPlaylistTable();
        refreshRepeatAllPage();
        return false;
    }
}

void MainWindow::stopAndResetPlaybackUi()
{
    audioPlayer->stop();
    playingSongId = -1;
    isUserSeeking = false;

    ui->progressSlider->blockSignals(true);
    ui->progressSlider->setRange(0, 0);
    ui->progressSlider->setValue(0);
    ui->progressSlider->blockSignals(false);

    ui->elapsedTimeLabel->setText("00:00");
    updatePlayPauseButtonIcon(false);
    resetAlbumArtworkPlaceholder();
    updateNowPlayingSection();
    refreshRepeatAllPage();
}

void MainWindow::handlePlayPause()
{
    if (playlist.isEmpty()) {
        QMessageBox::information(this, "Empty Playlist",
                                 "Your playlist is empty. Import or add a song first.");
        return;
    }

    int selectedId = getSelectedPlaylistSongId();

    // Pause / switch track (pausing does NOT push duplicate history)
    if (audioPlayer->isPlaying()) {
        if (selectedId != -1 && selectedId != playingSongId) {
            Node *selectedNode = playlist.searchById(selectedId);
            playSongNode(selectedNode);
            return;
        }

        audioPlayer->pause();
        ui->statusbar->showMessage("Playback paused.", 3000);
        return;
    }

    // Resume from paused position (resuming does NOT push duplicate history)
    if (audioPlayer->isPaused()) {
        if (selectedId != -1 && selectedId != playingSongId) {
            Node *selectedNode = playlist.searchById(selectedId);
            playSongNode(selectedNode);
            return;
        }

        if (playingSongId != -1 && playlist.searchById(playingSongId) != nullptr) {
            audioPlayer->play();
            ui->statusbar->showMessage("Playback resumed.", 3000);
            return;
        }
    }

    // New playback session -> playSongNode pushes a fresh HistoryRecord
    Node *targetNode = nullptr;
    if (selectedId != -1) {
        targetNode = playlist.searchById(selectedId);
    }
    if (targetNode == nullptr) {
        targetNode = playlist.getCurrent();
    }
    if (targetNode == nullptr) {
        targetNode = playlist.getHead();
    }

    playSongNode(targetNode);
}

void MainWindow::handleStop()
{
    if (playlist.isEmpty() && !audioPlayer->isPlaying() && !audioPlayer->isPaused()) {
        ui->statusbar->showMessage("Nothing is currently playing.", 3000);
        return;
    }

    stopAndResetPlaybackUi();
    ui->statusbar->showMessage("Playback stopped.", 3000);
}

void MainWindow::handleNextSong()
{
    if (playlist.isEmpty()) {
        ui->statusbar->showMessage("Playlist is empty — add or import songs first.", 3000);
        return;
    }

    if (repeatAllEnabled) {
        if (circularList.isEmpty()) {
            ui->statusbar->showMessage("Circular playback list is empty.", 3000);
            return;
        }

        if (playingSongId != -1) {
            circularList.setCurrentById(playingSongId);
        } else if (playlist.getCurrent() != nullptr) {
            circularList.setCurrentById(playlist.getCurrent()->data.id);
        }

        bool wasAtTail = (circularList.getCurrent() == circularList.getTail());
        CircularNode *nextCircular = circularList.advanceToNext();
        if (nextCircular == nullptr) {
            return;
        }

        Node *nextSong = playlist.searchById(nextCircular->songId);
        if (nextSong == nullptr) {
            return;
        }

        playlist.setCurrentById(nextSong->data.id);

        if (!nextSong->data.filePath.empty()) {
            if (playSongNode(nextSong) && wasAtTail) {
                ui->statusbar->showMessage(
                    QString("Repeat-All wrapped back to first song: \"%1\" — %2")
                        .arg(QString::fromStdString(nextSong->data.title))
                        .arg(QString::fromStdString(nextSong->data.artist)),
                    4500);
            }
        } else {
            stopAndResetPlaybackUi();
            refreshPlaylistTable();
            refreshRepeatAllPage();
            ui->statusbar->showMessage(
                QString("Circular next song selected: \"%1\" (no audio file attached).")
                    .arg(QString::fromStdString(nextSong->data.title)),
                4000);
        }
        return;
    }

    if (playingSongId != -1) {
        playlist.setCurrentById(playingSongId);
    }

    Node *nextNode = playlist.getNextSong();
    if (nextNode == nullptr) {
        ui->statusbar->showMessage("Already at the last song in the playlist.", 3000);
        return;
    }

    circularList.setCurrentById(nextNode->data.id);

    if (!nextNode->data.filePath.empty()) {
        playSongNode(nextNode);
    } else {
        stopAndResetPlaybackUi();
        refreshPlaylistTable();
        refreshRepeatAllPage();
        ui->statusbar->showMessage(
            QString("Moved to next song \"%1\" (no audio file attached).")
                .arg(QString::fromStdString(nextNode->data.title)),
            4000);
    }
}

void MainWindow::handlePreviousSong()
{
    if (playlist.isEmpty()) {
        ui->statusbar->showMessage("Playlist is empty — add or import songs first.", 3000);
        return;
    }

    if (playingSongId != -1) {
        playlist.setCurrentById(playingSongId);
    }

    Node *prevNode = playlist.getPreviousSong();
    if (prevNode == nullptr) {
        ui->statusbar->showMessage("Already at the first song in the playlist.", 3000);
        return;
    }

    circularList.setCurrentById(prevNode->data.id);

    if (!prevNode->data.filePath.empty()) {
        playSongNode(prevNode);
    } else {
        stopAndResetPlaybackUi();
        refreshPlaylistTable();
        refreshRepeatAllPage();
        ui->statusbar->showMessage(
            QString("Moved to previous song \"%1\" (no audio file attached).")
                .arg(QString::fromStdString(prevNode->data.title)),
            4000);
    }
}

void MainWindow::handleProgressSliderPressed()
{
    isUserSeeking = true;
}

void MainWindow::handleProgressSliderMoved(int value)
{
    ui->elapsedTimeLabel->setText(formatDurationMs(value));
}

void MainWindow::handleProgressSliderReleased()
{
    if (audioPlayer->hasLoadedSource()) {
        audioPlayer->seek(ui->progressSlider->value());
    }
    isUserSeeking = false;
}

void MainWindow::handleVolumeSliderChanged(int value)
{
    audioPlayer->setVolumePercent(value);
    if (value > 0 && audioPlayer->isMuted()) {
        audioPlayer->setMuted(false);
    }
    ui->volumeValueLabel->setText(QString::number(value) + "%");
    updateVolumeIcon();
}

void MainWindow::handleToggleMute()
{
    bool nextMuted = !audioPlayer->isMuted();
    audioPlayer->setMuted(nextMuted);
    updateVolumeIcon();

    if (nextMuted) {
        ui->statusbar->showMessage("Audio muted.", 2500);
    } else {
        ui->statusbar->showMessage(
            QString("Audio unmuted (%1%).").arg(audioPlayer->getVolumePercent()),
            2500);
    }
}

void MainWindow::handleAudioPositionUpdated(qint64 positionMs)
{
    if (isUserSeeking) {
        return;
    }

    ui->progressSlider->blockSignals(true);
    ui->progressSlider->setValue(static_cast<int>(positionMs));
    ui->progressSlider->blockSignals(false);
    ui->elapsedTimeLabel->setText(formatDurationMs(positionMs));
}

void MainWindow::handleAudioDurationUpdated(qint64 durationMs)
{
    if (durationMs < 0) {
        durationMs = 0;
    }

    ui->progressSlider->blockSignals(true);
    ui->progressSlider->setRange(0, static_cast<int>(durationMs));
    ui->progressSlider->blockSignals(false);
    ui->totalTimeLabel->setText(formatDurationMs(durationMs));

    if (playingSongId != -1 && durationMs > 0) {
        Node *node = playlist.searchById(playingSongId);
        if (node != nullptr && node->data.durationMs != durationMs) {
            playlist.updateSong(node->data.id, node->data.title, node->data.artist,
                                node->data.filePath, durationMs);
            refreshPlaylistTable();
        }

        // If the most recent history entry was recorded before duration loaded, fill it in
        HistoryNode *topHistory = historyStack.getTop();
        if (topHistory != nullptr
            && topHistory->data.songId == playingSongId
            && topHistory->data.durationMs == 0) {
            topHistory->data.durationMs = durationMs;
            refreshHistoryTable();
        }
    }
}

void MainWindow::handlePlaybackStateUpdated(bool playing, bool /*paused*/)
{
    updatePlayPauseButtonIcon(playing);
}

void MainWindow::handleTrackFinished()
{
    if (repeatAllEnabled) {
        if (circularList.isEmpty()) {
            stopAndResetPlaybackUi();
            return;
        }

        if (playingSongId != -1) {
            circularList.setCurrentById(playingSongId);
        }

        bool wasAtTail = (circularList.getCurrent() == circularList.getTail());
        CircularNode *nextCircular = circularList.advanceToNext();
        if (nextCircular == nullptr) {
            stopAndResetPlaybackUi();
            return;
        }

        Node *nextSong = playlist.searchById(nextCircular->songId);
        if (nextSong != nullptr) {
            bool started = playSongNode(nextSong);
            if (started && wasAtTail) {
                ui->statusbar->showMessage(
                    QString("Repeat-All looped back to first song: \"%1\" — %2")
                        .arg(QString::fromStdString(nextSong->data.title))
                        .arg(QString::fromStdString(nextSong->data.artist)),
                    4500);
            }
        } else {
            stopAndResetPlaybackUi();
        }
        return;
    }

    if (playingSongId != -1) {
        playlist.setCurrentById(playingSongId);
    }

    Node *nextNode = playlist.getNextSong();
    if (nextNode != nullptr) {
        circularList.setCurrentById(nextNode->data.id);
        playSongNode(nextNode);
    } else {
        stopAndResetPlaybackUi();
        ui->statusbar->showMessage(
            "Reached the end of the playlist. Playback stopped (Repeat-All is OFF).",
            5000);
    }
}

void MainWindow::handleAudioMetadataUpdated(const QString &title, const QString &artist,
                                            const QImage &artwork)
{
    if (!artwork.isNull()) {
        QPixmap artPixmap = QPixmap::fromImage(artwork).scaled(
            56, 56, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        ui->albumArtLabel->setPixmap(artPixmap);
    } else {
        resetAlbumArtworkPlaceholder();
    }

    if (playingSongId != -1) {
        Node *node = playlist.searchById(playingSongId);
        if (node != nullptr) {
            bool changed = false;
            std::string updatedTitle = node->data.title;
            std::string updatedArtist = node->data.artist;

            QString fileBaseName = QFileInfo(QString::fromStdString(node->data.filePath)).completeBaseName();
            if (!title.isEmpty() && QString::fromStdString(node->data.title) == fileBaseName) {
                updatedTitle = title.toStdString();
                changed = true;
            }
            if (!artist.isEmpty() && node->data.artist == "Unknown Artist") {
                updatedArtist = artist.toStdString();
                changed = true;
            }

            if (changed) {
                playlist.updateSong(node->data.id, updatedTitle, updatedArtist,
                                    node->data.filePath, node->data.durationMs);
                requestQueue.syncSongTitleBySongId(node->data.id, updatedTitle);
                refreshPlaylistTable();
                refreshRequestsTable();
                refreshRepeatAllPage();
            }
        }
    }
}

void MainWindow::handleAudioError(const QString &message)
{
    stopAndResetPlaybackUi();
    ui->statusbar->showMessage(message, 6000);
    QMessageBox::warning(this, "Playback Error", message);
}

// ============================================================================
// Silent Background Metadata Probing for Imported Audio Files
// ============================================================================

void MainWindow::startNextMetadataProbe()
{
    if (activeProbeSongId != -1) {
        return;
    }

    Node *temp = playlist.getHead();
    while (temp != nullptr) {
        if (temp->data.id > lastProbedSongId
            && !temp->data.filePath.empty()
            && temp->data.durationMs == 0) {
            QString path = QString::fromStdString(temp->data.filePath);
            if (QFileInfo::exists(path)) {
                activeProbeSongId = temp->data.id;
                metadataProbePlayer->setSource(QUrl::fromLocalFile(path));
                return;
            } else {
                lastProbedSongId = temp->data.id;
            }
        }
        temp = temp->next;
    }
}

void MainWindow::handleMetadataProbeStatusChanged(QMediaPlayer::MediaStatus status)
{
    if (activeProbeSongId == -1) {
        return;
    }

    if (status == QMediaPlayer::LoadedMedia) {
        Node *node = playlist.searchById(activeProbeSongId);
        if (node != nullptr) {
            QMediaMetaData meta = metadataProbePlayer->metaData();
            QString metaTitle = meta.stringValue(QMediaMetaData::Title).trimmed();
            QString metaArtist = meta.stringValue(QMediaMetaData::ContributingArtist).trimmed();
            if (metaArtist.isEmpty()) {
                metaArtist = meta.stringValue(QMediaMetaData::AlbumArtist).trimmed();
            }
            if (metaArtist.isEmpty()) {
                metaArtist = meta.stringValue(QMediaMetaData::Author).trimmed();
            }

            qint64 durationMs = metadataProbePlayer->duration();

            std::string finalTitle = node->data.title;
            std::string finalArtist = node->data.artist;
            long long finalDuration = node->data.durationMs;

            if (!metaTitle.isEmpty()) {
                finalTitle = metaTitle.toStdString();
            }
            if (!metaArtist.isEmpty() && node->data.artist == "Unknown Artist") {
                finalArtist = metaArtist.toStdString();
            }
            if (durationMs > 0) {
                finalDuration = durationMs;
            }

            playlist.updateSong(node->data.id, finalTitle, finalArtist,
                                node->data.filePath, finalDuration);
            requestQueue.syncSongTitleBySongId(node->data.id, finalTitle);
            refreshPlaylistTable();
            refreshRequestsTable();
            refreshRepeatAllPage();
        }

        lastProbedSongId = activeProbeSongId;
        activeProbeSongId = -1;
        metadataProbePlayer->setSource(QUrl());
        startNextMetadataProbe();
    } else if (status == QMediaPlayer::InvalidMedia) {
        lastProbedSongId = activeProbeSongId;
        activeProbeSongId = -1;
        metadataProbePlayer->setSource(QUrl());
        startNextMetadataProbe();
    }
}

void MainWindow::handleMetadataProbeError(QMediaPlayer::Error error, const QString &/*errorString*/)
{
    if (error == QMediaPlayer::NoError || activeProbeSongId == -1) {
        return;
    }

    lastProbedSongId = activeProbeSongId;
    activeProbeSongId = -1;
    metadataProbePlayer->setSource(QUrl());
    startNextMetadataProbe();
}

// ============================================================================
// Phase 5: Song Requests Management (Singly Linked List FIFO <-> GUI)
// ============================================================================

int MainWindow::getSelectedRequestId() const
{
    int selectedRow = ui->requestsTableWidget->currentRow();
    if (selectedRow < 0) {
        return -1;
    }

    QTableWidgetItem *idItem = ui->requestsTableWidget->item(selectedRow, 0);
    if (idItem == nullptr) {
        return -1;
    }

    return idItem->text().toInt();
}

void MainWindow::refreshRequestsTable()
{
    ui->requestsTableWidget->setRowCount(0);

    QString query = ui->requestSearchEdit->text().trimmed();
    RequestNode *temp = requestQueue.getHead();
    int queuePosition = 1;

    while (temp != nullptr) {
        Node *playlistSong = playlist.searchById(temp->data.songId);
        QString artistText = "Unknown Artist";
        QString titleText = QString::fromStdString(temp->data.songTitle);

        if (playlistSong != nullptr) {
            artistText = QString::fromStdString(playlistSong->data.artist);
            titleText = QString::fromStdString(playlistSong->data.title);
        }

        QString reqIdText = QString::number(temp->data.requestId);
        QString requesterText = QString::fromStdString(temp->data.requesterName);
        QString positionText = "#" + QString::number(queuePosition);

        bool matchesSearch = false;
        if (query.isEmpty()) {
            matchesSearch = true;
        } else if (reqIdText.contains(query, Qt::CaseInsensitive)
                   || titleText.contains(query, Qt::CaseInsensitive)
                   || artistText.contains(query, Qt::CaseInsensitive)
                   || requesterText.contains(query, Qt::CaseInsensitive)) {
            matchesSearch = true;
        }

        if (matchesSearch) {
            int row = ui->requestsTableWidget->rowCount();
            ui->requestsTableWidget->insertRow(row);

            ui->requestsTableWidget->setItem(row, 0, new QTableWidgetItem(reqIdText));
            ui->requestsTableWidget->setItem(row, 1, new QTableWidgetItem(titleText));
            ui->requestsTableWidget->setItem(row, 2, new QTableWidgetItem(artistText));
            ui->requestsTableWidget->setItem(row, 3, new QTableWidgetItem(requesterText));
            ui->requestsTableWidget->setItem(row, 4, new QTableWidgetItem(positionText));
        }

        temp = temp->next;
        queuePosition++;
    }

    int totalPending = requestQueue.getSize();
    if (totalPending == 1) {
        ui->requestsCountBadge->setText("1 Pending Request");
    } else {
        ui->requestsCountBadge->setText(QString("%1 Pending Requests").arg(totalPending));
    }

    if (requestQueue.isEmpty()) {
        ui->requestsEmptyTitleLabel->setText("No song requests in queue");
        ui->requestsEmptyDescLabel->setText(
            "Click Add Request to select a song from My Playlist and queue it in arrival (FIFO) order.");
    } else if (ui->requestsTableWidget->rowCount() == 0) {
        ui->requestsEmptyTitleLabel->setText("No matching song requests found");
        ui->requestsEmptyDescLabel->setText(
            QString("No pending requests matched \"%1\". Clear the search bar to see all %2 request(s).")
                .arg(query)
                .arg(totalPending));
    }

    updateEmptyStateForTable(ui->requestsTableWidget, ui->requestsEmptyStateFrame);
}

bool MainWindow::openRequestDialog(const QString &dialogTitle, int displayRequestId,
                                   int &songIdOut, std::string &songTitleOut,
                                   std::string &requesterNameOut)
{
    if (playlist.isEmpty()) {
        QMessageBox::information(
            this,
            "Playlist is Empty",
            "Please add or import at least one song in My Playlist before submitting a song request.");
        return false;
    }

    QDialog dialog(this);
    dialog.setWindowTitle(dialogTitle);
    dialog.setMinimumWidth(480);
    dialog.setStyleSheet(styleSheet());

    QVBoxLayout *mainLayout = new QVBoxLayout(&dialog);
    mainLayout->setSpacing(14);
    mainLayout->setContentsMargins(22, 20, 22, 20);

    QLabel *reqIdInfoLabel = new QLabel(
        QString("Request ID: #%1 (Unique ID assigned automatically)").arg(displayRequestId),
        &dialog);
    reqIdInfoLabel->setProperty("badge", "lavender");
    mainLayout->addWidget(reqIdInfoLabel);

    QFormLayout *formLayout = new QFormLayout();
    formLayout->setSpacing(10);

    QComboBox *songComboBox = new QComboBox(&dialog);
    songComboBox->setEditable(true);
    songComboBox->setInsertPolicy(QComboBox::NoInsert);
    songComboBox->lineEdit()->setPlaceholderText("Type to search or pick a song from My Playlist...");

    int preselectedIndex = 0;
    int currentIndex = 0;
    Node *temp = playlist.getHead();
    while (temp != nullptr) {
        QString label = QString("[ID %1] %2 — %3")
                            .arg(temp->data.id)
                            .arg(QString::fromStdString(temp->data.title))
                            .arg(QString::fromStdString(temp->data.artist));
        songComboBox->addItem(label, temp->data.id);

        if (songIdOut > 0 && temp->data.id == songIdOut) {
            preselectedIndex = currentIndex;
        }

        temp = temp->next;
        currentIndex++;
    }

    if (songComboBox->completer() != nullptr) {
        songComboBox->completer()->setFilterMode(Qt::MatchContains);
        songComboBox->completer()->setCaseSensitivity(Qt::CaseInsensitive);
        songComboBox->completer()->setCompletionMode(QCompleter::PopupCompletion);
    }
    songComboBox->setCurrentIndex(preselectedIndex);

    QFrame *songPreviewCard = new QFrame(&dialog);
    songPreviewCard->setProperty("card", "toolbar");
    QVBoxLayout *previewLayout = new QVBoxLayout(songPreviewCard);
    previewLayout->setSpacing(4);
    previewLayout->setContentsMargins(12, 10, 12, 10);

    QLabel *previewTitleLabel = new QLabel(&dialog);
    previewTitleLabel->setProperty("role", "sectionHeading");
    QLabel *previewMetaLabel = new QLabel(&dialog);
    previewMetaLabel->setProperty("role", "pageSubtitle");
    previewLayout->addWidget(previewTitleLabel);
    previewLayout->addWidget(previewMetaLabel);

    auto updateSongPreview = [this, songComboBox, previewTitleLabel, previewMetaLabel]() {
        int idx = songComboBox->currentIndex();
        if (idx < 0) {
            previewTitleLabel->setText("No playlist song selected");
            previewMetaLabel->setText("Choose a song from the dropdown above.");
            return;
        }
        int chosenId = songComboBox->itemData(idx).toInt();
        Node *foundSong = playlist.searchById(chosenId);
        if (foundSong != nullptr) {
            previewTitleLabel->setText(QString::fromStdString(foundSong->data.title));
            previewMetaLabel->setText(
                QString("Song ID: %1  •  Artist: %2  •  Duration: %3")
                    .arg(foundSong->data.id)
                    .arg(QString::fromStdString(foundSong->data.artist))
                    .arg(formatDurationMs(foundSong->data.durationMs)));
        }
    };
    updateSongPreview();

    connect(songComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            &dialog, [updateSongPreview](int) { updateSongPreview(); });

    QLineEdit *requesterEdit = new QLineEdit(QString::fromStdString(requesterNameOut), &dialog);
    requesterEdit->setPlaceholderText("Enter requester's name (e.g., Ayesha, Ali)");

    formLayout->addRow("Select Song:", songComboBox);
    formLayout->addRow("Selected Info:", songPreviewCard);
    formLayout->addRow("Requester Name:", requesterEdit);
    mainLayout->addLayout(formLayout);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttonBox->button(QDialogButtonBox::Ok)->setText("Save Request");
    buttonBox->button(QDialogButtonBox::Ok)->setProperty("variant", "primary");
    mainLayout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, [&dialog, songComboBox, requesterEdit]() {
        int idx = songComboBox->currentIndex();
        if (idx < 0 || songComboBox->itemText(idx) != songComboBox->currentText()) {
            int exactIdx = songComboBox->findText(songComboBox->currentText(), Qt::MatchFixedString);
            if (exactIdx >= 0) {
                songComboBox->setCurrentIndex(exactIdx);
            } else {
                QMessageBox::warning(&dialog, "Invalid Song",
                                     "Please select a valid song from the playlist dropdown.");
                songComboBox->setFocus();
                return;
            }
        }

        if (requesterEdit->text().trimmed().isEmpty()) {
            QMessageBox::warning(&dialog, "Missing Requester Name",
                                 "Please enter the requester's name.");
            requesterEdit->setFocus();
            return;
        }
        dialog.accept();
    });

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    int finalIdx = songComboBox->currentIndex();
    int selectedSongId = songComboBox->itemData(finalIdx).toInt();
    Node *selectedSong = playlist.searchById(selectedSongId);
    if (selectedSong == nullptr) {
        return false;
    }

    songIdOut = selectedSong->data.id;
    songTitleOut = selectedSong->data.title;
    requesterNameOut = requesterEdit->text().trimmed().toStdString();
    return true;
}

void MainWindow::handleAddRequest()
{
    int newReqId = requestQueue.getNextAvailableRequestId();
    int chosenSongId = 0;
    std::string chosenSongTitle = "";
    std::string requesterName = "";

    if (!openRequestDialog("Add Song Request", newReqId, chosenSongId, chosenSongTitle, requesterName)) {
        return;
    }

    Request newReq(newReqId, chosenSongId, chosenSongTitle, requesterName);
    if (requestQueue.addRequest(newReq)) {
        refreshRequestsTable();
        ui->statusbar->showMessage(
            QString("Added Request #%1 for \"%2\" (by %3) at queue position #%4.")
                .arg(newReq.requestId)
                .arg(QString::fromStdString(newReq.songTitle))
                .arg(QString::fromStdString(newReq.requesterName))
                .arg(requestQueue.getSize()),
            4500);
    } else {
        QMessageBox::warning(this, "Request Failed",
                             "Could not add the song request to the queue.");
    }
}

void MainWindow::handleEditRequest()
{
    int selectedReqId = getSelectedRequestId();
    if (selectedReqId == -1) {
        QMessageBox::information(this, "No Request Selected",
                                 "Please select a song request from the table to edit.");
        return;
    }

    RequestNode *existing = requestQueue.searchRequestById(selectedReqId);
    if (existing == nullptr) {
        return;
    }

    int songId = existing->data.songId;
    std::string songTitle = existing->data.songTitle;
    std::string requesterName = existing->data.requesterName;

    if (!openRequestDialog(QString("Edit Request #%1").arg(selectedReqId),
                           selectedReqId, songId, songTitle, requesterName)) {
        return;
    }

    if (requestQueue.updateRequest(selectedReqId, songId, songTitle, requesterName)) {
        refreshRequestsTable();
        ui->statusbar->showMessage(
            QString("Updated Request #%1 (\"%2\" — %3).")
                .arg(selectedReqId)
                .arg(QString::fromStdString(songTitle))
                .arg(QString::fromStdString(requesterName)),
            4000);
    }
}

void MainWindow::handleDeleteRequest()
{
    int selectedReqId = getSelectedRequestId();
    if (selectedReqId == -1) {
        QMessageBox::information(this, "No Request Selected",
                                 "Please select a song request to delete.");
        return;
    }

    RequestNode *existing = requestQueue.searchRequestById(selectedReqId);
    if (existing == nullptr) {
        return;
    }

    QString songTitle = QString::fromStdString(existing->data.songTitle);
    QString requester = QString::fromStdString(existing->data.requesterName);

    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "Confirm Delete Request",
        QString("Remove Request #%1 (\"%2\" requested by %3)?")
            .arg(selectedReqId)
            .arg(songTitle)
            .arg(requester),
        QMessageBox::Yes | QMessageBox::No);

    if (reply != QMessageBox::Yes) {
        return;
    }

    if (requestQueue.deleteRequestById(selectedReqId)) {
        refreshRequestsTable();
        ui->statusbar->showMessage(
            QString("Deleted Request #%1 from the Singly Linked List.").arg(selectedReqId),
            4000);
    }
}

void MainWindow::handleSearchRequest()
{
    refreshRequestsTable();
    QString query = ui->requestSearchEdit->text().trimmed();

    if (query.isEmpty()) {
        ui->statusbar->showMessage(
            QString("Showing all %1 pending request(s).").arg(requestQueue.getSize()),
            3500);
        return;
    }

    int matchCount = ui->requestsTableWidget->rowCount();
    ui->statusbar->showMessage(
        QString("Found %1 request(s) matching \"%2\".").arg(matchCount).arg(query),
        4000);
}

void MainWindow::handleRequestSearchChanged(const QString &/*text*/)
{
    refreshRequestsTable();
}

void MainWindow::handleProcessFirstRequest()
{
    if (requestQueue.isEmpty()) {
        QMessageBox::information(this, "No Pending Requests",
                                 "There are no song requests in the queue to process.");
        return;
    }

    RequestNode *firstNode = requestQueue.getHead();
    if (firstNode == nullptr) {
        return;
    }

    int targetSongId = firstNode->data.songId;
    int reqId = firstNode->data.requestId;
    QString requesterName = QString::fromStdString(firstNode->data.requesterName);
    QString reqTitle = QString::fromStdString(firstNode->data.songTitle);

    Node *songNode = playlist.searchById(targetSongId);
    if (songNode == nullptr) {
        Request orphaned;
        requestQueue.processFirstRequest(orphaned);
        refreshRequestsTable();
        QMessageBox::warning(
            this,
            "Song Not Found",
            QString("Request #%1 referred to \"%2\" (Song ID %3), which is no longer in My Playlist. "
                    "The orphaned request has been removed.")
                .arg(reqId)
                .arg(reqTitle)
                .arg(targetSongId));
        return;
    }

    bool playbackStarted = playSongNode(songNode);
    if (playbackStarted) {
        Request processed;
        requestQueue.processFirstRequest(processed);
        refreshRequestsTable();

        ui->statusbar->showMessage(
            QString("Processed Request #%1 (by %2): Now playing \"%3\" — %4")
                .arg(processed.requestId)
                .arg(requesterName)
                .arg(QString::fromStdString(songNode->data.title))
                .arg(QString::fromStdString(songNode->data.artist)),
            5500);
    } else {
        ui->statusbar->showMessage(
            QString("Request #%1 was kept in the queue because audio playback could not start.")
                .arg(reqId),
            5500);
    }
}

// ============================================================================
// Phase 6: Repeat-All Management (Circular Singly Linked List <-> GUI)
// ============================================================================

QString MainWindow::truncatePillText(const QString &text, int maxLen) const
{
    if (text.length() <= maxLen) {
        return text;
    }
    return text.left(maxLen - 1) + "…";
}

void MainWindow::handleRepeatAllToggled(bool enabled)
{
    repeatAllEnabled = enabled;

    if (enabled) {
        ui->repeatAllToggleButton->setText(" Disable Repeat-All");
        ui->repeatStatusBadge->setText("Mode: Repeat-All (ON)");
        ui->repeatStatusBadge->setProperty("badge", "lavender");
    } else {
        ui->repeatAllToggleButton->setText(" Enable Repeat-All");
        ui->repeatStatusBadge->setText("Mode: Normal (OFF)");
        ui->repeatStatusBadge->setProperty("badge", "muted");
    }

    ui->repeatStatusBadge->style()->unpolish(ui->repeatStatusBadge);
    ui->repeatStatusBadge->style()->polish(ui->repeatStatusBadge);

    ui->repeatButton->blockSignals(true);
    ui->repeatButton->setChecked(enabled);
    ui->repeatButton->blockSignals(false);

    if (playingSongId != -1) {
        circularList.setCurrentById(playingSongId);
    } else if (playlist.getCurrent() != nullptr) {
        circularList.setCurrentById(playlist.getCurrent()->data.id);
    }

    refreshRepeatAllPage();

    if (enabled) {
        ui->statusbar->showMessage(
            "Repeat-All ENABLED: Circular Singly Linked List will loop last song back to first.",
            4500);
    } else {
        ui->statusbar->showMessage(
            "Repeat-All DISABLED: Normal Doubly Linked List playback restored.",
            4500);
    }
}

void MainWindow::handleBottomRepeatToggled(bool enabled)
{
    ui->repeatAllToggleButton->setChecked(enabled);
}

void MainWindow::handleRepeatOrderRowDoubleClicked(int row, int /*column*/)
{
    if (row < 0) {
        return;
    }

    QTableWidgetItem *loopItem = ui->repeatOrderTableWidget->item(row, 0);
    if (loopItem == nullptr) {
        return;
    }

    int songId = loopItem->data(Qt::UserRole).toInt();
    Node *songNode = playlist.searchById(songId);
    if (songNode != nullptr) {
        playSongNode(songNode);
    }
}

void MainWindow::refreshRepeatAllPage()
{
    int count = circularList.getSize();
    if (count == 1) {
        ui->repeatTotalSongsBadge->setText("1 Song in Loop");
    } else {
        ui->repeatTotalSongsBadge->setText(QString("%1 Songs in Loop").arg(count));
    }

    ui->repeatOrderTableWidget->setRowCount(0);

    if (circularList.isEmpty()) {
        ui->repeatCurrentTitleLabel->setText("No track currently active");
        ui->repeatCurrentMetaLabel->setText(
            "Add or import songs in My Playlist to populate the circular loop.");

        ui->nodeFirstLabel->setText("First Song");
        ui->nodeMiddleLabel->setText("Next Songs");
        ui->nodeLastLabel->setText("Last Song");
        ui->nodeWrapFirstLabel->setText("Back to First");

        updateEmptyStateForTable(ui->repeatOrderTableWidget, ui->repeatEmptyStateFrame);
        return;
    }

    CircularNode *activeCirc = nullptr;
    if (playingSongId != -1) {
        activeCirc = circularList.searchById(playingSongId);
    }
    if (activeCirc == nullptr) {
        activeCirc = circularList.getCurrent();
    }
    if (activeCirc == nullptr) {
        activeCirc = circularList.getHead();
    }

    if (activeCirc != nullptr) {
        Node *currSong = playlist.searchById(activeCirc->songId);
        Node *nextSong = nullptr;
        if (activeCirc->next != nullptr) {
            nextSong = playlist.searchById(activeCirc->next->songId);
        }

        if (currSong != nullptr) {
            QString titleStr = QString::fromStdString(currSong->data.title);
            QString artistStr = QString::fromStdString(currSong->data.artist);
            QString nextTitleStr = "—";
            if (nextSong != nullptr) {
                nextTitleStr = QString::fromStdString(nextSong->data.title);
            }

            QString wrapNote = "";
            if (activeCirc == circularList.getTail()) {
                wrapNote = " (Wraps to #1)";
            }

            ui->repeatCurrentTitleLabel->setText(titleStr);
            ui->repeatCurrentMetaLabel->setText(
                QString("Artist: %1  •  Song ID: %2  •  Next: %3%4")
                    .arg(artistStr)
                    .arg(currSong->data.id)
                    .arg(nextTitleStr)
                    .arg(wrapNote));
        }
    }

    Node *headSong = playlist.searchById(circularList.getHead()->songId);
    Node *tailSong = playlist.searchById(circularList.getTail()->songId);
    QString headName = "First Song";
    if (headSong != nullptr) {
        headName = truncatePillText(QString::fromStdString(headSong->data.title), 15);
    }
    QString tailName = "Last Song";
    if (tailSong != nullptr) {
        tailName = truncatePillText(QString::fromStdString(tailSong->data.title), 15);
    }

    ui->nodeFirstLabel->setText("#1 " + headName);
    if (count == 1) {
        ui->nodeMiddleLabel->setText("Single Track");
    } else if (count == 2) {
        ui->nodeMiddleLabel->setText("Direct Link");
    } else {
        ui->nodeMiddleLabel->setText(QString("%1 More").arg(count - 2));
    }
    ui->nodeLastLabel->setText(QString("#%1 %2").arg(count).arg(tailName));
    ui->nodeWrapFirstLabel->setText("↺ #1 " + headName);

    CircularNode *headNode = circularList.getHead();
    CircularNode *temp = headNode;
    int loopPos = 1;
    int rowToSelect = -1;

    do {
        Node *song = playlist.searchById(temp->songId);
        Node *nextSong = nullptr;
        if (temp->next != nullptr) {
            nextSong = playlist.searchById(temp->next->songId);
        }

        QString songTitle = "Unknown Song";
        QString songArtist = "Unknown Artist";
        if (song != nullptr) {
            songTitle = QString::fromStdString(song->data.title);
            songArtist = QString::fromStdString(song->data.artist);
        }

        QString nextTitle = "Unknown";
        if (nextSong != nullptr) {
            nextTitle = QString::fromStdString(nextSong->data.title);
        }

        QString nextColumnText;
        if (temp == circularList.getTail()) {
            nextColumnText = QString("↺ %1 (Loops back to #1)").arg(nextTitle);
        } else {
            nextColumnText = QString("→ %1").arg(nextTitle);
        }

        int row = ui->repeatOrderTableWidget->rowCount();
        ui->repeatOrderTableWidget->insertRow(row);

        QTableWidgetItem *posItem = new QTableWidgetItem("#" + QString::number(loopPos));
        posItem->setData(Qt::UserRole, temp->songId);

        ui->repeatOrderTableWidget->setItem(row, 0, posItem);
        ui->repeatOrderTableWidget->setItem(row, 1, new QTableWidgetItem(songTitle));
        ui->repeatOrderTableWidget->setItem(row, 2, new QTableWidgetItem(songArtist));
        ui->repeatOrderTableWidget->setItem(row, 3, new QTableWidgetItem(nextColumnText));

        if (playingSongId != -1 && temp->songId == playingSongId) {
            rowToSelect = row;
        } else if (playingSongId == -1 && temp == activeCirc) {
            rowToSelect = row;
        }

        temp = temp->next;
        loopPos++;
    } while (temp != headNode);

    if (rowToSelect >= 0) {
        ui->repeatOrderTableWidget->selectRow(rowToSelect);
    }

    updateEmptyStateForTable(ui->repeatOrderTableWidget, ui->repeatEmptyStateFrame);
}

// ============================================================================
// Phase 7: Playback History Stack & Undo Operations Stack (<-> GUI)
// ============================================================================

// Pushes a new playback snapshot onto the History Stack (stored by value)
void MainWindow::recordPlaybackHistory(const Song &song)
{
    QDateTime now = QDateTime::currentDateTime();
    std::string dateStr = now.toString("yyyy-MM-dd").toStdString();
    std::string timeStr = now.toString("hh:mm:ss AP").toStdString();

    HistoryRecord record(song.id, song.title, song.artist, song.durationMs, dateStr, timeStr);
    historyStack.push(record);
    refreshHistoryTable();
}

// Rebuilds the Playback History table by traversing HistoryStack from top to bottom
// WITHOUT popping or modifying any nodes in the stack.
void MainWindow::refreshHistoryTable()
{
    ui->historyTableWidget->setRowCount(0);

    HistoryNode *temp = historyStack.getTop();
    while (temp != nullptr) {
        int row = ui->historyTableWidget->rowCount();
        ui->historyTableWidget->insertRow(row);

        ui->historyTableWidget->setItem(
            row, 0, new QTableWidgetItem(QString::fromStdString(temp->data.songTitle)));
        ui->historyTableWidget->setItem(
            row, 1, new QTableWidgetItem(QString::fromStdString(temp->data.artistName)));
        ui->historyTableWidget->setItem(
            row, 2, new QTableWidgetItem(formatDurationMs(temp->data.durationMs)));
        ui->historyTableWidget->setItem(
            row, 3, new QTableWidgetItem(QString::fromStdString(temp->data.playedDate)));
        ui->historyTableWidget->setItem(
            row, 4, new QTableWidgetItem(QString::fromStdString(temp->data.playedTime)));

        temp = temp->next;
    }

    int totalHistory = historyStack.getSize();
    if (totalHistory == 1) {
        ui->historyCountBadge->setText("1 Record");
    } else {
        ui->historyCountBadge->setText(QString("%1 Records").arg(totalHistory));
    }

    ui->clearHistoryButton->setEnabled(!historyStack.isEmpty());
    updateEmptyStateForTable(ui->historyTableWidget, ui->historyEmptyStateFrame);
}

// Enables or disables Undo buttons based on whether undoStack has pending actions
void MainWindow::updateUndoButtonsState()
{
    bool hasUndo = !undoStack.isEmpty();
    ui->playlistUndoButton->setEnabled(hasUndo);
    ui->historyUndoButton->setEnabled(hasUndo);

    if (hasUndo) {
        UndoAction topAction;
        undoStack.peek(topAction);
        QString tip = QString("Undo: %1 \"%2\" (%3 action(s) on stack)")
                          .arg(QString::fromStdString(topAction.actionDescription))
                          .arg(QString::fromStdString(topAction.affectedSong.title))
                          .arg(undoStack.getSize());
        ui->playlistUndoButton->setToolTip(tip);
        ui->historyUndoButton->setToolTip(tip);
    } else {
        ui->playlistUndoButton->setToolTip("Nothing to undo");
        ui->historyUndoButton->setToolTip("Nothing to undo");
    }
}

// Clears all playback history records after user confirmation
void MainWindow::handleClearHistory()
{
    if (historyStack.isEmpty()) {
        QMessageBox::information(this, "History Already Empty",
                                 "There are no playback history records to clear.");
        return;
    }

    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "Confirm Clear History",
        QString("Clear all %1 playback history record(s)?").arg(historyStack.getSize()),
        QMessageBox::Yes | QMessageBox::No);

    if (reply != QMessageBox::Yes) {
        return;
    }

    historyStack.clear();
    refreshHistoryTable();
    ui->statusbar->showMessage("Playback history cleared.", 4000);
}

// Reverses the most recent playlist modification using UndoStack (peek -> reverse -> pop).
// Never pushes another undo action while undoing, and preserves the undo record on conflict.
void MainWindow::handleUndo()
{
    if (undoStack.isEmpty()) {
        updateUndoButtonsState();
        ui->statusbar->showMessage("Nothing to undo — the Undo Stack is empty.", 3500);
        return;
    }

    // Peek at the top action without popping it yet
    UndoAction action;
    if (!undoStack.peek(action)) {
        return;
    }

    isPerformingUndo = true;
    bool reversed = false;
    QString confirmMsg = "";

    // Case 1: Undo an Insertion (Add, Import, Insert Front/End/After/Position)
    if (action.operationType == UNDO_INSERT) {
        Node *existing = playlist.searchById(action.songId);
        if (existing == nullptr) {
            isPerformingUndo = false;
            QMessageBox::warning(
                this,
                "Undo Conflict",
                QString("Could not undo \"%1\" because Song ID %2 is no longer in the playlist. "
                        "The undo record was kept safely.")
                    .arg(QString::fromStdString(action.actionDescription))
                    .arg(action.songId));
            return;
        }

        bool removingPlayingSong = (action.songId == playingSongId);
        if (playlist.deleteById(action.songId)) {
            circularList.deleteById(action.songId);
            requestQueue.deleteRequestsBySongId(action.songId);

            if (removingPlayingSong) {
                stopAndResetPlaybackUi();
            }

            Node *newCurr = playlist.getCurrent();
            if (newCurr != nullptr) {
                circularList.setCurrentById(newCurr->data.id);
            }

            reversed = true;
            confirmMsg = QString("Undid %1: removed \"%2\" (ID %3).")
                             .arg(QString::fromStdString(action.actionDescription))
                             .arg(QString::fromStdString(action.affectedSong.title))
                             .arg(action.songId);
        }
    }
    // Case 2: Undo a Deletion (restore song with original ID, fields, and playlist position)
    else if (action.operationType == UNDO_DELETE) {
        // Prevent duplicate ID corruption — keep the undo record untouched on conflict
        if (playlist.searchById(action.affectedSong.id) != nullptr) {
            isPerformingUndo = false;
            QMessageBox::warning(
                this,
                "Undo Conflict — Duplicate Song ID",
                QString("Cannot restore \"%1\" because Song ID %2 already exists in the playlist. "
                        "The undo record was preserved safely.")
                    .arg(QString::fromStdString(action.affectedSong.title))
                    .arg(action.affectedSong.id));
            return;
        }

        int restorePos = action.originalPosition;
        if (restorePos < 1) {
            restorePos = 1;
        }
        if (restorePos > playlist.getSize() + 1) {
            restorePos = playlist.getSize() + 1;
        }

        if (playlist.insertAtPosition(action.affectedSong, restorePos)) {
            circularList.insertAtPosition(action.affectedSong.id, restorePos);

            // Keep circular current pointer aligned with any actively playing song
            if (playingSongId != -1) {
                circularList.setCurrentById(playingSongId);
            } else {
                playlist.setCurrentById(action.affectedSong.id);
                circularList.setCurrentById(action.affectedSong.id);
            }

            reversed = true;
            confirmMsg = QString("Undid Delete Song: restored \"%1\" (ID %2) at position #%3.")
                             .arg(QString::fromStdString(action.affectedSong.title))
                             .arg(action.affectedSong.id)
                             .arg(restorePos);
        }
    }
    // Case 3: Undo an Edit (restore previous song title, artist, filePath, and duration)
    else if (action.operationType == UNDO_EDIT) {
        Node *existing = playlist.searchById(action.songId);
        if (existing == nullptr) {
            isPerformingUndo = false;
            QMessageBox::warning(
                this,
                "Undo Conflict",
                QString("Cannot undo edit because Song ID %1 could not be found in the playlist. "
                        "The undo record was preserved safely.")
                    .arg(action.songId));
            return;
        }

        std::string currentPath = existing->data.filePath;
        if (playlist.updateSong(action.songId,
                                action.previousSong.title,
                                action.previousSong.artist,
                                action.previousSong.filePath,
                                action.previousSong.durationMs)) {
            requestQueue.syncSongTitleBySongId(action.songId, action.previousSong.title);
            circularList.updateSong(action.songId, action.songId);

            // Handle audio safely if the edited song's file path changed while playing
            if (action.songId == playingSongId && currentPath != action.previousSong.filePath) {
                bool wasPlaying = audioPlayer->isPlaying();
                stopAndResetPlaybackUi();
                if (wasPlaying && !action.previousSong.filePath.empty()) {
                    Node *restoredNode = playlist.searchById(action.songId);
                    playSongNode(restoredNode);
                }
            }

            reversed = true;
            confirmMsg = QString("Undid Edit Song: restored \"%1\" (ID %2).")
                             .arg(QString::fromStdString(action.previousSong.title))
                             .arg(action.songId);
        }
    }

    isPerformingUndo = false;

    // Pop the undo action ONLY after the reversal succeeded cleanly
    if (reversed) {
        undoStack.pop();
        hasUnsavedPlaylistChanges = true;
        refreshPlaylistTable();
        refreshRequestsTable();
        refreshRepeatAllPage();
        updateUndoButtonsState();
        ui->statusbar->showMessage(confirmMsg, 5500);
    } else {
        QMessageBox::warning(this, "Undo Failed",
                             "The most recent operation could not be reversed. The undo record was kept.");
    }
}

// ============================================================================
// Phase 8: File Handling (Save / Load Playlist & Automatic Session Storage)
// ============================================================================

// Returns a dedicated writable AppData directory for automatic session files,
// completely separate from manually exported user playlist files.
QString MainWindow::getSessionDirectoryPath() const
{
    QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QString sessionDir = baseDir + "/session";
    QDir dir;
    dir.mkpath(sessionDir);
    return sessionDir;
}

// Rebuilds the Circular Singly Linked List from the main Doubly Linked List
// in exact playlist order after loading a playlist or restoring a session.
void MainWindow::rebuildCircularListFromPlaylist()
{
    circularList.clear();

    Node *temp = playlist.getHead();
    while (temp != nullptr) {
        circularList.insertAtEnd(temp->data.id);
        temp = temp->next;
    }

    if (playlist.getCurrent() != nullptr) {
        circularList.setCurrentById(playlist.getCurrent()->data.id);
    }
}

// Counts how many songs in the playlist reference audio files missing from disk
int MainWindow::countMissingAudioFiles() const
{
    int missingCount = 0;
    Node *temp = playlist.getHead();

    while (temp != nullptr) {
        if (!temp->data.filePath.empty()) {
            QString path = QString::fromStdString(temp->data.filePath);
            if (!QFileInfo::exists(path)) {
                missingCount++;
            }
        }
        temp = temp->next;
    }

    return missingCount;
}

// Saves the current Doubly Linked List playlist to a user-chosen text file.
// Returns true if saved successfully, false if cancelled or an error occurred.
bool MainWindow::handleSavePlaylist()
{
    QString filePath = QFileDialog::getSaveFileName(
        this,
        "Save MusicFlow Playlist",
        "MyPlaylist.mfl",
        "MusicFlow Playlist (*.mfl);;Text Files (*.txt);;All Files (*.*)");

    if (filePath.isEmpty()) {
        ui->statusbar->showMessage("Save Playlist cancelled.", 3000);
        return false;
    }

    std::string errorMsg = "";
    bool ok = fileManager.savePlaylist(filePath.toStdString(), playlist, errorMsg);

    if (ok) {
        hasUnsavedPlaylistChanges = false;
        ui->statusbar->showMessage(
            QString("Playlist saved successfully (%1 track(s)): %2")
                .arg(playlist.getSize())
                .arg(QFileInfo(filePath).fileName()),
            5000);
        QMessageBox::information(
            this,
            "Playlist Saved",
            QString("Playlist saved successfully (%1 track(s)).").arg(playlist.getSize()));
        return true;
    } else {
        QString errText = QString::fromStdString(errorMsg);
        if (errText.isEmpty()) {
            errText = "Unable to open file.";
        }
        ui->statusbar->showMessage(errText, 5000);
        QMessageBox::warning(this, "Save Failed", errText);
        return false;
    }
}

// Loads a saved playlist safely: checks unsaved changes, validates the entire file
// BEFORE touching the existing playlist, then reconstructs playlist and syncs DS.
void MainWindow::handleLoadPlaylist()
{
    // Step 1: If there are unsaved changes, ask Save / Discard / Cancel
    if (hasUnsavedPlaylistChanges && !playlist.isEmpty()) {
        QMessageBox prompt(this);
        prompt.setWindowTitle("Unsaved Playlist Changes");
        prompt.setText("Your current playlist has unsaved changes.");
        prompt.setInformativeText("Would you like to save your current playlist before loading another one?");
        prompt.setStandardButtons(QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        prompt.setDefaultButton(QMessageBox::Save);
        prompt.setStyleSheet(styleSheet());

        int choice = prompt.exec();
        if (choice == QMessageBox::Cancel) {
            return;
        }
        if (choice == QMessageBox::Save) {
            if (!handleSavePlaylist()) {
                return; // Save was cancelled or failed -> cancel Load
            }
        }
    }

    // Step 2: Let the user pick a saved playlist file
    QString filePath = QFileDialog::getOpenFileName(
        this,
        "Load MusicFlow Playlist",
        QString(),
        "MusicFlow Playlist (*.mfl *.txt);;All Files (*.*)");

    if (filePath.isEmpty()) {
        ui->statusbar->showMessage("Load Playlist cancelled.", 3000);
        return;
    }

    // Step 3: Read and validate the COMPLETE file into a temporary DoublyLinkedList
    // before stopping playback or modifying the user's existing playlist!
    DoublyLinkedList validatedPlaylist;
    std::string errorMsg = "";
    bool valid = fileManager.loadPlaylist(filePath.toStdString(), validatedPlaylist, errorMsg);

    if (!valid) {
        QString errText = QString::fromStdString(errorMsg);
        if (errText.isEmpty()) {
            errText = "Unable to open file.";
        }
        ui->statusbar->showMessage(errText, 5500);
        QMessageBox::warning(
            this,
            "Load Failed",
            errText + "\n\nYour existing playlist was left untouched.");
        return;
    }

    // Step 4: Stop current playback safely before replacing the playlist
    stopAndResetPlaybackUi();
    metadataProbePlayer->stop();
    activeProbeSongId = -1;

    // Step 5: Clear old playlist and reconstruct using insertAtEnd() in exact order
    playlist.clear();
    Node *temp = validatedPlaylist.getHead();
    while (temp != nullptr) {
        playlist.insertAtEnd(temp->data);
        temp = temp->next;
    }

    // Step 6: Synchronize CircularLinkedList, reset UndoStack, clear stale requests
    rebuildCircularListFromPlaylist();
    undoStack.clear();

    int clearedRequests = requestQueue.getSize();
    if (clearedRequests > 0) {
        requestQueue.clear();
    }

    lastProbedSongId = 0;
    hasUnsavedPlaylistChanges = false;

    // Step 7: Refresh all GUI views
    refreshPlaylistTable();
    refreshRequestsTable();
    refreshRepeatAllPage();
    updateUndoButtonsState();
    startNextMetadataProbe();

    // Step 8: Report success plus any missing audio files or cleared old requests
    int missingFiles = countMissingAudioFiles();
    QString summary = QString("Playlist loaded successfully (%1 track(s)).")
                          .arg(playlist.getSize());

    if (clearedRequests > 0) {
        summary += QString("\n• Cleared %1 pending song request(s) from the previous playlist.")
                       .arg(clearedRequests);
    }
    if (missingFiles > 0) {
        summary += QString("\n• Audio file not found for %1 track(s) (marked [Audio Unavailable]). "
                           "Use Edit Song to locate replacement audio files.")
                       .arg(missingFiles);
    }

    ui->statusbar->showMessage(
        QString("Playlist loaded successfully (%1 track(s)).").arg(playlist.getSize()),
        5000);
    QMessageBox::information(this, "Playlist Loaded", summary);
}

// Automatically saves playlist, FIFO requests, LIFO history, and preferences to AppData
void MainWindow::saveCurrentSession()
{
    QString sessionDir = getSessionDirectoryPath();
    std::string err = "";

    fileManager.savePlaylist((sessionDir + "/session_playlist.mfl").toStdString(),
                             playlist, err);
    fileManager.saveRequests((sessionDir + "/session_requests.mfl").toStdString(),
                             requestQueue, err);
    fileManager.saveHistory((sessionDir + "/session_history.mfl").toStdString(),
                            historyStack, err);

    AppSettings settings;
    settings.volumePercent = ui->volumeSlider->value();
    settings.repeatAllEnabled = repeatAllEnabled;
    fileManager.saveSettings((sessionDir + "/session_settings.mfl").toStdString(),
                             settings, err);
}

// Automatically restores the previous session on launch WITHOUT starting audio playback
void MainWindow::restorePreviousSession()
{
    QString sessionDir = getSessionDirectoryPath();
    QString playlistSessionPath = sessionDir + "/session_playlist.mfl";
    QString requestsSessionPath = sessionDir + "/session_requests.mfl";
    QString historySessionPath = sessionDir + "/session_history.mfl";
    QString settingsSessionPath = sessionDir + "/session_settings.mfl";

    bool restoredAnything = false;
    std::string err = "";

    // 1. Restore Playlist & Circular Singly Linked List
    if (QFileInfo::exists(playlistSessionPath)) {
        if (fileManager.loadPlaylist(playlistSessionPath.toStdString(), playlist, err)) {
            rebuildCircularListFromPlaylist();
            restoredAnything = true;
        }
    }

    // 2. Restore Pending Song Requests in exact FIFO order (remove any orphaned song IDs)
    if (QFileInfo::exists(requestsSessionPath)) {
        SinglyLinkedList loadedQueue;
        if (fileManager.loadRequests(requestsSessionPath.toStdString(), loadedQueue, err)) {
            requestQueue.clear();
            RequestNode *temp = loadedQueue.getHead();
            while (temp != nullptr) {
                if (playlist.searchById(temp->data.songId) != nullptr) {
                    requestQueue.addRequest(temp->data);
                }
                temp = temp->next;
            }
            restoredAnything = true;
        }
    }

    // 3. Restore Playback History in exact LIFO order
    if (QFileInfo::exists(historySessionPath)) {
        if (fileManager.loadHistory(historySessionPath.toStdString(), historyStack, err)) {
            restoredAnything = true;
        }
    }

    // 4. Restore Volume & Repeat-All preferences (never auto-plays audio!)
    if (QFileInfo::exists(settingsSessionPath)) {
        AppSettings settings;
        if (fileManager.loadSettings(settingsSessionPath.toStdString(), settings, err)) {
            ui->volumeSlider->setValue(settings.volumePercent);
            audioPlayer->setVolumePercent(settings.volumePercent);
            ui->volumeValueLabel->setText(QString::number(settings.volumePercent) + "%");
            updateVolumeIcon();

            ui->repeatAllToggleButton->setChecked(settings.repeatAllEnabled);
            restoredAnything = true;
        }
    }

    hasUnsavedPlaylistChanges = false;

    if (restoredAnything) {
        int missingFiles = countMissingAudioFiles();
        if (missingFiles > 0) {
            ui->statusbar->showMessage(
                QString("Previous session restored (%1 track(s), %2 audio file(s) unavailable).")
                    .arg(playlist.getSize())
                    .arg(missingFiles),
                6000);
        } else {
            ui->statusbar->showMessage(
                QString("Previous session restored (%1 track(s), %2 request(s), %3 history record(s)).")
                    .arg(playlist.getSize())
                    .arg(requestQueue.getSize())
                    .arg(historyStack.getSize()),
                5500);
        }
    }
}
