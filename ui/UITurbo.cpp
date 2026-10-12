#include "UITurbo.h"
#include "ui.h"
#include "utils/utils.h"

#include <cstring>
#include <mutex>
#include <vector>

#define Uses_TKeys
#define Uses_TApplication
#define Uses_TEvent
#define Uses_TRect
#define Uses_TMenuBar
#define Uses_TSubMenu
#define Uses_TMenuItem
#define Uses_TStatusLine
#define Uses_TStatusItem
#define Uses_TStatusDef
#define Uses_TDeskTop
#define Uses_TDrawBuffer
#define Uses_TColorAttr
#include <tvision/tv.h>

const int cmPlayPause = 100;
const int cmNextSong = 101;
const int cmShuffle = 111;
const int cmBand = 112;
const int cmAlbum = 113;
const int cmYear = 114;

const int cmUpdatePlayMode = 130;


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

class StatusView : public TView {
    public:
        StatusView(TRect& r);
        void draw();
        void updateIsPlaying(bool isPlaying) {
            playing = isPlaying;
            update();
        }
    private:
        bool playing;
        char modeStrBuffer[40];
        void update();
};


StatusView::StatusView(TRect& r) : TView(r) {
    std::strcpy(modeStrBuffer, "");
}

void StatusView::draw() {
    TDrawBuffer buf;
    TColorAttr c = getColor(2);

    buf.moveChar(0, ' ', c, (short)size.x);
    buf.moveStr(0, modeStrBuffer, c);
    writeLine(0, 0, (short)size.x, 1, buf);
}

void StatusView::update() {
    std::string modeStr = playing ? "play" : "pause";
    std::strncpy(modeStrBuffer, modeStr.c_str(), 39);
    drawView();
}



class UIApplication : public TApplication
{
    std::shared_ptr<AudioController::API> api;

public:

    UIApplication(std::shared_ptr<AudioController::API> api);

    virtual void handleEvent( TEvent& event );
    virtual void idle();
    static TMenuBar *initMenuBar( TRect );
    static TStatusLine *initStatusLine( TRect );
    StatusView* sv;
};

UIApplication::UIApplication(std::shared_ptr<AudioController::API> api) :
    TProgInit( &UIApplication::initStatusLine,
               &UIApplication::initMenuBar,
               &UIApplication::initDeskTop
             ),
    api(api)
{
    auto r = getExtent();
    auto w = r.b.x - r.a.x;
    r.a.x += (w - 40) /2;  // TODO: make safe for small windows
    r.b.x = r.a.x + 20;
    auto h = r.b.y - r.a.y;
    r.a.y += h/2;
    r.b.y = r.a.y + 1;
    sv = new StatusView(r);
    sv->growMode = gfGrowLoX | gfGrowHiX;
    sv->updateIsPlaying(api->get_status().isPlaying);
    insert(sv);
}

/**
 * This function is called whenever the TurboVision system has spare time.
 * We use it to process any incoming messages from elsewhere in this app.
 */
void UIApplication::idle() {
    // Process whatever pending updates we have received from the rest of the app
    auto updates = get_pending_updates();
    for (auto update: updates) {
        update->process(this);
    }
}


/**
 * This function is called whenever
 */
void UIApplication::handleEvent( TEvent& event )
{
    TApplication::handleEvent( event );
    if( event.what == evCommand )
        {
        switch( event.message.command )
            {
            case cmPlayPause:
                // Dispatch the request via the audio api.  (Our UI will get updated if/when this takes effect)
                api->toggle_play_pause();
                break;

            case cmNextSong:
                //api.next_song();
                break;

            case cmShuffle:
            case cmBand:
            case cmAlbum:
            case cmYear:
                //api.change_mode(std::to_string(event.message.command));
                break;

            default:
                break;
            }
        }
}


TMenuBar *UIApplication::initMenuBar( TRect r )
{

    r.b.y = r.a.y+1;

    return new TMenuBar( r,
      *new TSubMenu("~S~ystem", kbAltS) +
        *new TMenuItem("E~x~it", cmQuit, cmQuit, hcNoContext, "Alt-X") +
      *new TSubMenu("~P~layback", kbAltP) +
        *new TMenuItem("~P~lay/Pause", cmPlayPause, cmPlayPause, hcNoContext, "") +
        *new TMenuItem("~N~ext Song", cmNextSong, cmNextSong, hcNoContext, "") +
      *new TSubMenu("~M~ode", kbAltP) +
        *new TMenuItem("~S~huffle", cmShuffle, cmShuffle, hcNoContext, "") +
        *new TMenuItem("~B~and", cmBand, cmBand, hcNoContext, "") +
        *new TMenuItem("~A~lbum", cmAlbum, cmAlbum, hcNoContext, "") +
        *new TMenuItem("~Y~ear", cmYear, cmYear, hcNoContext, "")
    );
}

TStatusLine *UIApplication::initStatusLine( TRect r )
{
    r.a.y = r.b.y-1;
    TStatusItem* latestUpdateDisplay = new TStatusItem("<no updates yet>", 0, 0);

    return new TStatusLine( r,
        *new TStatusDef( 0, 0xFFFF ) +
            *new TStatusItem( "~Alt-X~ Exit", kbAltX, cmQuit )
            );
}

void do_ui_main(std::shared_ptr<AudioController::API> api) {
    UIApplication helloWorld(api);
    helloWorld.run();

    /*
     * At this point, our main loop has exited, and we will tell the rest of the app that it should exit as well.
     * The TurboVision loop might have ended on its own, or due to an external request.
     * In the former case, we MUST notify the rest of the app.
     * In the latter case, the rest of the app knows it is closing, but there is no harm is sending the request anyhow.
     */
    global_quit();
}


class PlayModeProcessor : public MessageProcessor {
        bool isPlaying;
    public:
        PlayModeProcessor(bool isPlaying): isPlaying(isPlaying) {}
        void process(UIApplication* app) {
            app->sv->updateIsPlaying(isPlaying);
        }
};

void update_play_mode(bool isPlaying) {
    std::lock_guard lock{updateMutex};
    pendingUpdates.push_back(std::make_shared<PlayModeProcessor>(isPlaying));
}

class ExitProcessor : public MessageProcessor {
    public:
        void process(UIApplication* app) {
            message(app, evBroadcast, cmQuit, app);
        }
};

void end_ui_main() {
    std::lock_guard lock{updateMutex};
    pendingUpdates.push_back(std::make_shared<ExitProcessor>());
}
