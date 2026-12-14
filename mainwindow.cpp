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
#include <QEventLoop>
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
#include <QTableWidgetItem>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

// ============================================================================
// Constructor, Destructor & Auto-Save on Close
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

    ui->setupUi(this);
    setWindowTitle("MusicFlow");
    setWindowIcon(QIcon(":/icons/logo.svg"));

    loadStyleSheet();
    setupIcons();
    setupTables();
    setupConnections();

    // Initialize audio volume & progress controls
    int initialVolume = ui->volumeSlider->value();
    audioPlayer->setVolumePercent(initialVolume);
    ui->volumeValueLabel->setText(QString::number(initialVolume) + "%");
    ui->progressSlider->setRange(0, 0);
    ui->progressSlider->setValue(0);

    // Automatically restore saved playlist from previous session (does not auto-play)
    switchToPage(PlaylistPage);
    restoreSavedPlaylist();
    refreshPlaylistTable();
    refreshRequestsTable();
    refreshHistoryTable();
    updateUndoButtonState();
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

// Automatically saves the playlist when the application closes normally
void MainWindow::closeEvent(QCloseEvent *event)
{
    if (audioPlayer != nullptr) {
        audioPlayer->stop();
    }
    if (metadataProbePlayer != nullptr) {
        metadataProbePlayer->stop();
    }

    QString sessionPath = getSessionPlaylistPath();
    fileManager.savePlaylist(sessionPath.toStdString(), playlist);
    event->accept();
}

// ============================================================================
// UI Initialization Helpers
// ============================================================================

void MainWindow::loadStyleSheet()
{
    QFile styleFile(":/styles/musicflow.qss");
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        setStyleSheet(QString::fromUtf8(styleFile.readAll()));
        styleFile.close();
    }
}

void MainWindow::setupIcons()
{
    ui->brandLogoLabel->setPixmap(QIcon(":/icons/logo.svg").pixmap(QSize(42, 42)));
    ui->albumArtLabel->setPixmap(QIcon(":/icons/album-art.svg").pixmap(QSize(56, 56)));

    ui->playlistEmptyIconLabel->setPixmap(QIcon(":/icons/playlist.svg").pixmap(QSize(54, 54)));
    ui->requestsEmptyIconLabel->setPixmap(QIcon(":/icons/requests.svg").pixmap(QSize(50, 50)));
    ui->historyEmptyIconLabel->setPixmap(QIcon(":/icons/history.svg").pixmap(QSize(50, 50)));

    QSize navSize(19, 19);
    ui->navPlaylistButton->setIcon(QIcon(":/icons/playlist.svg"));
    ui->navPlaylistButton->setIconSize(navSize);
    ui->navRequestsButton->setIcon(QIcon(":/icons/requests.svg"));
    ui->navRequestsButton->setIconSize(navSize);
    ui->navHistoryButton->setIcon(QIcon(":/icons/history.svg"));
    ui->navHistoryButton->setIconSize(navSize);

    ui->playlistSearchEdit->addAction(QIcon(":/icons/search.svg"), QLineEdit::LeadingPosition);
    ui->requestSearchEdit->addAction(QIcon(":/icons/search.svg"), QLineEdit::LeadingPosition);

    QSize btnSize(16, 16);
    ui->addSongsButton->setIcon(QIcon(":/icons/add.svg"));
    ui->addSongsButton->setIconSize(btnSize);
    ui->editSongButton->setIcon(QIcon(":/icons/edit.svg"));
    ui->editSongButton->setIconSize(btnSize);
    ui->deleteSongButton->setIcon(QIcon(":/icons/delete.svg"));
    ui->deleteSongButton->setIconSize(btnSize);
    ui->playlistUndoButton->setIcon(QIcon(":/icons/undo.svg"));
    ui->playlistUndoButton->setIconSize(btnSize);

    ui->searchRequestButton->setIcon(QIcon(":/icons/search.svg"));
    ui->searchRequestButton->setIconSize(btnSize);
    ui->addRequestButton->setIcon(QIcon(":/icons/add.svg"));
    ui->addRequestButton->setIconSize(btnSize);
    ui->editRequestButton->setIcon(QIcon(":/icons/edit.svg"));
    ui->editRequestButton->setIconSize(btnSize);
    ui->deleteRequestButton->setIcon(QIcon(":/icons/delete.svg"));
    ui->deleteRequestButton->setIconSize(btnSize);
    ui->processFirstRequestButton->setIcon(QIcon(":/icons/process.svg"));
    ui->processFirstRequestButton->setIconSize(btnSize);

    ui->clearHistoryButton->setIcon(QIcon(":/icons/delete.svg"));
    ui->clearHistoryButton->setIconSize(btnSize);

    ui->previousButton->setIcon(QIcon(":/icons/previous.svg"));
    ui->previousButton->setIconSize(QSize(18, 18));
    ui->playPauseButton->setIcon(QIcon(":/icons/play.svg"));
    ui->playPauseButton->setIconSize(QSize(20, 20));
    ui->stopButton->setIcon(QIcon(":/icons/stop.svg"));
    ui->stopButton->setIconSize(QSize(16, 16));
    ui->nextButton->setIcon(QIcon(":/icons/next.svg"));
    ui->nextButton->setIconSize(QSize(18, 18));
    ui->repeatButton->setIcon(QIcon(":/icons/repeat.svg"));
    ui->repeatButton->setIconSize(QSize(16, 16));

    updateVolumeIcon();
    ui->volumeIconButton->setIconSize(QSize(18, 18));
}

void MainWindow::setupTables()
{
    QTableWidget *tables[3] = {
        ui->playlistTableWidget,
        ui->requestsTableWidget,
        ui->historyTableWidget
    };

    for (int i = 0; i < 3; i++) {
        tables[i]->verticalHeader()->setVisible(false);
        tables[i]->verticalHeader()->setDefaultSectionSize(44);
        tables[i]->setEditTriggers(QAbstractItemView::NoEditTriggers);
        tables[i]->setFocusPolicy(Qt::NoFocus);
        tables[i]->horizontalHeader()->setHighlightSections(false);
        tables[i]->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    }

    // Playlist table: ID, Title, Artist, Duration
    ui->playlistTableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    ui->playlistTableWidget->setColumnWidth(0, 75);
    ui->playlistTableWidget->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    ui->playlistTableWidget->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    ui->playlistTableWidget->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);
    ui->playlistTableWidget->setColumnWidth(3, 110);

    // Song Requests table: Request ID, Song Title, Artist, Requester, Queue Position
    ui->requestsTableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    ui->requestsTableWidget->setColumnWidth(0, 105);
    ui->requestsTableWidget->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    ui->requestsTableWidget->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    ui->requestsTableWidget->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    ui->requestsTableWidget->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
    ui->requestsTableWidget->setColumnWidth(4, 130);

    // Playback History table: Song Title, Artist, Duration, Date, Time
    ui->historyTableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    ui->historyTableWidget->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    ui->historyTableWidget->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Fixed);
    ui->historyTableWidget->setColumnWidth(2, 95);
    ui->historyTableWidget->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);
    ui->historyTableWidget->setColumnWidth(3, 120);
    ui->historyTableWidget->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
    ui->historyTableWidget->setColumnWidth(4, 120);
}

