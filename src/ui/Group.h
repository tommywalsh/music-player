#pragma once

#include "collection.h"
#include "audio.h"

#include "Commands.h"
#include "Icon.h"
#include "Label.h"

#define Uses_TColorAttr
#define Uses_TListViewer
#define Uses_TEvent
#define Uses_TGroup
#define Uses_TRect
#define Uses_TWindow
#include <tvision/tv.h>

#include <vector>
#include <optional>

class PropertyGroup: public TGroup {
    private:
        TextIndicator* mainText;
        ActionIcon* lockRequest;
        ActionIcon* selectRequest;

    protected:
        void setLocked(bool shouldLock);
        void enableLocking(bool shouldEnable);
        bool isLocked();

        void enableSelection(bool shouldEnable);

        void setText(const UnicodeString& text);

    public:
        PropertyGroup(int left, int top, int right, bool canSelect);

        void onSelectRequest();

        virtual void onLockToggleRequest() = 0;
        virtual TWindow* newSelectionWindow(const TRect& bounds) = 0;
        virtual void onSongChange(const SongInfo& song) = 0;
        virtual void onModeChange(const PlayMode& mode) = 0;
};

class ModeTogglePropertyGroup: public PropertyGroup {
    private:
        MajorMode mode;
        int command;
    public:
        ModeTogglePropertyGroup(int left, int top, int right, MajorMode mode, int toggleCommand);

        void onLockToggleRequest();
        TWindow* newSelectionWindow(const TRect&) {return nullptr;}

        void onSongChange(const SongInfo& song);
        void onModeChange(const PlayMode& mode);

        virtual UnicodeString getPropertyText(const SongInfo& song) = 0;
};



class LocationGroup: public PropertyGroup {
    std::vector<std::vector<LocationInfo>> locationTrails;
    std::optional<LocationInfo> currentLocation;
    public:
        LocationGroup(int left, int top, int right);

        void onLockToggleRequest();
        TWindow* newSelectionWindow(const TRect&);

        void onSongChange(const SongInfo& song);
        void onModeChange(const PlayMode& mode);
};



class BandGroup: public ModeTogglePropertyGroup {
    public:
        BandGroup(int left, int top, int right):
            ModeTogglePropertyGroup(left, top, right, BAND, cmBand)
            {}
        UnicodeString getPropertyText(const SongInfo& song) {return song.bandName;}
};


class AlbumGroup: public ModeTogglePropertyGroup {
    public:
        AlbumGroup(int left, int top, int right):
        ModeTogglePropertyGroup(left, top, right, ALBUM, cmAlbum)
        {}
    UnicodeString getPropertyText(const SongInfo& song);
};

class YearGroup: public ModeTogglePropertyGroup {
    public:
        YearGroup(int left, int top, int right):
        ModeTogglePropertyGroup(left, top, right, YEAR, cmYear)
        {}
    UnicodeString getPropertyText(const SongInfo& song);
};

class SongGroup: public ModeTogglePropertyGroup {
    public:
        SongGroup(int left, int top, int right):
        // TODO: Actually lock on a single song!
        ModeTogglePropertyGroup(left, top, right, NONE, cmDoNothing)
        {}
    UnicodeString getPropertyText(const SongInfo& song) {return song.name;}
};
