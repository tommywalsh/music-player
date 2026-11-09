#include "UITurbo.h"
#include "Commands.h"
#include "Window.h"
#include "Explorer.h"

#include <cstring>
#include <cassert>
#include <mutex>
#include <vector>

#define Uses_TApplication
#define Uses_TColorAttr
#define Uses_TDeskTop
#define Uses_TEvent
#define Uses_TMenuBar
#define Uses_TMenuItem
#define Uses_TRect
#define Uses_TStatusDef
#define Uses_TStatusItem
#define Uses_TStatusLine
#define Uses_TSubMenu
#include <tvision/tv.h>


class UIApplication;

/**
 * Pure virtual class for defining a message processor that will run in the TurboVision main loop.
 *
 * Each type of message will define a subclass of this type, and fill in processing details.
 */
class MessageProcessor {
    public:
        virtual void process(UIApplication* app) = 0;
};

/*
 * We keep all pending message processors in a list. List usage is protected by a mutex.
 * The TV main loop will periodically run these processors (and empty the list). If an update is added to the list
 * after the main TV loop ends, then that update will never happen (and that's okay)
 */
namespace {
    std::vector<std::shared_ptr<MessageProcessor>> pendingUpdates;
    std::mutex updateMutex;
}

// This function returns the list of pending updates (and empties the original list)
std::vector<std::shared_ptr<MessageProcessor>> get_pending_updates() {
    std::vector<std::shared_ptr<MessageProcessor>> updates;

    // Only do any work if the mutex is free. Otherwise, we'll do the work later
    if (updateMutex.try_lock()) {
        // Swap out whatever is in the pendingUpdates list
        std::unique_lock lock{updateMutex, std::adopt_lock};
        updates.swap(pendingUpdates);
    }
    return updates;
}



class UIApplication : public TApplication
{
    std::shared_ptr<AudioController::API> api;
    std::shared_ptr<MusicCollection> collection;
    ControlWindow* controlWindow;
    SongInfo currentSong;
    ProviderMode currentMode;

    void openExplorerWindow();

public:

    UIApplication(std::shared_ptr<AudioController::API> api, std::shared_ptr<MusicCollection> collection);

    virtual void handleEvent( TEvent& event );
    virtual void idle();
    static TMenuBar* initMenuBar(TRect);
    static TDeskTop* initDeskTop(TRect);
    static TStatusLine* initStatusLine(TRect);

    void updateIsPlaying(bool isPlaying) {
        controlWindow->onIsPlayingChange(isPlaying);
    }

    void updateSong(const SongInfo& songInfo) {
        currentSong = songInfo;
        controlWindow->onSongChange(songInfo);
    }

    void updateMode(ProviderMode mode) {
        currentMode = mode;
        controlWindow->onModeChange(mode);
    };
};

UIApplication::UIApplication(std::shared_ptr<AudioController::API> api, std::shared_ptr<MusicCollection> collection) :
    TProgInit( &UIApplication::initStatusLine,
               &UIApplication::initMenuBar,
               &UIApplication::initDeskTop
             ),
    api(api),
    collection(collection)
{
    auto r = getExtent();
    r.b.y -= 2;
    controlWindow = new ControlWindow(r, api, collection);
    controlWindow->options |= ofTileable;

    currentMode.lockType = FULL;
    currentMode.strategy = SHUFFLE;

    deskTop->insert(controlWindow);
}

/**
 * This function is called whenever the TurboVision system has spare time.
 * We use it to process any incoming messages from elsewhere in this app.
 */
void UIApplication::idle() {
    // Process whatever pending updates we have received from the rest of the app
    auto updates = get_pending_updates();
    for (auto updateItem: updates) {
        updateItem->process(this);
    }
}


void UIApplication::openExplorerWindow() {
    TRect r = deskTop->getExtent();
    TView *p = validView(new Explorer(r, collection));
    p->options |= ofTileable;
    deskTop->insert(p);
    deskTop->tile(r);

}


/**
 * This function is where we react to most user requests.
 * The indidual UI widget will process the user action, and figure out what the user wants,
 * then it will generate a command that represents the desired action, and sends that command here.
 * Here is where we actually do the desired action (or, more likely, ask another component to do it)
 */