void MainWindow::setupConnections()
{
    // Sidebar navigation (3 pages)
    navButtonGroup->setExclusive(true);
    navButtonGroup->addButton(ui->navPlaylistButton, PlaylistPage);
    navButtonGroup->addButton(ui->navRequestsButton, RequestsPage);
    navButtonGroup->addButton(ui->navHistoryButton, HistoryPage);
    connect(navButtonGroup, &QButtonGroup::idClicked, this, &MainWindow::switchToPage);

    // Playlist buttons & table
    connect(ui->addSongsButton, &QPushButton::clicked, this, &MainWindow::handleAddSongs);
    connect(ui->editSongButton, &QPushButton::clicked, this, &MainWindow::handleEditSong);
    connect(ui->deleteSongButton, &QPushButton::clicked, this, &MainWindow::handleDeleteSong);
    connect(ui->playlistUndoButton, &QPushButton::clicked, this, &MainWindow::handleUndo);
    connect(ui->playlistSearchEdit, &QLineEdit::textChanged,
            this, &MainWindow::handlePlaylistSearchChanged);
    connect(ui->playlistTableWidget, &QTableWidget::cellClicked,
            this, &MainWindow::handlePlaylistRowClicked);
    connect(ui->playlistTableWidget, &QTableWidget::cellDoubleClicked,
            this, &MainWindow::handlePlaylistRowDoubleClicked);

    // Bottom playback controls & Repeat-All toggle
    connect(ui->playPauseButton, &QPushButton::clicked, this, &MainWindow::handlePlayPause);
    connect(ui->stopButton, &QPushButton::clicked, this, &MainWindow::handleStop);
    connect(ui->nextButton, &QPushButton::clicked, this, &MainWindow::handleNextSong);
    connect(ui->previousButton, &QPushButton::clicked, this, &MainWindow::handlePreviousSong);
    connect(ui->repeatButton, &QPushButton::toggled, this, &MainWindow::handleRepeatToggled);

    connect(ui->progressSlider, &QSlider::sliderPressed, this, &MainWindow::handleProgressSliderPressed);
    connect(ui->progressSlider, &QSlider::sliderMoved, this, &MainWindow::handleProgressSliderMoved);
    connect(ui->progressSlider, &QSlider::sliderReleased, this, &MainWindow::handleProgressSliderReleased);
    connect(ui->volumeSlider, &QSlider::valueChanged, this, &MainWindow::handleVolumeSliderChanged);
    connect(ui->volumeIconButton, &QPushButton::clicked, this, &MainWindow::handleToggleMute);

    // AudioPlayer & background metadata probe signals
    connect(audioPlayer, &AudioPlayer::positionUpdated, this, &MainWindow::handleAudioPositionUpdated);
    connect(audioPlayer, &AudioPlayer::durationUpdated, this, &MainWindow::handleAudioDurationUpdated);
    connect(audioPlayer, &AudioPlayer::playbackStateUpdated, this, &MainWindow::handlePlaybackStateUpdated);
    connect(audioPlayer, &AudioPlayer::trackFinished, this, &MainWindow::handleTrackFinished);
    connect(audioPlayer, &AudioPlayer::metadataUpdated, this, &MainWindow::handleAudioMetadataUpdated);
    connect(audioPlayer, &AudioPlayer::errorMessageOccurred, this, &MainWindow::handleAudioError);

    connect(metadataProbePlayer, &QMediaPlayer::mediaStatusChanged,
            this, &MainWindow::handleMetadataProbeStatusChanged);
    connect(metadataProbePlayer, &QMediaPlayer::errorOccurred,
            this, &MainWindow::handleMetadataProbeError);

    // Song Requests controls
    connect(ui->addRequestButton, &QPushButton::clicked, this, &MainWindow::handleAddRequest);
    connect(ui->editRequestButton, &QPushButton::clicked, this, &MainWindow::handleEditRequest);
    connect(ui->deleteRequestButton, &QPushButton::clicked, this, &MainWindow::handleDeleteRequest);
    connect(ui->searchRequestButton, &QPushButton::clicked, this, &MainWindow::handleSearchRequest);
    connect(ui->requestSearchEdit, &QLineEdit::textChanged,
            this, &MainWindow::handleRequestSearchChanged);
    connect(ui->processFirstRequestButton, &QPushButton::clicked,
            this, &MainWindow::handleProcessFirstRequest);

    // Playback History controls
    connect(ui->clearHistoryButton, &QPushButton::clicked, this, &MainWindow::handleClearHistory);
}

void MainWindow::switchToPage(int pageIndex)
{
    ui->pagesStackedWidget->setCurrentIndex(pageIndex);

    if (pageIndex == PlaylistPage) {
        ui->navPlaylistButton->setChecked(true);
    } else if (pageIndex == RequestsPage) {
        ui->navRequestsButton->setChecked(true);
        refreshRequestsTable();
    } else if (pageIndex == HistoryPage) {
        ui->navHistoryButton->setChecked(true);
        refreshHistoryTable();
    }
}

// ============================================================================
// Table Refresh & Small Formatting Helpers
// ============================================================================

void MainWindow::updateEmptyState(QTableWidget *table, QFrame *emptyStateFrame)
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

int MainWindow::getSelectedTableId(QTableWidget *table) const
{
    int selectedRow = table->currentRow();
    if (selectedRow < 0) {
        return -1;
    }

    QTableWidgetItem *idItem = table->item(selectedRow, 0);
    if (idItem == nullptr) {
        return -1;
    }

    return idItem->text().toInt();
}

