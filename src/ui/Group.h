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

/*
 * Much of our UI is made up of "PropertyGroup" composite widgets.
 *
 * Each of these is made of three components
 *   - A large text display, showing the value of some property
 *   - A clickable "lock" icon, which can change the audio provider's lock status
 *   - A clickable "select" icon, which opens a pop-up window
 *
 * The pop-up window (when active) will show a set of relevant alternative values.
 *
 * For example, one property group is for albums. The text display shows the album of the currently-playing song.
 * The lock icon will cause the provider to lock onto this album. The popup will show other albums by the same band.
 *
 * This file defines the various types of property groups supported
 */


// This is a generic base class defining the basic behavior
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
        virtual void onModeChange(const ProviderMode& mode) = 0;
};


/*
 * A simple property group can be used directly for properties where:
 *    - The property is expressable as a PropValue
 *    - The provider can lock/unlock on the property using a simple toggle command
 *    - A small list of alternative values can be directly substituted
 */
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
        void onModeChange(const ProviderMode& mode);
};

class LocationGroup: public SimplePropertyGroup {
    std::shared_ptr<MusicCollection> collection;
    int currentBand;
    public:
        LocationGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection);
        std::vector<PropValue> getPotentialValues();
        void onSongChange(const SongInfo& song);
        void onModeChange(const ProviderMode& mode);
};

class YearGroup: public SimplePropertyGroup {
    std::shared_ptr<MusicCollection> collection;
    public:
        YearGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection);
        std::vector<PropValue> getPotentialValues();
        void onSongChange(const SongInfo& song);
        void onModeChange(const ProviderMode& mode);
};

class BandGroup: public SimplePropertyGroup {
    std::shared_ptr<MusicCollection> collection;
    public:
        BandGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection);
        std::vector<PropValue> getPotentialValues();
        void onSongChange(const SongInfo& song);
        void onModeChange(const ProviderMode& mode);
};

class SongGroup: public SimplePropertyGroup {
    std::shared_ptr<MusicCollection> collection;
    std::optional<int> currentAlbum;
    public:
        SongGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection);
        std::vector<PropValue> getPotentialValues();
        TEvent getEventForSelectedItem(const PropValue& item);
        void onSongChange(const SongInfo& song);
        void onModeChange(const ProviderMode& mode);
};
