#include "UITurbo.h"
#include "ui.h"
#include "utils/utils.h"

#include <cstring>
#include <cassert>
#include <mutex>
#include <vector>

#define Uses_TApplication
#define Uses_TButton
#define Uses_TColorAttr
#define Uses_TDeskTop
#define Uses_TDialog
#define Uses_TDrawBuffer
#define Uses_TEvent
#define Uses_TKeys
#define Uses_TLabel
#define Uses_TMenuBar
#define Uses_TMenuItem
#define Uses_TRect
#define Uses_TStatusDef
#define Uses_TStatusItem
#define Uses_TStatusLine
#define Uses_TSubMenu
#define Uses_TWindow
#include <tvision/tv.h>

const int cmPlayPause = 100;
const int cmNextSong = 101;
const int cmFull = 111;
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

class PlayPauseButton : public TButton {
        bool isPlaying;
        constexpr static const char* playingString = "⏸";
        constexpr static const char* pausedString = "▶";
        static const char* displayString(bool isPlaying) { return isPlaying ? playingString : pausedString; }
    public:
        // TODO: init this with real shared data
        PlayPauseButton(const TRect& r, bool alreadyPlaying = false):
            TButton(r, displayString(alreadyPlaying), cmPlayPause, bfNormal),
            isPlaying(alreadyPlaying) {}

        void updateMode(bool currentlyPlaying) {
            isPlaying = currentlyPlaying;
            title = displayString(isPlaying);
            drawView();
        }
};

/*
 * Alas, C++ does not have a standard way to build a string out of repeated CHARACTERS (just repeated BYTES). This utility function handles repeating any string (including 1-character strings)
 */
std::string repeated_string(const std::string& strToRepeat, std::size_t count) {
    std::string result;
    for (auto i = 0; i < count; ++i) {
        result += strToRepeat;
    }
    return result;
}

class BufferBuilder {
        TDrawBuffer& buffer;
        TColorAttr style;
        int position = 0;
    public:
        BufferBuilder(TDrawBuffer& buffer): buffer(buffer) {}

        void setStyle(const TColorAttr& style) {
            this->style = style;
        }

        void addFullString(const std::string& strToAdd) {
            position += buffer.moveStr(position, strToAdd, style);
        }

        int getLength() {
            return position;
        }
};

class ToggleSwitch: public TView {
    private:
        std::string offText;
        std::string onText;
        bool on = false;
    public:
        bool isEnabled = true;
        ToggleSwitch(const TRect& r, const std::string& offText, const std::string& onText): TView(r), offText(offText), onText(onText) {
            // The incoming strings can have more than one BYTE. But, they must only contain one CHARACTER (i.e. it must fit in one text cell)
            assert(cstrlen(offText) == 1);
            assert(cstrlen(onText) == 1);
        }

        void draw() {
            const int normalTextPaletteIndex = 0x01;
            const int disabledTextPaletteIndex = 0x02;
            auto style = mapColor(isEnabled ? normalTextPaletteIndex : disabledTextPaletteIndex);

            // This is meant to look like a small knob that slides in a horizontal slot
            // offtext + space + button + slot + space + onText
            const int minLength = 1 + 1 + 1 + 2 + 1 + 1;
            auto extent = getExtent();
            auto availableWidth = extent.b.x - extent.a.x + 1;

            // Any extra available space will mean a bigger slot
            auto slotWidth = max(1, availableWidth - minLength + 1);
            auto slotString = repeated_string("─", slotWidth);

            TDrawBuffer buffer;
            BufferBuilder builder(buffer);
            builder.setStyle(style);
            builder.addFullString(offText);
            if (on) {
                builder.addFullString(" ");
                builder.addFullString(slotString);
                builder.addFullString("▣ ");
            } else {
                builder.addFullString(" ▣");
                builder.addFullString(slotString);
                builder.addFullString(" ");
            }
            builder.addFullString(onText);
            writeLine(0, 0, builder.getLength(), 1, buffer);
        }

        void handleEvent(TEvent& event) {
            TView::handleEvent(event);
            if (isEnabled && event.what == evMouseDown) {
                onUserToggle(!on);
            }
            drawView();
        }

        void setOn(bool newOn) {
            on = newOn;
            drawView();
        }

        void setEnabled(bool enabled) {
            isEnabled = enabled;
        }

        virtual void onUserToggle(bool isOn) = 0;
};