// Rebuilds the playlist table directly by traversing DoublyLinkedList from head to tail
void MainWindow::refreshPlaylistTable()
{
    ui->playlistTableWidget->setRowCount(0);

    QString query = ui->playlistSearchEdit->text().trimmed();
    Node *currentNode = playlist.getCurrent();
    int rowToSelect = -1;
    long long totalDurationMs = 0;

    Node *temp = playlist.getHead();
    while (temp != nullptr) {
        totalDurationMs = totalDurationMs + temp->data.durationMs;

        QString idText = QString::number(temp->data.id);
        QString titleText = QString::fromStdString(temp->data.title);
        QString artistText = QString::fromStdString(temp->data.artist);
        QString durationText = formatDurationMs(temp->data.durationMs);

        bool matchesSearch = query.isEmpty()
            || idText.contains(query, Qt::CaseInsensitive)
            || titleText.contains(query, Qt::CaseInsensitive)
            || artistText.contains(query, Qt::CaseInsensitive);

        if (matchesSearch) {
            int row = ui->playlistTableWidget->rowCount();
            ui->playlistTableWidget->insertRow(row);

            bool audioMissing = false;
            if (!temp->data.filePath.empty()) {
                if (!QFileInfo::exists(QString::fromStdString(temp->data.filePath))) {
                    audioMissing = true;
                }
            }

            QTableWidgetItem *titleItem = new QTableWidgetItem(
                audioMissing ? (titleText + "  [Audio Unavailable]") : titleText);
            if (audioMissing) {
                titleItem->setForeground(QBrush(QColor("#FCA5A5")));
                titleItem->setToolTip(
                    "Audio file not found on disk. Click Edit Song to select a replacement file.");
            }

            ui->playlistTableWidget->setItem(row, 0, new QTableWidgetItem(idText));
            ui->playlistTableWidget->setItem(row, 1, titleItem);
            ui->playlistTableWidget->setItem(row, 2, new QTableWidgetItem(artistText));
            ui->playlistTableWidget->setItem(row, 3, new QTableWidgetItem(durationText));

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
    ui->playlistTotalDurationLabel->setText(formatDurationMs(totalDurationMs));

    if (playlist.isEmpty()) {
        ui->playlistEmptyTitleLabel->setText("Your playlist is empty");
        ui->playlistEmptyDescLabel->setText(
            "Click Add Songs to select local audio files from your computer.");
    } else if (ui->playlistTableWidget->rowCount() == 0) {
        ui->playlistEmptyTitleLabel->setText("No matching songs found");
        ui->playlistEmptyDescLabel->setText(
            QString("No tracks matched \"%1\".").arg(query));
    }

    updateEmptyState(ui->playlistTableWidget, ui->playlistEmptyStateFrame);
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
        ui->albumArtLabel->setPixmap(QIcon(":/icons/album-art.svg").pixmap(QSize(56, 56)));
        return;
    }

    ui->nowPlayingTitleLabel->setText(QString::fromStdString(displayNode->data.title));
    ui->nowPlayingArtistLabel->setText(QString::fromStdString(displayNode->data.artist));

    if (!audioPlayer->isPlaying() && !audioPlayer->isPaused()) {
        ui->totalTimeLabel->setText(formatDurationMs(displayNode->data.durationMs));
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

void MainWindow::updateUndoButtonState()
{
    bool hasUndo = !undoStack.isEmpty();
    ui->playlistUndoButton->setEnabled(hasUndo);

    if (hasUndo) {
        UndoAction topAction;
        undoStack.peek(topAction);
        ui->playlistUndoButton->setToolTip(
            QString("Undo: %1 \"%2\"")
                .arg(QString::fromStdString(topAction.actionDescription))
                .arg(QString::fromStdString(topAction.affectedSong.title)));
    } else {
        ui->playlistUndoButton->setToolTip("Nothing to undo");
    }
}

// ============================================================================
// Playlist Actions (Merged Add Songs, Edit, Delete, Undo)
// ============================================================================

// Merged Add Songs dialog: select one or multiple local audio files, auto-detect
// metadata (title, artist, duration), keep title & artist editable for a single
// song, and insert at End, Front, or a Specific Position.
void MainWindow::handleAddSongs()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Add Songs");
    dialog.setMinimumWidth(480);
    dialog.setStyleSheet(styleSheet());

    QVBoxLayout *mainLayout = new QVBoxLayout(&dialog);
    mainLayout->setSpacing(14);
    mainLayout->setContentsMargins(22, 20, 22, 20);

    // File selection row (supports 1 or multiple audio files)
    QWidget *fileRow = new QWidget(&dialog);
    QHBoxLayout *fileLayout = new QHBoxLayout(fileRow);
    fileLayout->setContentsMargins(0, 0, 0, 0);
    fileLayout->setSpacing(8);

    QLineEdit *filesDisplayEdit = new QLineEdit(&dialog);
    filesDisplayEdit->setReadOnly(true);
    filesDisplayEdit->setPlaceholderText("Choose one or more local audio files (MP3, WAV, FLAC...)");

    QPushButton *chooseButton = new QPushButton("Choose Files...", fileRow);
    chooseButton->setProperty("variant", "accent");
    fileLayout->addWidget(filesDisplayEdit, 1);
    fileLayout->addWidget(chooseButton);

    QFormLayout *formLayout = new QFormLayout();
    formLayout->setSpacing(10);

    QLineEdit *titleEdit = new QLineEdit(&dialog);
    titleEdit->setPlaceholderText("Auto-detected from audio file (editable)");

    QLineEdit *artistEdit = new QLineEdit(&dialog);
    artistEdit->setPlaceholderText("Auto-detected or Unknown Artist (editable)");

    QLabel *detectedDurationLabel = new QLabel("Auto-detected automatically", &dialog);
    detectedDurationLabel->setProperty("role", "pageSubtitle");

    // Simple position selector: At End (default), At Front, At Specific Position
    QWidget *positionRow = new QWidget(&dialog);
    QHBoxLayout *positionLayout = new QHBoxLayout(positionRow);
    positionLayout->setContentsMargins(0, 0, 0, 0);
    positionLayout->setSpacing(8);

    QComboBox *positionCombo = new QComboBox(positionRow);
    positionCombo->addItem("At End");
    positionCombo->addItem("At Front");
    positionCombo->addItem("At Specific Position");

    int maxPos = playlist.getSize() + 1;
    QSpinBox *positionSpin = new QSpinBox(positionRow);
    positionSpin->setRange(1, maxPos);
    positionSpin->setValue(maxPos);
    positionSpin->setEnabled(false);

    positionLayout->addWidget(positionCombo, 1);
    positionLayout->addWidget(positionSpin);

    formLayout->addRow("Audio Files:", fileRow);
    formLayout->addRow("Song Title:", titleEdit);
    formLayout->addRow("Artist:", artistEdit);
    formLayout->addRow("Duration:", detectedDurationLabel);
    formLayout->addRow("Insert Position:", positionRow);
    mainLayout->addLayout(formLayout);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttonBox->button(QDialogButtonBox::Ok)->setText("Add to Playlist");
    buttonBox->button(QDialogButtonBox::Ok)->setProperty("variant", "primary");
    mainLayout->addWidget(buttonBox);

    QStringList selectedFiles;
    long long singleDetectedDurationMs = 0;

    // Enable the position spin box only when "At Specific Position" is selected
    connect(positionCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            &dialog, [positionSpin](int index) {
        positionSpin->setEnabled(index == 2);
    });

    // Pick 1 or multiple audio files and auto-detect metadata when 1 file is picked
    connect(chooseButton, &QPushButton::clicked, &dialog, [&]() {
        QStringList picked = QFileDialog::getOpenFileNames(
            &dialog,
            "Select Audio Files",
            QString(),
            "Audio Files (*.mp3 *.wav *.ogg *.flac *.m4a *.aac *.wma);;All Files (*.*)");

        if (picked.isEmpty()) {
            return;
        }

        selectedFiles = picked;
        singleDetectedDurationMs = 0;

        if (selectedFiles.size() == 1) {
            QFileInfo info(selectedFiles[0]);
            filesDisplayEdit->setText(info.fileName());
            titleEdit->setEnabled(true);
            artistEdit->setEnabled(true);

            // Quick non-playing metadata probe for immediate preview in dialog
            QString detectedTitle = info.completeBaseName();
            QString detectedArtist = "Unknown Artist";

            QMediaPlayer quickProbe;
            QEventLoop waitLoop;
            QTimer timeoutTimer;
            timeoutTimer.setSingleShot(true);
            connect(&quickProbe, &QMediaPlayer::mediaStatusChanged, &waitLoop,
                    [&](QMediaPlayer::MediaStatus st) {
                if (st == QMediaPlayer::LoadedMedia || st == QMediaPlayer::InvalidMedia) {
                    waitLoop.quit();
                }
            });
            connect(&timeoutTimer, &QTimer::timeout, &waitLoop, &QEventLoop::quit);

            quickProbe.setSource(QUrl::fromLocalFile(selectedFiles[0]));
            timeoutTimer.start(350);
            waitLoop.exec();

            QMediaMetaData meta = quickProbe.metaData();
            QString metaTitle = meta.stringValue(QMediaMetaData::Title).trimmed();
            QString metaArtist = meta.stringValue(QMediaMetaData::ContributingArtist).trimmed();
            if (metaArtist.isEmpty()) {
                metaArtist = meta.stringValue(QMediaMetaData::AlbumArtist).trimmed();
            }
            if (metaArtist.isEmpty()) {
                metaArtist = meta.stringValue(QMediaMetaData::Author).trimmed();
            }

            if (!metaTitle.isEmpty()) {
                detectedTitle = metaTitle;
            }
            if (!metaArtist.isEmpty()) {
                detectedArtist = metaArtist;
            }
            if (quickProbe.duration() > 0) {
                singleDetectedDurationMs = quickProbe.duration();
                detectedDurationLabel->setText(formatDurationMs(singleDetectedDurationMs));
            } else {
                detectedDurationLabel->setText("Will be detected automatically");
            }

            titleEdit->setText(detectedTitle);
            artistEdit->setText(detectedArtist);
        } else {
            filesDisplayEdit->setText(QString("%1 audio files selected").arg(selectedFiles.size()));
            titleEdit->clear();
            artistEdit->clear();
            titleEdit->setPlaceholderText("Auto-detected for each selected file");
            artistEdit->setPlaceholderText("Auto-detected for each selected file");
            titleEdit->setEnabled(false);
            artistEdit->setEnabled(false);
            detectedDurationLabel->setText("Auto-detected for each file");
        }
    });

    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, [&]() {
        if (selectedFiles.isEmpty()) {
            QMessageBox::warning(&dialog, "No Files Selected",
                                 "Please choose at least one local audio file.");
            return;
        }
        if (selectedFiles.size() == 1 && titleEdit->text().trimmed().isEmpty()) {
            QMessageBox::warning(&dialog, "Missing Title", "Please enter a song title.");
            titleEdit->setFocus();
            return;
        }
        dialog.accept();
    });

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    // Determine starting 1-based insert position from the selector
    int insertPos = playlist.getSize() + 1;
    std::string posLabel = "Add Song";
    if (positionCombo->currentIndex() == 1) {
        insertPos = 1;
        posLabel = "Insert at Front";
    } else if (positionCombo->currentIndex() == 2) {
        insertPos = positionSpin->value();
        posLabel = "Insert at Position";
    }

    // Insert selected songs in exact selected order using insertAtPosition()
    int addedCount = 0;
    for (int i = 0; i < selectedFiles.size(); i++) {
        QFileInfo info(selectedFiles[i]);
        std::string finalTitle = info.completeBaseName().toStdString();
        std::string finalArtist = "Unknown Artist";
        long long durationMs = 0;

        if (selectedFiles.size() == 1) {
            finalTitle = titleEdit->text().trimmed().toStdString();
            QString editedArtist = artistEdit->text().trimmed();
            if (!editedArtist.isEmpty()) {
                finalArtist = editedArtist.toStdString();
            }
            durationMs = singleDetectedDurationMs;
        }

        int currentInsertPos = insertPos + addedCount;
        Song newSong(
            playlist.getNextAvailableId(),
            finalTitle,
            finalArtist,
            selectedFiles[i].toStdString(),
            durationMs);

        if (playlist.insertAtPosition(newSong, currentInsertPos)) {
            circularList.insertAtPosition(newSong.id, currentInsertPos);
            undoStack.push(UndoAction(UNDO_INSERT, newSong.id, currentInsertPos,
                                      newSong, Song(), posLabel));
            addedCount++;
        }
    }

    refreshPlaylistTable();
    updateUndoButtonState();
    startNextMetadataProbe();

    if (addedCount == 1) {
        ui->statusbar->showMessage("Added 1 song to your playlist.", 4000);
    } else if (addedCount > 1) {
        ui->statusbar->showMessage(
            QString("Added %1 songs to your playlist.").arg(addedCount),
            4000);
    }
}

void MainWindow::handleEditSong()
{
    int selectedId = getSelectedTableId(ui->playlistTableWidget);
    if (selectedId == -1) {
        QMessageBox::information(this, "No Song Selected", "Please select a song to edit.");
        return;
    }

    Node *existing = playlist.searchById(selectedId);
    if (existing == nullptr) {
        return;
    }

    Song previousCopy = existing->data;
    int originalPos = playlist.getPositionById(selectedId);

    QDialog dialog(this);
    dialog.setWindowTitle("Edit Song");
    dialog.setMinimumWidth(460);
    dialog.setStyleSheet(styleSheet());

    QVBoxLayout *mainLayout = new QVBoxLayout(&dialog);
    mainLayout->setSpacing(14);
    mainLayout->setContentsMargins(22, 20, 22, 20);

    QFormLayout *formLayout = new QFormLayout();
    formLayout->setSpacing(10);

    QLineEdit *titleEdit = new QLineEdit(QString::fromStdString(previousCopy.title), &dialog);
    QLineEdit *artistEdit = new QLineEdit(QString::fromStdString(previousCopy.artist), &dialog);

    QWidget *fileRow = new QWidget(&dialog);
    QHBoxLayout *fileLayout = new QHBoxLayout(fileRow);
    fileLayout->setContentsMargins(0, 0, 0, 0);
    fileLayout->setSpacing(8);

    QLineEdit *filePathEdit = new QLineEdit(QString::fromStdString(previousCopy.filePath), fileRow);
    QPushButton *browseButton = new QPushButton("Browse...", fileRow);
    browseButton->setProperty("variant", "toolbar");
    fileLayout->addWidget(filePathEdit, 1);
    fileLayout->addWidget(browseButton);

    connect(browseButton, &QPushButton::clicked, &dialog, [&dialog, filePathEdit]() {
        QString file = QFileDialog::getOpenFileName(
            &dialog,
            "Select Replacement Audio File",
            QString(),
            "Audio Files (*.mp3 *.wav *.ogg *.flac *.m4a *.aac *.wma);;All Files (*.*)");
        if (!file.isEmpty()) {
            filePathEdit->setText(file);
        }
    });

    formLayout->addRow("Song Title:", titleEdit);
    formLayout->addRow("Artist:", artistEdit);
    formLayout->addRow("Audio File:", fileRow);
    mainLayout->addLayout(formLayout);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttonBox->button(QDialogButtonBox::Ok)->setText("Save Changes");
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
        return;
    }

    QString newArtistText = artistEdit->text().trimmed();
    if (newArtistText.isEmpty()) {
        newArtistText = "Unknown Artist";
    }

    std::string newTitle = titleEdit->text().trimmed().toStdString();
    std::string newArtist = newArtistText.toStdString();
    std::string newFilePath = filePathEdit->text().trimmed().toStdString();
    long long newDuration = previousCopy.durationMs;
    if (newFilePath != previousCopy.filePath) {
        newDuration = 0; // Re-probe real duration if audio file changed
    }

    if (playlist.updateSong(selectedId, newTitle, newArtist, newFilePath, newDuration)) {
        Song updatedCopy(selectedId, newTitle, newArtist, newFilePath, newDuration);
        undoStack.push(UndoAction(UNDO_EDIT, selectedId, originalPos,
                                  updatedCopy, previousCopy, "Edit Song"));

        requestQueue.syncSongTitleBySongId(selectedId, newTitle);
        circularList.updateSong(selectedId, selectedId);

        if (selectedId == playingSongId && previousCopy.filePath != newFilePath) {
            bool wasPlaying = audioPlayer->isPlaying();
            stopPlaybackUi();
            if (wasPlaying && !newFilePath.empty()) {
                playSongNode(playlist.searchById(selectedId));
            }
        }

        if (newDuration == 0) {
            lastProbedSongId = 0;
            startNextMetadataProbe();
        }

        refreshPlaylistTable();
        refreshRequestsTable();
        updateUndoButtonState();
        ui->statusbar->showMessage(
            QString("Updated \"%1\".").arg(QString::fromStdString(newTitle)), 4000);
    }
}

