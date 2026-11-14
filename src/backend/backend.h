#pragma once

#include "common/common.h"
#include "common/utils/utils.h"

#include <memory>
#include <optional>


/*
 * A simple data structure holding an integer ID, and a text representation
 * This is meant to hold values for different types of data, such as a Band or an Album
 */
struct PropValue {
    int id;
    UnicodeString text;
    PropValue() = default;
    PropValue(int id, const UnicodeString& text): id(id), text(text) {}
};


// For Songs that are part of an album, this gives info about the album
struct AlbumSongInfo {
    PropValue album;
    std::optional<int> trackNumber;
    AlbumSongInfo(PropValue album, int trackNumber): album(album), trackNumber(trackNumber) {}
    AlbumSongInfo(int id, const UnicodeString& name, int trackNumber): album(PropValue(id, name)), trackNumber(trackNumber) {}
    AlbumSongInfo(int id, const UnicodeString& name): album(PropValue(id, name)) {}
};

struct BandInfo {
    PropValue band;
    /*
     * Any band can have multiple locations (e.g. a band from Chicago is also a band from Illinois)
     * Those may all be looked up via a MusicCollection method.
     * For convenience, we choose one of these to serve as a "primary" location, to display by default.
     */
    std::optional<PropValue> primaryLocation;
};

struct SongInfo {
    PropValue song;
    BandInfo bandInfo;
    std::optional<AlbumSongInfo> albumInfo;
    std::optional<PropValue> year;

    // This URI can be used to get a handle to the actual audio file on disk
    UnicodeString uri;
};



// This tells what type of object we're using as a basis to generate the song sequence
enum SelectionSource {
    NONE,
    FULL,
    BAND,
    ALBUM,
    YEAR,
    SONG,
    LOCATION,
    SPECIAL
};

// Are we picking songs at random, or are we going "in order" (whatever that might mean)
enum SelectionStrategy {
    SHUFFLE,
    SEQUENTIAL
};

const int FULL_COLLECTION_ID = 666;
const PropValue FULL_COLLECTION{FULL_COLLECTION_ID, "Full Collection"_us};


// When the provider changes, we announce the new settings using this structure
struct PlayMode {
    SelectionSource lockType;
    SelectionStrategy strategy;

    // Which object are we using as a basis for song selection?
    PropValue lockItem;

    // Some providers can switch between shuffle and sequential, but some cannot.
    bool canChangeStrategy;

    PlayMode(): lockType(FULL), strategy(SHUFFLE), canChangeStrategy(false), lockItem(FULL_COLLECTION) {}
    PlayMode(SelectionSource lockType, SelectionStrategy strategy, bool canChangeStrategy, const PropValue& lockItem): lockType(lockType), strategy(strategy), canChangeStrategy(canChangeStrategy), lockItem(lockItem) {}
};


// A convenience struct to hold ALL externally-visible information about the audio system
struct AudioStatus {
    SongInfo currentSong;
    bool isPlaying = false;
    PlayMode providerMode;
};

/*
 * Interface used to notify others of changes to the audio system.
 *
 * Anyone who wants to be notified needs to implement this interface.
 * Be aware that these methods must be safe to call from any thread!
 */
class AudioListener {
  public:
    virtual void on_song_change(const SongInfo& songInfo) = 0;
    virtual void on_mode_change(PlayMode mode) = 0;
    virtual void on_play_state_change(bool isPlaying) = 0;
};


class AudioApi {
    public:

        virtual void play_band(int bandId) = 0;
        virtual void play_album(int albumId) = 0;
        virtual void play_song(int songId) = 0;
        virtual void play_year(int yearId) = 0;
        virtual void play_location(int locationId) = 0;
        virtual void play_full_shuffle() = 0;

        virtual void toggle_band_lock() = 0;
        virtual void toggle_album_lock() = 0;
        virtual void toggle_song_lock() = 0;
        virtual void toggle_year_lock() = 0;
        virtual void toggle_location_lock() = 0;

        virtual void toggle_selection_strategy() = 0;

        virtual void enter_double_shot() = 0;
        virtual void enter_block_party() = 0;

        virtual void toggle_play_pause() = 0;
        virtual void next_song() = 0;
        virtual void restart_current_song() = 0;
        virtual void restart_selection() = 0;

        virtual AudioStatus get_status() = 0;

        virtual void register_announcer(std::shared_ptr<AudioListener> announcer) = 0;
        virtual void unregister_announcer(std::shared_ptr<AudioListener> announcer) = 0;
};


class CollectionApi {
    public:

        virtual std::vector<PropValue> get_all_bands() = 0;
        virtual std::vector<PropValue> get_bands_for_location(int locationId) = 0;
        virtual std::vector<UnicodeString> get_band_prefixes() = 0;
        virtual std::vector<PropValue> get_bands_with_prefix(const UnicodeString& prefix) = 0;

        virtual std::vector<PropValue> get_ordered_albums_for_band(int bandId) = 0;

        virtual std::vector<SongInfo> get_loose_songs_for_band(int bandId) = 0;
        virtual std::vector<SongInfo> get_ordered_songs_for_album(int albumId) = 0;

        virtual std::vector<PropValue> get_all_years() = 0;
        virtual std::vector<PropValue> get_years_for_band(int bandId) = 0;

        virtual std::vector<PropValue> get_root_locations() = 0;
        virtual std::vector<PropValue> get_child_locations(int parentId) = 0;
        virtual std::vector<PropValue> get_locations_for_band(int bandId) = 0;
};



const PropValue DOUBLE_SHOT{2, "Double-Shot Weekend"_us};
const PropValue BLOCK_PARTY{5, "Block Party Weekend"_us};


class Backend : public Component {
    public:
        virtual std::shared_ptr<AudioApi> audio_api() = 0;
        virtual std::shared_ptr<CollectionApi> collection_api() = 0;
};
