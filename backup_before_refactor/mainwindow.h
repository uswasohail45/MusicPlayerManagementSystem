#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "AudioPlayer.h"
#include "CircularLinkedList.h"
#include "DoublyLinkedList.h"
#include "FileManager.h"
#include "HistoryStack.h"
#include "SinglyLinkedList.h"
#include "UndoStack.h"

#include <QCloseEvent>
#include <QImage>
#include <QMainWindow>
#include <QMediaPlayer>

class QButtonGroup;
class QFrame;
class QPixmap;
class QTableWidget;

// Forward declaration of the auto-generated UI class from mainwindow.ui.
QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

/**
 * @brief Main application window for MusicFlow.
 *
 * Phase 7 integrates Playback History (HistoryStack) and Playlist Undo
 * Operations (UndoStack) alongside DoublyLinkedList, SinglyLinkedList,
 * CircularLinkedList, and Qt 6 Multimedia real audio playback.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    // Automatically saves the current session when MusicFlow closes normally
    void closeEvent(QCloseEvent *event) override;

private slots:
    // Navigation & Phase 3 Playlist slots
    void switchToPage(int pageIndex);
    void handleImportAudio();
    void handleAddSong();
    void handleInsertAtFront();
    void handleInsertAtEnd();
    void handleInsertAfterSelected();
    void handleEditSong();
    void handleDeleteSong();
    void handlePlaylistSearchChanged(const QString &text);
    void handlePlaylistRowClicked(int row, int column);
    void handlePlaylistRowDoubleClicked(int row, int column);

    // Phase 4: Playback, progress, volume, metadata & error slots
    void handlePlayPause();
    void handleStop();
    void handleNextSong();
    void handlePreviousSong();
    void handleProgressSliderPressed();
    void handleProgressSliderMoved(int value);
    void handleProgressSliderReleased();
    void handleVolumeSliderChanged(int value);
    void handleToggleMute();
    void handleAudioPositionUpdated(qint64 positionMs);
    void handleAudioDurationUpdated(qint64 durationMs);
    void handlePlaybackStateUpdated(bool playing, bool paused);
    void handleTrackFinished();
    void handleAudioMetadataUpdated(const QString &title, const QString &artist,
                                    const QImage &artwork);
    void handleAudioError(const QString &message);
    void handleMetadataProbeStatusChanged(QMediaPlayer::MediaStatus status);
    void handleMetadataProbeError(QMediaPlayer::Error error, const QString &errorString);

    // Phase 5: Song Requests (Singly Linked List FIFO) slots
    void handleAddRequest();
    void handleEditRequest();
    void handleDeleteRequest();
    void handleSearchRequest();
    void handleRequestSearchChanged(const QString &text);
    void handleProcessFirstRequest();

    // Phase 6: Repeat-All (Circular Singly Linked List) slots
    void handleRepeatAllToggled(bool enabled);
    void handleBottomRepeatToggled(bool enabled);
    void handleRepeatOrderRowDoubleClicked(int row, int column);

    // Phase 7: Playback History & Undo (Linked Stacks) slots
    void handleUndo();
    void handleClearHistory();

    // Phase 8: File Handling (Save / Load Playlist) slots
    bool handleSavePlaylist();
    void handleLoadPlaylist();

    // Reserved UI preview slots
    void handleShufflePreviewToggled(bool enabled);
    void handleUnimplementedButtonClicked();

private:
    // Named indices matching the pages inside ui->pagesStackedWidget
    enum PageIndex {
        PlaylistPage = 0,
        RequestsPage = 1,
        RepeatAllPage = 2,
        HistoryPage = 3
    };

    // Modular GUI setup helpers
    void loadStyleSheet();
    void setupIcons();
    void setupNavigation();
    void setupTables();
    void setupAudio();
    void setupConnections();
    QPixmap loadSvgPixmap(const QString &resourcePath, int width, int height) const;
    void configureBaseTable(QTableWidget *table);

    // Navigation & visual state helpers
    void updateEmptyStateForTable(QTableWidget *table, QFrame *emptyStateFrame);
    void updateAllEmptyStates();
    void showUnimplementedNotice(const QString &featureName);

    // Playlist & playback helpers
    void refreshPlaylistTable();
    void updateNowPlayingSection();
    void updatePlayPauseButtonIcon(bool playing);
    void updateVolumeIcon();
    void resetAlbumArtworkPlaceholder();
    bool playSongNode(Node *songNode);
    void stopAndResetPlaybackUi();
    void startNextMetadataProbe();
    int getSelectedPlaylistSongId() const;
    QString formatDurationMs(long long durationMs) const;
    bool openSongDialog(const QString &dialogTitle, Song &songOut,
                        bool allowPositionChoice, int &chosenPositionOut);

    // Phase 5: Song Requests helpers
    void refreshRequestsTable();
    int getSelectedRequestId() const;
    bool openRequestDialog(const QString &dialogTitle, int displayRequestId,
                           int &songIdOut, std::string &songTitleOut,
                           std::string &requesterNameOut);

    // Phase 6: Repeat-All helpers
    void refreshRepeatAllPage();
    QString truncatePillText(const QString &text, int maxLen) const;

    // Phase 7: Playback History & Undo helpers
    void recordPlaybackHistory(const Song &song);
    void refreshHistoryTable();
    void updateUndoButtonsState();

    // Phase 8: File Handling & Automatic Session helpers
    QString getSessionDirectoryPath() const;
    void rebuildCircularListFromPlaylist();
    int countMissingAudioFiles() const;
    void saveCurrentSession();
    void restorePreviousSession();

    Ui::MainWindow *ui;
    QButtonGroup *navButtonGroup;

    // All four core manually implemented Data Structures + FileManager (pure C++)
    DoublyLinkedList playlist;
    SinglyLinkedList requestQueue;
    CircularLinkedList circularList;
    HistoryStack historyStack;
    UndoStack undoStack;
    FileManager fileManager;

    // Phase 4: Qt 6 Multimedia audio controller and silent metadata reader
    AudioPlayer *audioPlayer;
    QMediaPlayer *metadataProbePlayer;

    // Playback, Repeat-All, Undo, and Unsaved-Changes state
    int playingSongId;
    int activeProbeSongId;
    int lastProbedSongId;
    bool isUserSeeking;
    bool repeatAllEnabled;
    bool isPerformingUndo;
    bool hasUnsavedPlaylistChanges;
};

#endif // MAINWINDOW_H
