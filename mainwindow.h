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
class QTableWidget;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

/**
 * @brief Main desktop window for MusicFlow.
 *
 * Connects the simplified 3-page Spotify-inspired GUI (My Playlist, Song Requests,
 * Playback History) and persistent bottom playback bar to the four manual C++
 * Data Structures, Qt 6 Multimedia playback, and automatic session persistence.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    // Automatically saves the playlist when the application closes normally
    void closeEvent(QCloseEvent *event) override;

private slots:
    // Sidebar navigation
    void switchToPage(int pageIndex);

    // Playlist actions (Doubly Linked List + Undo Stack)
    void handleAddSongs();
    void handleEditSong();
    void handleDeleteSong();
    void handleUndo();
    void handlePlaylistSearchChanged(const QString &text);
    void handlePlaylistRowClicked(int row, int column);
    void handlePlaylistRowDoubleClicked(int row, int column);

    // Audio playback, Repeat-All (Circular Linked List), progress & volume
    void handlePlayPause();
    void handleStop();
    void handleNextSong();
    void handlePreviousSong();
    void handleRepeatToggled(bool enabled);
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

    // Song Requests actions (Singly Linked List — FIFO)
    void handleAddRequest();
    void handleEditRequest();
    void handleDeleteRequest();
    void handleSearchRequest();
    void handleRequestSearchChanged(const QString &text);
    void handleProcessFirstRequest();

    // Playback History action (History Stack — LIFO)
    void handleClearHistory();

private:
    enum PageIndex {
        PlaylistPage = 0,
        RequestsPage = 1,
        HistoryPage = 2
    };

    // UI setup helpers
    void loadStyleSheet();
    void setupIcons();
    void setupTables();
    void setupConnections();

    // Refresh & utility helpers
    void updateEmptyState(QTableWidget *table, QFrame *emptyStateFrame);
    void refreshPlaylistTable();
    void refreshRequestsTable();
    void refreshHistoryTable();
    void updateNowPlayingSection();
    void updateUndoButtonState();
    void updateVolumeIcon();
    QString formatDurationMs(long long durationMs) const;
    int getSelectedTableId(QTableWidget *table) const;

    // Playback & metadata helpers
    bool playSongNode(Node *songNode);
    void stopPlaybackUi();
    void startNextMetadataProbe();
    void recordPlaybackHistory(const Song &song);

    // Dialog & auto-save session helpers
    bool openRequestDialog(const QString &dialogTitle, int displayRequestId,
                           int &songIdOut, std::string &songTitleOut,
                           std::string &requesterNameOut);
    QString getSessionPlaylistPath() const;
    void restoreSavedPlaylist();

    Ui::MainWindow *ui;
    QButtonGroup *navButtonGroup;

    // Four core manually implemented Data Structures + FileManager (pure C++)
    DoublyLinkedList playlist;
    SinglyLinkedList requestQueue;
    CircularLinkedList circularList;
    HistoryStack historyStack;
    UndoStack undoStack;
    FileManager fileManager;

    // Qt 6 Multimedia playback & silent background metadata probe
    AudioPlayer *audioPlayer;
    QMediaPlayer *metadataProbePlayer;

    // Playback & state tracking (stored by stable song ID — no dangling Node* pointers)
    int playingSongId;
    int activeProbeSongId;
    int lastProbedSongId;
    bool isUserSeeking;
    bool repeatAllEnabled;
};

#endif // MAINWINDOW_H
