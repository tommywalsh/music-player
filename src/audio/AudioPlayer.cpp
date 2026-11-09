#include "audio.h"
#include "collection/collection.h"

#include "AudioPlayer.h"
#include "SongProvider.h"

#include <gst/gst.h>

#include <mutex>
#include <atomic>
#include <string>

/**
 * We use GStreamer to provide audio playback.
 *
 * GStreamer has lots of advanced multimedia capabilities, but our use is extremely simple.
 * We just play a series of audio files. Sometimes we tell the player to pause, and sometimes to resume.
 * And, that's about it.
 *
 * GStreamer is based upon GLib, which we're also using for DBUS interprocess communications. However, these two
 * uses are kept entirely separate. DBUS has its own GLib main loop, and so does AudioPlayer. A big difference is that
 * the DBUS code is one of our main threads. Our GStreamer use is controlled entirely by AudioController, and the rest
 * of the codebase has no idea that GStreamer exists, or that there is a second GLib thread. This means that we have a
 * simpler situation, and we don't have to worry so much about interthread data sharing.
 *
 * AudioController is in charge of creating a thread on which to call AudioPlayer::main_loop(). Later, AudioController
 * will call "request_end_loop" on its own thread. At this point, AudioPlayer just tells GLib to cancel the main loop.
 */

struct GStreamerItems {
    GMainLoop* loop = nullptr;
    GstElement* pipeline = nullptr;
    GstBus* bus = nullptr;
    gulong finishCallbackId = 0;
};

std::atomic<bool> shouldProcessMessages{true};

/*
 * The GLib "bus" will deliver messages to us via this function. For messages that we care about, we'll catch them
 * here, and either take action or just announce to others that something happened.
 */
gboolean on_bus_message(GstBus* bus, GstMessage* message, gpointer user_data) {
    if (!shouldProcessMessages.load()) return false;

    AudioPlayer* player = static_cast<AudioPlayer*>(user_data);
    if (GST_MESSAGE_SRC(message) == GST_OBJECT(player->streamerData->pipeline)) {
        // We do not currently do anything that requires listening to bus messages from the pipeline
    }
    return true;
}

/*
 * When our GStreamer pipeline is about to finish a song, it will call this function to give us a chance to queue up
 * the next song before playback stops.
 */
void on_about_to_finish(GstElement* pipeline, gpointer userdata) {
    auto player = static_cast<AudioPlayer*>(userdata);
    player->load_and_advance_song();
}

void AudioPlayer::main_loop() {
    {
        auto sd = new GStreamerItems();

        gst_init(nullptr, nullptr);

        /*
         * The "playbin" pipeline is a simple media file player. In our case, it knows how to load an audio file,
         * choose the correct playback codec, and send the result to the default audio device.
         */
        sd->pipeline = gst_element_factory_make("playbin", "playbin");
        if (!sd->pipeline) {
            delete sd;
            return;
        }
        sd->finishCallbackId = g_signal_connect(sd->pipeline, "about-to-finish", G_CALLBACK(on_about_to_finish), this);

        currentSong = provider->current_song();
        provider->advance(); // No need to check return value, since the default shuffle provider doesn't stop
        g_object_set(sd->pipeline, "uri", currentSong.uri.to_utf8_string().c_str(), nullptr);
        controller->react_to_song_change(currentSong);

        g_object_set(sd->pipeline, "flags", 0x2, nullptr);
        gst_element_set_state(sd->pipeline, GST_STATE_PAUSED);
        isPlaying = false;

        sd->loop = g_main_loop_new(nullptr, FALSE);

        sd->bus = gst_element_get_bus(sd->pipeline);
        gst_bus_add_watch(sd->bus, on_bus_message, this);

        // Now that the setup is completed, store the pointer to enable other threads to use it
        std::lock_guard setupLock{setupTeardownMutex};
        streamerData = sd;
    }

    /*
     * It's safe for us to read from the shared pointer here without the mutex. We know that the only writes happen
     * at setup/teardown time. We know for sure that we're not in the middle of setup/teardown.
     */
    g_main_loop_run(streamerData->loop);
    shouldProcessMessages.store(false);

    g_signal_handler_disconnect(streamerData->pipeline, streamerData->finishCallbackId);

    GStreamerItems* sd = nullptr;
    {
        // It's teardown time. Null out the shared pointer so that nobody else uses something we're about to delete.
        std::lock_guard teardownLock{setupTeardownMutex};
        sd = streamerData;
        streamerData = nullptr;
    }

    // Nobody else can see the data now, so we're free to delete it
    gst_object_unref (sd->bus);
    g_main_loop_unref(sd->loop);
    gst_element_set_state(sd->pipeline, GST_STATE_NULL);
    gst_object_unref(sd->pipeline);
    delete sd;
}

