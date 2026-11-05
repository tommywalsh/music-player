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

        virtual void onSelectRequest();
        virtual TEvent getEventForSelectedItem(const PropValue& item) = 0;

        virtual void onLockToggleRequest() = 0;
        virtual TWindow* newSelectionWindow(const TRect& bounds) = 0;
        virtual void onSongChange(const SongInfo& song) = 0;
        virtual void onModeChange(const PlayMode& mode) = 0;
};


class SimplePropertyGroup: public PropertyGroup {
    private:
        int command;
    protected:
        std::vector<PropValue> potentialValues;
        std::optional<PropValue> currentValue;
    public:
        SimplePropertyGroup(const TRect& bounds, int command);
        void setValue(const std::optional<PropValue> value);
        TWindow* newSelectionWindow(const TRect& bounds);
        void onLockToggleRequest();
        virtual TEvent getEventForSelectedItem(const PropValue& item);

        virtual std::vector<PropValue> getPotentialValues() = 0;
};


class AlbumGroup: public SimplePropertyGroup {
    std::shared_ptr<MusicCollection> collection;
    int currentBand;
    public:
        AlbumGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection);
        std::vector<PropValue> getPotentialValues();
        void onSongChange(const SongInfo& song);
        void onModeChange(const PlayMode& mode);
};

class LocationGroup: public SimplePropertyGroup {
    std::shared_ptr<MusicCollection> collection;
    int currentBand;
    public:
        LocationGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection);
        std::vector<PropValue> getPotentialValues();
        void onSongChange(const SongInfo& song);
        void onModeChange(const PlayMode& mode);
};

class YearGroup: public SimplePropertyGroup {
    std::shared_ptr<MusicCollection> collection;
    public:
        YearGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection);
        std::vector<PropValue> getPotentialValues();
        void onSongChange(const SongInfo& song);
        void onModeChange(const PlayMode& mode);
};

class BandGroup: public SimplePropertyGroup {
    std::shared_ptr<MusicCollection> collection;
    public:
        BandGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection);
        std::vector<PropValue> getPotentialValues();
        void onSongChange(const SongInfo& song);
        void onModeChange(const PlayMode& mode);
};

class SongGroup: public SimplePropertyGroup {
    std::shared_ptr<MusicCollection> collection;
    std::optional<int> currentAlbum;
    public:
        SongGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection);
        std::vector<PropValue> getPotentialValues();
        TEvent getEventForSelectedItem(const PropValue& item);
        void onSongChange(const SongInfo& song);
        void onModeChange(const PlayMode& mode);
};