class ShuffleSequentialToggle: public ToggleSwitch {
    std::shared_ptr<AudioController::API> api;
    public:
        ShuffleSequentialToggle(const TRect& r, std::shared_ptr<AudioController::API> api) : ToggleSwitch(r, "→","⤨"), api(api) {}
        void onUserToggle(bool isOn) {
            api->change_minor_mode(isOn ? SHUFFLE : SEQUENTIAL);
        }
};


class TextIndicator : public TView {
        std::string text;
        bool isLocked = false;
    public:
        TextIndicator(const TRect& bounds, std::string_view initialText) : TView(bounds), text(initialText) {
            growMode = gfGrowHiX;
        }

        void setLocked(bool locked) {
            if (locked != isLocked) {
                isLocked = locked;
                drawView();
            }
        }

        void draw() {

            const int normalTextPaletteIndex = 0x01;
            const int lockedTextPaletteIndex = 0x03;
            auto colorIndex = isLocked ? lockedTextPaletteIndex : normalTextPaletteIndex;
            auto style = reverseAttribute(mapColor(colorIndex));

            auto extent = getExtent();
            auto widgetWidth = extent.b.x - extent.a.x;

            /*
             * When calculating how to center our text, we care about the number of display characters in the string,
             * not the number of bytes. (These can be two different numbers, of course, because it's not 1981 anymore)
             *  cstrlen returns the width of the displayed text, as we desire
             */
            auto stringWidth = cstrlen(text);

            TDrawBuffer b;
            if (stringWidth >= widgetWidth) {
                // Our text takes up the full width
                b.moveStr(0, text, style, stringWidth);
            } else {
                // We need to add padding
                auto leftPadLength = (widgetWidth - stringWidth) / 2;
                auto padding = std::string(leftPadLength, ' ');
                b.moveStr(0, padding, style);
                b.moveStr(leftPadLength, text, style);
                auto rightPadLength = widgetWidth - stringWidth - leftPadLength;
                padding = std::string(rightPadLength, ' ');
                b.moveStr(leftPadLength + stringWidth, padding, style);
            }

            writeLine(0, 0, widgetWidth, 1, b);
        };

        void setText(const std::string& newText) {
            text = newText;
            drawView();
        }
};

class ControlWindow : public TDialog {
    public:
        PlayPauseButton* playPauseButton;

        TButton* bandButton;
        TextIndicator* bandLabel;

        TextIndicator* yearLabel;
        TextIndicator* songLabel;

        TButton* albumButton;
        TextIndicator* albumLabel;

        ShuffleSequentialToggle* shuffleSwitch;

        ControlWindow(const TRect& r, std::shared_ptr<AudioController::API> api):
            TDialog(r, "Controls"), TWindowInit(&ControlWindow::initFrame) {
            // TODO: Fix layout to look nicer
            palette = dpBlueDialog;

            bandButton = new TButton(TRect(r.a.x+3, r.a.y+4, r.a.x+11, r.a.y+6), "🔒", cmBand, bfNormal);
            insert(bandButton);
            bandLabel = new TextIndicator(TRect(r.a.x+12, r.a.y+4, r.b.x-4, r.a.y+5), "band");
            insert(bandLabel);

            yearLabel = new TextIndicator(TRect(r.a.x+4, r.a.y+6, r.a.x+10, r.a.y+7), "year");
            insert(yearLabel);
            songLabel = new TextIndicator(TRect(r.a.x+12, r.a.y+6, r.b.x-4, r.a.y+7), "song");
            insert(songLabel);

            albumButton = new TButton(TRect(r.a.x+3, r.a.y+8, r.a.x+11, r.a.y+10), "🔒", cmAlbum, bfNormal);
            insert(albumButton);
            albumLabel = new TextIndicator(TRect(r.a.x+12, r.a.y+8, r.b.x-4, r.a.y+9), "album");
            insert(albumLabel);

            playPauseButton = new PlayPauseButton(TRect(15, 12, 24, 14));
            insert(playPauseButton);
            auto nextButton = new TButton(TRect(35, 12, 44, 14), "⏭", cmNextSong, bfNormal);
            insert(nextButton);

            shuffleSwitch = new ShuffleSequentialToggle(TRect(18, 15, 38, 16), api);
            shuffleSwitch->setOn(true);
            shuffleSwitch->setEnabled(false);
            insert(shuffleSwitch);
        }
};