// This function will be called from outside of the AudioPlayer GLib thread
void AudioPlayer::request_end_loop() {
    std::lock_guard lock{setupTeardownMutex};
    if (streamerData->loop) {
        // This function is safe to call from outside the GLib thread
        g_main_loop_quit(streamerData->loop);
    }
}

void AudioPlayer::change_pipeline_state(GstState newState) {
    if (streamerData->pipeline) {
        gst_element_set_state(streamerData->pipeline, newState);
    }
}

void AudioPlayer::next_song() {
    if (streamerData->pipeline) {
        gst_element_set_state(streamerData->pipeline, GST_STATE_READY);
        load_and_advance_song();
        if (isPlaying) {
            gst_element_set_state(streamerData->pipeline, GST_STATE_PLAYING);
        } else {
            gst_element_set_state(streamerData->pipeline, GST_STATE_PAUSED);
        }
    }
}

void AudioPlayer::restart_song() {
    if (streamerData->pipeline) {
        gst_element_set_state(streamerData->pipeline, GST_STATE_READY);
        g_object_set(streamerData->pipeline, "uri", currentSong.uri.to_utf8_string().c_str(), nullptr);
        if (isPlaying) {
            gst_element_set_state(streamerData->pipeline, GST_STATE_PLAYING);
        } else {
            gst_element_set_state(streamerData->pipeline, GST_STATE_PAUSED);
        }
    }
}

void AudioPlayer::restart_selection() {
    if (streamerData->pipeline) {
        gst_element_set_state(streamerData->pipeline, GST_STATE_READY);
        provider->restart();
        currentSong = provider->current_song();
        provider->advance();
        g_object_set(streamerData->pipeline, "uri", currentSong.uri.to_utf8_string().c_str(), nullptr);
        if (isPlaying) {
            gst_element_set_state(streamerData->pipeline, GST_STATE_PLAYING);
        } else {
            gst_element_set_state(streamerData->pipeline, GST_STATE_PAUSED);
        }
        controller->react_to_song_change(currentSong);
    }
}


void AudioPlayer::request_next_song() {
    std::lock_guard lock{setupTeardownMutex};
    next_song();
}

void AudioPlayer::request_restart_song() {
    std::lock_guard lock{setupTeardownMutex};
    restart_song();
}

void AudioPlayer::request_restart_selection() {
    std::lock_guard lock{setupTeardownMutex};
    restart_selection();
}

void AudioPlayer::request_toggle_selection_strategy() {
    std::lock_guard lock{setupTeardownMutex};
    auto oldMode = provider->get_play_mode();
    if (oldMode.lockType == BAND) {
        // We only allow toggling when we're locked on a band
        bool shouldShuffle = (oldMode.strategy != SHUFFLE);
        provider = providerRepository.get_band_provider(oldMode.lockItem.id, shouldShuffle, currentSong.song.id);
        provider->advance();
        controller->react_to_mode_change(provider->get_play_mode());
    }
}

void AudioPlayer::request_double_shot() {
    std::lock_guard lock{setupTeardownMutex};
    auto oldMode = provider->get_play_mode();
    if (oldMode.lockType != SPECIAL || oldMode.lockItem.id != DOUBLE_SHOT.id) {
        provider = providerRepository.get_double_shot_provider(currentSong.song.id);
        controller->react_to_mode_change(provider->get_play_mode());
    }
}