void MainWindow::handleDeleteSong()
{
    int selectedId = getSelectedTableId(ui->playlistTableWidget);
    if (selectedId == -1) {
        QMessageBox::information(this, "No Song Selected", "Please select a song to delete.");
        return;
    }

    Node *existing = playlist.searchById(selectedId);
    if (existing == nullptr) {
        return;
    }

    Song deletedCopy = existing->data;
    int originalPos = playlist.getPositionById(selectedId);
    QString songTitle = QString::fromStdString(deletedCopy.title);

    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "Delete Song",
        QString("Remove \"%1\" from your playlist?").arg(songTitle),
        QMessageBox::Yes | QMessageBox::No);

    if (reply != QMessageBox::Yes) {
        return;
    }

    bool deletingPlayingSong = (selectedId == playingSongId);
    if (playlist.deleteById(selectedId)) {
        undoStack.push(UndoAction(UNDO_DELETE, deletedCopy.id, originalPos,
                                  deletedCopy, Song(), "Delete Song"));
        circularList.deleteById(selectedId);
        int removedRequests = requestQueue.deleteRequestsBySongId(selectedId);

        if (deletingPlayingSong) {
            stopPlaybackUi();
        }

        if (playlist.getCurrent() != nullptr) {
            circularList.setCurrentById(playlist.getCurrent()->data.id);
        }

        refreshPlaylistTable();
        refreshRequestsTable();
        updateUndoButtonState();

        if (removedRequests > 0) {
            ui->statusbar->showMessage(
                QString("Deleted \"%1\" and removed %2 pending request(s) for it.")
                    .arg(songTitle)
                    .arg(removedRequests),
                5000);
        } else {
            ui->statusbar->showMessage(QString("Deleted \"%1\".").arg(songTitle), 4000);
        }
    }
}

