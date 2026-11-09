#pragma once

#include "collection/collection.h"
#include "utils/utils.h"

#include <experimental/propagate_const>
#include <memory>

/*
 * Song playback is controlled by a "provider". The provider's job is to deliver a sequence of songs to the audio
 * player.
 *
 * Much of the details of how that works is internal to this module. However, other modules need to be able to:
 *   - Be notified about changes to the provider (e.g. "We're now playing songs from 1976 only")
 *   - Request changes to the provider (e.g. "Please play 'Double Nickels On The Dime' all the way through")
 *
 * These types help handle such communications with other modules.
 */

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

const PropValue FULL_COLLECTION{FULL_COLLECTION_ID, "Full Collection"_us};

const PropValue DOUBLE_SHOT{2, "Double-Shot Weekend"_us};
const PropValue BLOCK_PARTY{5, "Block Party Weekend"_us};


// When the provider changes, we announce the new settings using this structure
struct ProviderMode {
    SelectionSource lockType;
    SelectionStrategy strategy;

    // Which object are we using as a basis for song selection?
    PropValue lockItem;

    // Some providers can switch between shuffle and sequential, but some cannot.
    bool canChangeStrategy;

    ProviderMode(): lockType(FULL), strategy(SHUFFLE), canChangeStrategy(false), lockItem(FULL_COLLECTION) {}
    ProviderMode(SelectionSource lockType, SelectionStrategy strategy, bool canChangeStrategy, const PropValue& lockItem): lockType(lockType), strategy(strategy), canChangeStrategy(canChangeStrategy), lockItem(lockItem) {}
};


// A convenience struct to hold ALL externally-visible information about the audio system
struct AudioStatus {
    SongInfo currentSong;
    bool isPlaying = false;
    ProviderMode providerMode;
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
    virtual void on_mode_change(ProviderMode mode) = 0;
    virtual void on_play_state_change(bool isPlaying) = 0;
};


/*
 * This is the main interface used by the application to handle the lifecycle of the audio system.
 *
 * See below for rules about which functions may be called from which threads.
 */
class AudioController {
    public:
        struct Impl;

    private:
        std::shared_ptr<Impl> impl;

    public:
        // API that may be safely called from other threads
        class API {
            public:


                virtual void play_band(int bandId) = 0;
                virtual void play_album(int albumId) = 0;
                virtual void play_song(int albumId) = 0;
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

                virtual void end_main_loop() = 0;
                virtual void toggle_play_pause() = 0;
                virtual void next_song() = 0;
                virtual void restart_current_song() = 0;
                virtual void restart_selection() = 0;

                virtual AudioStatus get_status() = 0;

                virtual void register_announcer(std::shared_ptr<AudioListener> announcer) = 0;
                virtual void unregister_announcer(std::shared_ptr<AudioListener> announcer) = 0;
        };

        // Creates an object which can be used to access the threadsafe API.
        // This method may be called from any thread, and the object may be used on that thread, or any other thread.
        std::shared_ptr<API> get_api();

        // This object should only be created and destroyed from the application's main thread.
        AudioController();
        ~AudioController();

        // This function must be called on a thread that is 100% reserved for the audio system.
        // The main thread will start a new "audio thread", on which this function is called.
        void main_loop(std::shared_ptr<MusicCollection> collection);
};