void AudioPlayer::request_block_party() {
    std::lock_guard lock{setupTeardownMutex};
    auto oldMode = provider->get_play_mode();
    if (oldMode.lockType != SPECIAL || oldMode.lockItem.id != BLOCK_PARTY.id) {
        provider = providerRepository.get_block_party_provider(currentSong.song.id);
        controller->react_to_mode_change(provider->get_play_mode());
    }
}


void AudioPlayer::request_band(int bandId) {
    std::lock_guard lock{setupTeardownMutex};
    if (currentSong.bandInfo.band.id != bandId) {
        provider = providerRepository.get_band_provider(bandId);
        next_song();
        controller->react_to_mode_change(provider->get_play_mode());
    } else if (currentMode != BAND) {
        provider = providerRepository.get_band_provider(bandId);
        controller->react_to_mode_change(provider->get_play_mode());
    }
}

void AudioPlayer::request_album(int albumId) {
    std::lock_guard lock{setupTeardownMutex};
    if (currentSong.albumInfo && currentSong.albumInfo->album.id != albumId) {
        provider = providerRepository.get_album_provider(albumId);
        next_song();
        controller->react_to_mode_change(provider->get_play_mode());
    } else if (currentMode != ALBUM) {
        provider = providerRepository.get_album_provider(albumId, currentSong.song.id);
        provider->advance();
        controller->react_to_mode_change(provider->get_play_mode());
    }
}

void AudioPlayer::request_song(int songId) {
    std::lock_guard lock{setupTeardownMutex};

    // If we're already playing the song, then don't bother changing anything.
    if (currentSong.song.id != songId) {
        bool handledRequest = false;

        auto mode = provider->get_play_mode();
        auto songInfo = collection->get_song(songId);
        if (mode.lockType == BAND && mode.lockItem.id == songInfo.bandInfo.band.id) {
            provider = providerRepository.get_band_provider(songInfo.bandInfo.band.id, (mode.strategy == SHUFFLE), songInfo.song.id);
            handledRequest = true;
        } else if (mode.lockType == ALBUM && songInfo.albumInfo && mode.lockItem.id == songInfo.albumInfo->album.id) {
            provider = providerRepository.get_album_provider(songInfo.albumInfo->album.id, songId);
            handledRequest = true;
        } else if (mode.lockType == YEAR && songInfo.year && mode.lockItem.id == songInfo.year->id) {
            provider = providerRepository.get_year_provider(songInfo.year->id, songId);
            handledRequest = true;
        } else if (mode.lockType == LOCATION) {
            for (auto location: collection->get_locations_for_band(songInfo.bandInfo.band.id)) {
                if (mode.lockItem.id == location.id) {
                    provider = providerRepository.get_location_provider(location.id, songId);
                    handledRequest = true;
                }
            }
        }
        if (!handledRequest) {
            provider = providerRepository.get_shuffle_provider(songInfo.song.id);
        }
        next_song();
        controller->react_to_mode_change(provider->get_play_mode());
    }
}

void AudioPlayer::request_year(int yearId) {
    std::lock_guard lock{setupTeardownMutex};
    if (currentSong.year && currentSong.year->id != yearId) {
        provider = providerRepository.get_year_provider(yearId);
        next_song();
        controller->react_to_mode_change(provider->get_play_mode());
    } else if (currentMode != YEAR) {
        provider = providerRepository.get_year_provider(yearId);
        provider->advance();
        controller->react_to_mode_change(provider->get_play_mode());
    }
}

void AudioPlayer::request_full_shuffle() {
    std::lock_guard lock{setupTeardownMutex};
    auto oldMode = provider->get_play_mode();
    if (oldMode.lockType != FULL || oldMode.strategy != SHUFFLE) {
        provider = providerRepository.get_shuffle_provider();
        controller->react_to_mode_change(provider->get_play_mode());
    }
}