// Reverses the top playlist action from UndoStack (peek -> reverse -> pop on success)
void MainWindow::handleUndo()
{
    if (undoStack.isEmpty()) {
        updateUndoButtonState();
        return;
    }

    UndoAction action;
    if (!undoStack.peek(action)) {
        return;
    }

    bool reversed = false;
    QString message = "";

    if (action.operationType == UNDO_INSERT) {
        if (playlist.searchById(action.songId) == nullptr) {
            QMessageBox::warning(this, "Undo Unavailable",
                                 "This song is no longer in the playlist.");
            return;
        }

        bool removingPlaying = (action.songId == playingSongId);
        if (playlist.deleteById(action.songId)) {
            circularList.deleteById(action.songId);
            requestQueue.deleteRequestsBySongId(action.songId);
            if (removingPlaying) {
                stopPlaybackUi();
            }
            if (playlist.getCurrent() != nullptr) {
                circularList.setCurrentById(playlist.getCurrent()->data.id);
            }
            reversed = true;
            message = QString("Undid %1: removed \"%2\".")
                          .arg(QString::fromStdString(action.actionDescription))
                          .arg(QString::fromStdString(action.affectedSong.title));
        }
    } else if (action.operationType == UNDO_DELETE) {
        if (playlist.searchById(action.affectedSong.id) != nullptr) {
            QMessageBox::warning(this, "Undo Conflict",
                                 "A song with that ID already exists in the playlist.");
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
            if (playingSongId != -1) {
                circularList.setCurrentById(playingSongId);
            } else {
                playlist.setCurrentById(action.affectedSong.id);
                circularList.setCurrentById(action.affectedSong.id);
            }
            reversed = true;
            message = QString("Restored \"%1\" to position #%2.")
                          .arg(QString::fromStdString(action.affectedSong.title))
                          .arg(restorePos);
        }
    } else if (action.operationType == UNDO_EDIT) {
        Node *existing = playlist.searchById(action.songId);
        if (existing == nullptr) {
            QMessageBox::warning(this, "Undo Unavailable",
                                 "This song could not be found in the playlist.");
            return;
        }

        std::string currentPath = existing->data.filePath;
        if (playlist.updateSong(action.songId,
                                action.previousSong.title,
                                action.previousSong.artist,
                                action.previousSong.filePath,
                                action.previousSong.durationMs)) {
            requestQueue.syncSongTitleBySongId(action.songId, action.previousSong.title);
            if (action.songId == playingSongId && currentPath != action.previousSong.filePath) {
                bool wasPlaying = audioPlayer->isPlaying();
                stopPlaybackUi();
                if (wasPlaying && !action.previousSong.filePath.empty()) {
                    playSongNode(playlist.searchById(action.songId));
                }
            }
            reversed = true;
            message = QString("Restored previous details for \"%1\".")
                          .arg(QString::fromStdString(action.previousSong.title));
        }
    }

    if (reversed) {
        undoStack.pop();
        refreshPlaylistTable();
        refreshRequestsTable();
        updateUndoButtonState();
        ui->statusbar->showMessage(message, 4500);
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

    Node *targetNode = playlist.searchById(idItem->text().toInt());
    playSongNode(targetNode);
}

// ============================================================================
// Audio Playback, Repeat-All (CircularLinkedList), Progress & Volume
// ============================================================================

bool MainWindow::playSongNode(Node *songNode)
{
    if (songNode == nullptr) {
        ui->statusbar->showMessage("Select a song to play.", 3000);
        return false;
    }

    playlist.setCurrentById(songNode->data.id);
    circularList.setCurrentById(songNode->data.id);
    ui->albumArtLabel->setPixmap(QIcon(":/icons/album-art.svg").pixmap(QSize(56, 56)));

    bool started = audioPlayer->loadAndPlay(QString::fromStdString(songNode->data.filePath));
    if (started) {
        playingSongId = songNode->data.id;
        ui->progressSlider->blockSignals(true);
        ui->progressSlider->setValue(0);
        ui->progressSlider->blockSignals(false);
        ui->elapsedTimeLabel->setText("00:00");
        ui->totalTimeLabel->setText(formatDurationMs(songNode->data.durationMs));

        recordPlaybackHistory(songNode->data);
        refreshPlaylistTable();
        ui->statusbar->showMessage(
            QString("Playing: %1 — %2")
                .arg(QString::fromStdString(songNode->data.title))
                .arg(QString::fromStdString(songNode->data.artist)),
            4000);
        return true;
    } else {
        stopPlaybackUi();
        refreshPlaylistTable();
        return false;
    }
}

void MainWindow::stopPlaybackUi()
{
    audioPlayer->stop();
    playingSongId = -1;
    isUserSeeking = false;

    ui->progressSlider->blockSignals(true);
    ui->progressSlider->setRange(0, 0);
    ui->progressSlider->setValue(0);
    ui->progressSlider->blockSignals(false);

    ui->elapsedTimeLabel->setText("00:00");
    ui->playPauseButton->setIcon(QIcon(":/icons/play.svg"));
    ui->playPauseButton->setToolTip("Play");
    ui->albumArtLabel->setPixmap(QIcon(":/icons/album-art.svg").pixmap(QSize(56, 56)));
    updateNowPlayingSection();
}

void MainWindow::handlePlayPause()
{
    if (playlist.isEmpty()) {
        QMessageBox::information(this, "Empty Playlist",
                                 "Add songs to your playlist before playing.");
        return;
    }

    int selectedId = getSelectedTableId(ui->playlistTableWidget);

    if (audioPlayer->isPlaying()) {
        if (selectedId != -1 && selectedId != playingSongId) {
            playSongNode(playlist.searchById(selectedId));
            return;
        }
        audioPlayer->pause();
        ui->statusbar->showMessage("Paused.", 2500);
        return;
    }

    if (audioPlayer->isPaused()) {
        if (selectedId != -1 && selectedId != playingSongId) {
            playSongNode(playlist.searchById(selectedId));
            return;
        }
        if (playingSongId != -1 && playlist.searchById(playingSongId) != nullptr) {
            audioPlayer->play();
            ui->statusbar->showMessage("Resumed.", 2500);
            return;
        }
    }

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
    stopPlaybackUi();
    ui->statusbar->showMessage("Stopped.", 2500);
}

void MainWindow::handleNextSong()
{
    if (playlist.isEmpty()) {
        ui->statusbar->showMessage("Your playlist is empty.", 2500);
        return;
    }

    if (repeatAllEnabled) {
        if (playingSongId != -1) {
            circularList.setCurrentById(playingSongId);
        } else if (playlist.getCurrent() != nullptr) {
            circularList.setCurrentById(playlist.getCurrent()->data.id);
        }

        CircularNode *nextCirc = circularList.advanceToNext();
        if (nextCirc == nullptr) {
            return;
        }

        Node *nextSong = playlist.searchById(nextCirc->songId);
        if (nextSong != nullptr) {
            playSongNode(nextSong);
        }
        return;
    }

    if (playingSongId != -1) {
        playlist.setCurrentById(playingSongId);
    }

    Node *nextNode = playlist.getNextSong();
    if (nextNode == nullptr) {
        ui->statusbar->showMessage("Reached the last song.", 2500);
        return;
    }

    circularList.setCurrentById(nextNode->data.id);
    playSongNode(nextNode);
}

void MainWindow::handlePreviousSong()
{
    if (playlist.isEmpty()) {
        ui->statusbar->showMessage("Your playlist is empty.", 2500);
        return;
    }

    if (playingSongId != -1) {
        playlist.setCurrentById(playingSongId);
    }

    Node *prevNode = playlist.getPreviousSong();
    if (prevNode == nullptr) {
        ui->statusbar->showMessage("Already at the first song.", 2500);
        return;
    }

    circularList.setCurrentById(prevNode->data.id);
    playSongNode(prevNode);
}

// Bottom Repeat icon button controls CircularLinkedList Repeat-All mode
void MainWindow::handleRepeatToggled(bool enabled)
{
    repeatAllEnabled = enabled;

    if (enabled) {
        ui->repeatButton->setToolTip("Repeat-All: ON");
        ui->statusbar->showMessage("Repeat-All enabled.", 3000);
    } else {
        ui->repeatButton->setToolTip("Repeat-All: OFF");
        ui->statusbar->showMessage("Repeat-All disabled.", 3000);
    }

    if (playingSongId != -1) {
        circularList.setCurrentById(playingSongId);
    } else if (playlist.getCurrent() != nullptr) {
        circularList.setCurrentById(playlist.getCurrent()->data.id);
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
    audioPlayer->setMuted(!audioPlayer->isMuted());
    updateVolumeIcon();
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
    if (playing) {
        ui->playPauseButton->setIcon(QIcon(":/icons/pause.svg"));
        ui->playPauseButton->setToolTip("Pause");
    } else {
        ui->playPauseButton->setIcon(QIcon(":/icons/play.svg"));
        ui->playPauseButton->setToolTip("Play");
    }
}

void MainWindow::handleTrackFinished()
{
    if (repeatAllEnabled) {
        if (circularList.isEmpty()) {
            stopPlaybackUi();
            return;
        }
        if (playingSongId != -1) {
            circularList.setCurrentById(playingSongId);
        }

        CircularNode *nextCirc = circularList.advanceToNext();
        if (nextCirc != nullptr) {
            playSongNode(playlist.searchById(nextCirc->songId));
        } else {
            stopPlaybackUi();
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
        stopPlaybackUi();
        ui->statusbar->showMessage("Finished playing playlist.", 3500);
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
        ui->albumArtLabel->setPixmap(QIcon(":/icons/album-art.svg").pixmap(QSize(56, 56)));
    }

    if (playingSongId != -1) {
        Node *node = playlist.searchById(playingSongId);
        if (node != nullptr) {
            bool changed = false;
            std::string updatedTitle = node->data.title;
            std::string updatedArtist = node->data.artist;

            QString baseName = QFileInfo(QString::fromStdString(node->data.filePath)).completeBaseName();
            if (!title.isEmpty() && QString::fromStdString(node->data.title) == baseName) {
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
            }
        }
    }
}

void MainWindow::handleAudioError(const QString &message)
{
    stopPlaybackUi();
    ui->statusbar->showMessage(message, 5000);
    QMessageBox::warning(this, "Playback Error", message);
}

// ============================================================================
// Silent Background Metadata Probing for Multi-File Imports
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
// Song Requests Page (Singly Linked List — FIFO)
// ============================================================================

void MainWindow::refreshRequestsTable()
{
    ui->requestsTableWidget->setRowCount(0);

    QString query = ui->requestSearchEdit->text().trimmed();
    RequestNode *temp = requestQueue.getHead();
    int queuePos = 1;

    while (temp != nullptr) {
        Node *songNode = playlist.searchById(temp->data.songId);
        QString titleText = QString::fromStdString(temp->data.songTitle);
        QString artistText = "Unknown Artist";
        if (songNode != nullptr) {
            titleText = QString::fromStdString(songNode->data.title);
            artistText = QString::fromStdString(songNode->data.artist);
        }

        QString reqIdText = QString::number(temp->data.requestId);
        QString requesterText = QString::fromStdString(temp->data.requesterName);

        bool matchesSearch = query.isEmpty()
            || reqIdText.contains(query, Qt::CaseInsensitive)
            || titleText.contains(query, Qt::CaseInsensitive)
            || artistText.contains(query, Qt::CaseInsensitive)
            || requesterText.contains(query, Qt::CaseInsensitive);

        if (matchesSearch) {
            int row = ui->requestsTableWidget->rowCount();
            ui->requestsTableWidget->insertRow(row);
            ui->requestsTableWidget->setItem(row, 0, new QTableWidgetItem(reqIdText));
            ui->requestsTableWidget->setItem(row, 1, new QTableWidgetItem(titleText));
            ui->requestsTableWidget->setItem(row, 2, new QTableWidgetItem(artistText));
            ui->requestsTableWidget->setItem(row, 3, new QTableWidgetItem(requesterText));
            ui->requestsTableWidget->setItem(row, 4, new QTableWidgetItem("#" + QString::number(queuePos)));
        }

        temp = temp->next;
        queuePos++;
    }

    int totalPending = requestQueue.getSize();
    if (totalPending == 1) {
        ui->requestsCountBadge->setText("1 Pending Request");
    } else {
        ui->requestsCountBadge->setText(QString("%1 Pending Requests").arg(totalPending));
    }

    if (requestQueue.isEmpty()) {
        ui->requestsEmptyTitleLabel->setText("No song requests yet");
        ui->requestsEmptyDescLabel->setText("Click Add Request to pick a song from your playlist.");
    } else if (ui->requestsTableWidget->rowCount() == 0) {
        ui->requestsEmptyTitleLabel->setText("No matching requests found");
        ui->requestsEmptyDescLabel->setText(QString("No requests matched \"%1\".").arg(query));
    }

    updateEmptyState(ui->requestsTableWidget, ui->requestsEmptyStateFrame);
}

bool MainWindow::openRequestDialog(const QString &dialogTitle, int displayRequestId,
                                   int &songIdOut, std::string &songTitleOut,
                                   std::string &requesterNameOut)
{
    if (playlist.isEmpty()) {
        QMessageBox::information(this, "Playlist is Empty",
                                 "Add at least one song to My Playlist before creating a request.");
        return false;
    }

    QDialog dialog(this);
    dialog.setWindowTitle(dialogTitle);
    dialog.setMinimumWidth(460);
    dialog.setStyleSheet(styleSheet());

    QVBoxLayout *mainLayout = new QVBoxLayout(&dialog);
    mainLayout->setSpacing(14);
    mainLayout->setContentsMargins(22, 20, 22, 20);

    QLabel *reqIdBadge = new QLabel(QString("Request ID: #%1").arg(displayRequestId), &dialog);
    reqIdBadge->setProperty("badge", "lavender");
    mainLayout->addWidget(reqIdBadge);

    QFormLayout *formLayout = new QFormLayout();
    formLayout->setSpacing(10);

    QComboBox *songCombo = new QComboBox(&dialog);
    songCombo->setEditable(true);
    songCombo->setInsertPolicy(QComboBox::NoInsert);
    songCombo->lineEdit()->setPlaceholderText("Search or pick a song from your playlist...");

    int preselectIndex = 0;
    int idxCounter = 0;
    Node *temp = playlist.getHead();
    while (temp != nullptr) {
        QString itemText = QString("[ID %1] %2 — %3")
                               .arg(temp->data.id)
                               .arg(QString::fromStdString(temp->data.title))
                               .arg(QString::fromStdString(temp->data.artist));
        songCombo->addItem(itemText, temp->data.id);
        if (songIdOut > 0 && temp->data.id == songIdOut) {
            preselectIndex = idxCounter;
        }
        temp = temp->next;
        idxCounter++;
    }

    if (songCombo->completer() != nullptr) {
        songCombo->completer()->setFilterMode(Qt::MatchContains);
        songCombo->completer()->setCaseSensitivity(Qt::CaseInsensitive);
    }
    songCombo->setCurrentIndex(preselectIndex);

    QLineEdit *requesterEdit = new QLineEdit(QString::fromStdString(requesterNameOut), &dialog);
    requesterEdit->setPlaceholderText("Enter requester's name");

    formLayout->addRow("Select Song:", songCombo);
    formLayout->addRow("Requester:", requesterEdit);
    mainLayout->addLayout(formLayout);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttonBox->button(QDialogButtonBox::Ok)->setText("Save Request");
    buttonBox->button(QDialogButtonBox::Ok)->setProperty("variant", "primary");
    mainLayout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, [&dialog, songCombo, requesterEdit]() {
        int idx = songCombo->currentIndex();
        if (idx < 0 || songCombo->itemText(idx) != songCombo->currentText()) {
            int exactIdx = songCombo->findText(songCombo->currentText(), Qt::MatchFixedString);
            if (exactIdx >= 0) {
                songCombo->setCurrentIndex(exactIdx);
            } else {
                QMessageBox::warning(&dialog, "Invalid Song",
                                     "Please pick a song from the playlist dropdown.");
                return;
            }
        }
        if (requesterEdit->text().trimmed().isEmpty()) {
            QMessageBox::warning(&dialog, "Missing Name", "Please enter the requester's name.");
            requesterEdit->setFocus();
            return;
        }
        dialog.accept();
    });

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    int chosenId = songCombo->itemData(songCombo->currentIndex()).toInt();
    Node *chosenSong = playlist.searchById(chosenId);
    if (chosenSong == nullptr) {
        return false;
    }

    songIdOut = chosenSong->data.id;
    songTitleOut = chosenSong->data.title;
    requesterNameOut = requesterEdit->text().trimmed().toStdString();
    return true;
}

void MainWindow::handleAddRequest()
{
    int reqId = requestQueue.getNextAvailableRequestId();
    int songId = 0;
    std::string songTitle = "";
    std::string requester = "";

    if (!openRequestDialog("Add Song Request", reqId, songId, songTitle, requester)) {
        return;
    }

    if (requestQueue.addRequest(Request(reqId, songId, songTitle, requester))) {
        refreshRequestsTable();
        ui->statusbar->showMessage(
            QString("Added request #%1 for \"%2\".").arg(reqId).arg(QString::fromStdString(songTitle)),
            4000);
    }
}

void MainWindow::handleEditRequest()
{
    int reqId = getSelectedTableId(ui->requestsTableWidget);
    if (reqId == -1) {
        QMessageBox::information(this, "No Request Selected", "Please select a request to edit.");
        return;
    }

    RequestNode *existing = requestQueue.searchRequestById(reqId);
    if (existing == nullptr) {
        return;
    }

    int songId = existing->data.songId;
    std::string songTitle = existing->data.songTitle;
    std::string requester = existing->data.requesterName;

    if (!openRequestDialog("Edit Song Request", reqId, songId, songTitle, requester)) {
        return;
    }

    if (requestQueue.updateRequest(reqId, songId, songTitle, requester)) {
        refreshRequestsTable();
        ui->statusbar->showMessage(QString("Updated request #%1.").arg(reqId), 3500);
    }
}

void MainWindow::handleDeleteRequest()
{
    int reqId = getSelectedTableId(ui->requestsTableWidget);
    if (reqId == -1) {
        QMessageBox::information(this, "No Request Selected", "Please select a request to delete.");
        return;
    }

    RequestNode *existing = requestQueue.searchRequestById(reqId);
    if (existing == nullptr) {
        return;
    }

    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "Delete Request",
        QString("Remove request #%1 (\"%2\")?")
            .arg(reqId)
            .arg(QString::fromStdString(existing->data.songTitle)),
        QMessageBox::Yes | QMessageBox::No);

    if (reply != QMessageBox::Yes) {
        return;
    }

    if (requestQueue.deleteRequestById(reqId)) {
        refreshRequestsTable();
        ui->statusbar->showMessage(QString("Deleted request #%1.").arg(reqId), 3500);
    }
}

void MainWindow::handleSearchRequest()
{
    refreshRequestsTable();
}

void MainWindow::handleRequestSearchChanged(const QString &/*text*/)
{
    refreshRequestsTable();
}

void MainWindow::handleProcessFirstRequest()
{
    if (requestQueue.isEmpty()) {
        QMessageBox::information(this, "No Pending Requests",
                                 "There are no song requests waiting to be played.");
        return;
    }

    RequestNode *firstNode = requestQueue.getHead();
    Node *songNode = playlist.searchById(firstNode->data.songId);

    if (songNode == nullptr) {
        Request orphaned;
        requestQueue.processFirstRequest(orphaned);
        refreshRequestsTable();
        QMessageBox::warning(this, "Song Not Found",
                             "The requested song is no longer in your playlist. Request removed.");
        return;
    }

    if (playSongNode(songNode)) {
        Request processed;
        requestQueue.processFirstRequest(processed);
        refreshRequestsTable();
        ui->statusbar->showMessage(
            QString("Playing requested song: \"%1\" (requested by %2).")
                .arg(QString::fromStdString(songNode->data.title))
                .arg(QString::fromStdString(processed.requesterName)),
            4500);
    }
}

// ============================================================================
// Playback History Page (History Stack — LIFO)
// ============================================================================

void MainWindow::recordPlaybackHistory(const Song &song)
{
    QDateTime now = QDateTime::currentDateTime();
    HistoryRecord record(
        song.id,
        song.title,
        song.artist,
        song.durationMs,
        now.toString("yyyy-MM-dd").toStdString(),
        now.toString("hh:mm:ss AP").toStdString());

    historyStack.push(record);
    refreshHistoryTable();
}

void MainWindow::refreshHistoryTable()
{
    ui->historyTableWidget->setRowCount(0);

    HistoryNode *temp = historyStack.getTop();
    while (temp != nullptr) {
        int row = ui->historyTableWidget->rowCount();
        ui->historyTableWidget->insertRow(row);
        ui->historyTableWidget->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(temp->data.songTitle)));
        ui->historyTableWidget->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(temp->data.artistName)));
        ui->historyTableWidget->setItem(row, 2, new QTableWidgetItem(formatDurationMs(temp->data.durationMs)));
        ui->historyTableWidget->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(temp->data.playedDate)));
        ui->historyTableWidget->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(temp->data.playedTime)));
        temp = temp->next;
    }

    int count = historyStack.getSize();
    if (count == 1) {
        ui->historyCountBadge->setText("1 Record");
    } else {
        ui->historyCountBadge->setText(QString("%1 Records").arg(count));
    }

    ui->clearHistoryButton->setEnabled(!historyStack.isEmpty());
    updateEmptyState(ui->historyTableWidget, ui->historyEmptyStateFrame);
}

