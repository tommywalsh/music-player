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


class PropertyGroup: public TGroup {
    private:
        TextIndicator* mainLabel;
        ActionIcon* lockIcon;
        ActionIcon* selectRequestIcon;
        std::vector<PropValue> potentialValues;
        std::optional<PropValue> currentValue;

    protected:
        std::shared_ptr<MusicCollection> collection;

        void setValue(const std::optional<PropValue> value);
        void setPotentialValues(const std::vector<PropValue>& values);

        void enableLocking(bool canLock);
        void setLocked(bool isLocked);
        bool isLocked();

    public:
        PropertyGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection);

        void onSelectRequest();

        virtual void onLockToggleRequest() = 0;
        virtual void onAlternateValueChosen(const PropValue& value) = 0;
        virtual void onSongChange(const SongInfo& song) = 0;
        virtual void onModeChange(const ProviderMode& mode) = 0;
};


class AlbumGroup: public PropertyGroup {
    public:
        AlbumGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection);

        void onSongChange(const SongInfo& song) override;
        void onModeChange(const ProviderMode& mode) override;
        void onLockToggleRequest() override;
        void onAlternateValueChosen(const PropValue& value) override;
};

class LocationGroup: public PropertyGroup {
    public:
        LocationGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection);

        void onSongChange(const SongInfo& song) override;
        void onModeChange(const ProviderMode& mode) override;
        void onLockToggleRequest() override;
        void onAlternateValueChosen(const PropValue& value) override;
};


class YearGroup: public PropertyGroup {
    public:
        YearGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection);

        void onSongChange(const SongInfo& song) override;
        void onModeChange(const ProviderMode& mode) override;
        void onLockToggleRequest() override;
        void onAlternateValueChosen(const PropValue& value) override;
};

class BandGroup: public PropertyGroup {
    public:
        BandGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection);

        void onSongChange(const SongInfo& song) override;
        void onModeChange(const ProviderMode& mode) override;
        void onLockToggleRequest() override;
        void onAlternateValueChosen(const PropValue& value) override;
};

class SongGroup: public PropertyGroup {
    public:
        SongGroup(const TRect& bounds, std::shared_ptr<MusicCollection> collection);

        void onSongChange(const SongInfo& song) override;
        void onModeChange(const ProviderMode& mode) override;
        void onLockToggleRequest() override;
        void onAlternateValueChosen(const PropValue& value) override;
};