void AudioPlayer::request_location(int locationId) {
    std::lock_guard lock{setupTeardownMutex};
    auto currentLocations = collection->get_locations_for_band(currentSong.bandInfo.band.id);
    bool currentSongValid = false;
    for (auto location: currentLocations) {
        if (location.id == locationId) {
            currentSongValid = true;
        }
    }
    provider = providerRepository.get_location_provider(locationId);
    if (!currentSongValid) {
        next_song();
    }
    controller->react_to_mode_change(provider->get_play_mode());
}

void AudioPlayer::request_toggle_band_lock() {
    std::lock_guard lock{setupTeardownMutex};
    auto mode = provider->get_play_mode();
    if (mode.lockType == BAND) {
        provider = providerRepository.get_shuffle_provider();
    } else {
        provider = providerRepository.get_band_provider(currentSong.bandInfo.band.id);
    }
    controller->react_to_mode_change(provider->get_play_mode());
}

void AudioPlayer::request_toggle_album_lock() {
    std::lock_guard lock{setupTeardownMutex};
    auto mode = provider->get_play_mode();
    if (mode.lockType == ALBUM) {
        provider = providerRepository.get_shuffle_provider();
        controller->react_to_mode_change(provider->get_play_mode());
    } else if (currentSong.albumInfo) {
        provider = providerRepository.get_album_provider(currentSong.albumInfo->album.id);
        controller->react_to_mode_change(provider->get_play_mode());
    }
}

void AudioPlayer::request_toggle_song_lock() {
    std::lock_guard lock{setupTeardownMutex};
    auto mode = provider->get_play_mode();
    if (mode.lockType == SONG) {
        provider = providerRepository.get_shuffle_provider();
    } else {
        provider = providerRepository.get_single_song_provider(currentSong.song.id);
    }
    controller->react_to_mode_change(provider->get_play_mode());
}

void AudioPlayer::request_toggle_year_lock() {
    std::lock_guard lock{setupTeardownMutex};
    auto mode = provider->get_play_mode();
    if (mode.lockType == YEAR) {
        provider = providerRepository.get_shuffle_provider();
        controller->react_to_mode_change(provider->get_play_mode());
    } else if (currentSong.year) {
        provider = providerRepository.get_year_provider(currentSong.year->id);
        controller->react_to_mode_change(provider->get_play_mode());
    }
}

void AudioPlayer::request_toggle_location_lock() {
    std::lock_guard lock{setupTeardownMutex};
    auto mode = provider->get_play_mode();
    if (mode.lockType == LOCATION) {
        provider = providerRepository.get_shuffle_provider();
        controller->react_to_mode_change(provider->get_play_mode());
    } else if (currentSong.bandInfo.primaryLocation) {
        provider = providerRepository.get_location_provider(currentSong.bandInfo.primaryLocation->id);
        controller->react_to_mode_change(provider->get_play_mode());
    }
}

void AudioPlayer::request_toggle_play_pause() {
    std::lock_guard lock{setupTeardownMutex};
    // The "isPlaying" member will be updated if/when the toggle request is accepted by the pipeline
    if (isPlaying) {
        change_pipeline_state(GST_STATE_PAUSED);
    } else {
        change_pipeline_state(GST_STATE_PLAYING);
    }
    isPlaying = !isPlaying;
    controller->react_to_play_state_change(isPlaying);
}

void AudioPlayer::load_and_advance_song() {
    currentSong = provider->current_song();
    auto didAdvance = provider->advance();
    if(!didAdvance) {
        // This provider is finished. Switch back to shuffle.
        provider = providerRepository.get_shuffle_provider(std::nullopt);
        ProviderMode newMode;
        newMode.lockType = FULL;
        newMode.strategy = SHUFFLE;
        controller->react_to_mode_change(newMode);
    }
    g_object_set(streamerData->pipeline, "uri", currentSong.uri.to_utf8_string().c_str(), nullptr);
    controller->react_to_song_change(currentSong);
}