void MainWindow::handleClearHistory()
{
    if (historyStack.isEmpty()) {
        return;
    }

    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "Clear History",
        QString("Clear all %1 playback history record(s)?").arg(historyStack.getSize()),
        QMessageBox::Yes | QMessageBox::No);

    if (reply != QMessageBox::Yes) {
        return;
    }

    historyStack.clear();
    refreshHistoryTable();
    ui->statusbar->showMessage("Playback history cleared.", 3500);
}

// ============================================================================
// Automatic Session Playlist Persistence (FileManager)
// ============================================================================

QString MainWindow::getSessionPlaylistPath() const
{
    QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir dir;
    dir.mkpath(baseDir);
    return baseDir + "/saved_playlist.mfl";
}

void MainWindow::restoreSavedPlaylist()
{
    QString sessionPath = getSessionPlaylistPath();
    if (!QFileInfo::exists(sessionPath)) {
        return;
    }

    if (fileManager.loadPlaylist(sessionPath.toStdString(), playlist)) {
        circularList.clear();
        Node *temp = playlist.getHead();
        while (temp != nullptr) {
            circularList.insertAtPosition(temp->data.id, circularList.getSize() + 1);
            temp = temp->next;
        }
        if (playlist.getCurrent() != nullptr) {
            circularList.setCurrentById(playlist.getCurrent()->data.id);
        }

        if (!playlist.isEmpty()) {
            ui->statusbar->showMessage(
                QString("Restored %1 song(s) from your last session.").arg(playlist.getSize()),
                4500);
        }
    }
}
