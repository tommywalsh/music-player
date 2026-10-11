#include "UITurbo.h"
#include "UIController.h"

#include <cstring>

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


class StatusView : public TView {
    public:
        StatusView(TRect& r);
        void draw();
        void update(const AudioStatus& status);
    private:
        char modeStrBuffer[40];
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

void StatusView::update(const AudioStatus& status) {
    std::string modeStr = status.isPlaying ? "play" : "pause";
    std::strncpy(modeStrBuffer, modeStr.c_str(), 39);
    drawView();
}

class UIApplication : public TApplication
{
    AudioControllerAPI& api;

public:

    UIApplication(AudioControllerAPI& api);

    virtual void handleEvent( TEvent& event );
    virtual void idle();
    static TMenuBar *initMenuBar( TRect );
    static TStatusLine *initStatusLine( TRect );

private:
    StatusView* sv;
};

UIApplication::UIApplication(AudioControllerAPI& api) :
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
    insert(sv);
}

void UIApplication::idle() {
    if (shouldUpdateUI.load()) {
        sv->update(api.get_status());
        shouldUpdateUI.store(false);
    }
}


void UIApplication::handleEvent( TEvent& event )
{
    TApplication::handleEvent( event );
    if( event.what == evCommand )
        {
        switch( event.message.command )
            {
            case cmPlayPause:
                api.toggle_play_pause();
                break;

            case cmNextSong:
                api.next_song();
                break;

            case cmShuffle:
            case cmBand:
            case cmAlbum:
            case cmYear:
                api.change_mode(std::to_string(event.message.command));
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


std::atomic<bool> shouldUpdateUI;

void do_ui_main(AudioControllerAPI& api)
{
    UIApplication helloWorld(api);
    helloWorld.run();
}