class UIApplication : public TApplication
{
    std::shared_ptr<AudioController::API> api;
    ControlWindow* controlWindow;
    PlayMode currentMode;

public:

    UIApplication(std::shared_ptr<AudioController::API> api);

    virtual void handleEvent( TEvent& event );
    virtual void idle();
    static TMenuBar* initMenuBar(TRect);
    static TDeskTop* initDeskTop(TRect);
    static TStatusLine* initStatusLine(TRect);

    void updateIsPlaying(bool isPlaying) {
        controlWindow->playPauseButton->updateMode(isPlaying);
    }
    void updateSong(const SongInfo& songInfo) {
        controlWindow->bandLabel->setText(songInfo.bandName);
        controlWindow->songLabel->setText(songInfo.name);
        if (songInfo.albumInfo) {
            controlWindow->albumLabel->setText(songInfo.albumInfo->albumName);
        } else {
            controlWindow->albumLabel->setText("<unknown>");
        }
        if (songInfo.year) {
            controlWindow->yearLabel->setText(*songInfo.year);
        }
    }
    void updateMode(PlayMode mode) {
        currentMode = mode;
        switch (mode.major) {
            case FULL:
                controlWindow->bandLabel->setLocked(false);
                controlWindow->albumLabel->setLocked(false);
                controlWindow->yearLabel->setLocked(false);
                break;
            case BAND:
                controlWindow->bandLabel->setLocked(true);
                controlWindow->albumLabel->setLocked(false);
                controlWindow->yearLabel->setLocked(false);
                break;
            case ALBUM:
                controlWindow->bandLabel->setLocked(false);
                controlWindow->albumLabel->setLocked(true);
                controlWindow->yearLabel->setLocked(false);
                break;
            case YEAR:
                controlWindow->bandLabel->setLocked(false);
                controlWindow->albumLabel->setLocked(false);
                controlWindow->yearLabel->setLocked(true);
                break;
        }

        switch (mode.minor) {
            case SHUFFLE:
                controlWindow->shuffleSwitch->setOn(true);
                break;
            case SEQUENTIAL:
                controlWindow->shuffleSwitch->setOn(false);
                break;
        }
        controlWindow->shuffleSwitch->setEnabled(mode.canChangeMinor);
    };
};

UIApplication::UIApplication(std::shared_ptr<AudioController::API> api) :
    TProgInit( &UIApplication::initStatusLine,
               &UIApplication::initMenuBar,
               &UIApplication::initDeskTop
             ),
    api(api)
{
    auto r = getExtent();
    r.b.y -= 2;
    controlWindow = new ControlWindow(r, api);

    currentMode.major = FULL;
    currentMode.minor = SHUFFLE;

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
                api->next_song();
                break;

            case cmBand:
                api->switch_provider((currentMode.major == BAND) ? FULL : BAND);
                break;

            case cmAlbum:
                api->switch_provider((currentMode.major == ALBUM) ? FULL : ALBUM);
                break;

            case cmFull:
                api->switch_provider(FULL);
                break;

            case cmYear:
                api->switch_provider((currentMode.major == YEAR) ? FULL : YEAR);
                break;

            default:
                break;
            }
        }
}


TMenuBar* UIApplication::initMenuBar(TRect r)
{

    r.b.y = r.a.y+1;

    return new TMenuBar( r,
      *new TSubMenu("~S~ystem", kbAltS) +
        *new TMenuItem("E~x~it", cmQuit, cmQuit, hcNoContext, "Alt-X") +
      *new TSubMenu("~P~layback", kbAltP) +
        *new TMenuItem("~P~lay/Pause", cmPlayPause, cmPlayPause, hcNoContext, "") +
        *new TMenuItem("~N~ext Song", cmNextSong, cmNextSong, hcNoContext, "") +
      *new TSubMenu("~M~ode", kbAltP) +
        *new TMenuItem("~C~ollection", cmFull, cmFull, hcNoContext, "") +
        *new TMenuItem("~B~and", cmBand, cmBand, hcNoContext, "") +
        *new TMenuItem("~A~lbum", cmAlbum, cmAlbum, hcNoContext, "") +
        *new TMenuItem("~Y~ear", cmYear, cmYear, hcNoContext, "")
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
        PlayMode mode;
    public:
        ModeProcessor(PlayMode mode) : mode(mode) {}
        void process(UIApplication* app) {
            app->updateMode(mode);
        }
};

void update_mode(PlayMode mode) {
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
