#pragma once

#include "AudioController.h"
#include "SongProvider.h"

#include <optional>
#include <mutex>
#include <memory>
#include <gst/gst.h>



struct GStreamerItems;

class AudioPlayer {
    private:
        /*
         * Although the various glib/gstreamer functions are safe to call from outside the main glib thread,
         * we still need to avoid accessing the glib/gstreamer data when the main loop is doing its setup/teardown
         * (for example, we might read a pointer, then the main loop deletes the memory, then we use the pointer)
         * To prevent this, we use this teardownMutex. While we hold the mutex, then either the data items are all
         * valid or else the "streamerData" pointer is null.
         *
         * It would be fine to use a read/write mutex here, where many threads could USE the glib functionality
         * simultaneously, but only one thread could be active at setup/teardown time. However, in practice there is
         * only one thread using glib anyhow, so a standard mutex is fine.
         */
        std::mutex setupTeardownMutex;
        GStreamerItems* streamerData = nullptr;

        std::shared_ptr<AudioController::Impl> controller;
        std::shared_ptr<MusicCollection> collection;

        ProviderRepository providerRepository;
        std::shared_ptr<SongProvider> provider;
        SelectionSource currentMode;

        bool isPlaying;

        void change_pipeline_state(GstState newState);

        friend gboolean on_bus_message(GstBus* bus, GstMessage* message, gpointer user_data);

        SongInfo currentSong;

    public:
        AudioPlayer(std::shared_ptr<AudioController::Impl> controller, std::shared_ptr<MusicCollection> collection): controller(controller), providerRepository(collection), collection(collection) {
            provider = providerRepository.get_shuffle_provider(std::nullopt);
            currentMode = FULL;
        }

        void main_loop();

        // The "request..." methods may be called from other threads, and have concurrency protection
        void request_end_loop();
        void request_band(int bandId);
        void request_album(int albumId);
        void request_song(int songId);
        void request_year(int yearId);
        void request_full_shuffle();

        void request_toggle_band_lock();
        void request_toggle_album_lock();
        void request_toggle_song_lock();
        void request_toggle_year_lock();
        void request_toggle_location_lock();

        void request_location(int locationId);
        void request_toggle_play_pause();
        void request_next_song();
        void request_restart_song();
        void request_restart_selection();
        void request_toggle_selection_strategy();
        void request_double_shot();
        void request_block_party();

        // These methods may not be called directly by other threads, although they may be called
        // indirectly via a "request" function.
        void load_and_advance_song();
        void next_song();
        void restart_song();
        void restart_selection();
};