void UIApplication::handleEvent( TEvent& event )
{
    TApplication::handleEvent( event );
    if( event.what == evCommand )
        {
        switch( event.message.command )
            {
            case cmPlayPause:
                api->toggle_play_pause();
                break;

            case cmNextSong:
                api->next_song();
                break;

            case cmRestartSong:
                api->restart_current_song();
                break;

            case cmRestartSelection:
                api->restart_selection();
                break;

            case cmSongPlayRequest:
                api->play_song(event.message.infoLong);
                break;

            case cmAlbumPlayRequest:
                api->play_album(event.message.infoLong);
                break;

            case cmBandPlayRequest:
                api->play_band(event.message.infoLong);
                break;

            case cmYearPlayRequest:
                api->play_year(event.message.infoLong);
                break;

            case cmLocationPlayRequest:
                api->play_location(event.message.infoLong);
                break;

            case cmFullShuffleRequest:
                api->play_full_shuffle();
                break;

            case cmDoubleShotRequest:
                api->enter_double_shot();
                break;

            case cmBlockPartyRequest:
                api->enter_block_party();
                break;

            case cmToggleSongLock:
                api->toggle_song_lock();
                break;

            case cmToggleAlbumLock:
                api->toggle_album_lock();
                break;

            case cmToggleBandLock:
                api->toggle_band_lock();
                break;

            case cmToggleYearLock:
                api->toggle_year_lock();
                break;

            case cmToggleLocationLock:
                api->toggle_location_lock();
                break;

            case cmExplore:
                openExplorerWindow();
                break;

            case cmShuffleSequential:
                if (currentMode.canChangeStrategy) {
                    api->toggle_selection_strategy();
                }
                break;

            default:
                break;
            }
        }
}


TMenuBar* UIApplication::initMenuBar(TRect r)
{

    r.b.y = r.a.y+1;

    return new TMenuBar(r,
      *new TSubMenu("~S~ystem", kbAltS) +
        *new TMenuItem("E~x~it", cmQuit, cmQuit, hcNoContext, "Alt-X") +
      *new TSubMenu("~P~layback", kbAltP) +
        *new TMenuItem("~P~lay/Pause", cmPlayPause, cmPlayPause, hcNoContext, "") +
        *new TMenuItem("~N~ext Song", cmNextSong, cmNextSong, hcNoContext, "") +
      *new TSubMenu("~M~usic", kbAltP) +
        *new TMenuItem("E~x~plore", cmExplore, cmExplore, hcNoContext, "") +
        *new TMenuItem("~D~ouble Shot", cmDoubleShotRequest, cmDoubleShotRequest, hcNoContext, "") +
        *new TMenuItem("~B~lock Party", cmBlockPartyRequest, cmBlockPartyRequest, hcNoContext, "")
    );
}

TDeskTop* UIApplication::initDeskTop(TRect r) {
    r.a.y++;
    r.b.y--;
    auto dt = new TDeskTop(r);
    return dt;
}

TStatusLine* UIApplication::initStatusLine(TRect r)
{
    r.a.y = r.b.y-1;
    TStatusItem* latestUpdateDisplay = new TStatusItem("<no updates yet>", 0, 0);

    return new TStatusLine( r,
        *new TStatusDef( 0, 0xFFFF ) +
            *new TStatusItem( "~Alt-X~ Exit", kbAltX, cmQuit )
            );
}

void do_ui_main(std::shared_ptr<AudioController::API> api, std::shared_ptr<MusicCollection> collection) {
    UIApplication app(api, collection);
    app.run();

    /*
     * At this point, our main loop has exited, and we will tell the rest of the app that it should exit as well.
     * The TurboVision loop might have ended on its own, or due to an external request.
     * In the former case, we MUST notify the rest of the app.
     * In the latter case, the rest of the app knows it is closing, but there is no harm is sending the request anyhow.
     */
    global_quit();
}


class PlayStateProcessor : public MessageProcessor {
        bool isPlaying;
    public:
        PlayStateProcessor(bool isPlaying): isPlaying(isPlaying) {}
        void process(UIApplication* app) {
            app->updateIsPlaying(isPlaying);
        }
};

void update_play_state(bool isPlaying) {
    std::lock_guard lock{updateMutex};
    pendingUpdates.push_back(std::make_shared<PlayStateProcessor>(isPlaying));
}

class NewSongProcessor : public MessageProcessor {
        SongInfo songInfo;
    public:
        NewSongProcessor(const SongInfo& info): songInfo(info) {}
        void process(UIApplication* app) {
            app->updateSong(songInfo);
        }
};

void update_current_song(const SongInfo& song) {
    std::lock_guard lock{updateMutex};
    pendingUpdates.push_back(std::make_shared<NewSongProcessor>(song));
}

class ModeProcessor : public MessageProcessor {
        ProviderMode mode;
    public:
        ModeProcessor(ProviderMode mode) : mode(mode) {}
        void process(UIApplication* app) {
            app->updateMode(mode);
        }
};

void update_mode(const ProviderMode& mode) {
    std::lock_guard lock{updateMutex};
    pendingUpdates.push_back(std::make_shared<ModeProcessor>(mode));
}


class ExitProcessor : public MessageProcessor {
    public:
        void process(UIApplication* app) {
            app->endModal(cmQuit);
        }
};

void end_ui_main() {
    std::lock_guard lock{updateMutex};
    pendingUpdates.push_back(std::make_shared<ExitProcessor>());
}
