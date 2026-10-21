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
         */
        std::mutex setupTeardownMutex;
        GStreamerItems* streamerData = nullptr;

        std::shared_ptr<AudioController::Impl> controller;

        // Should this be on the controller side?
        ProviderRepository providerRepository;
        std::shared_ptr<SongProvider> provider; // TODO: Must allow replacement to various providers

        bool isPlaying;

        void change_pipeline_state(GstState newState);

        friend gboolean on_bus_message(GstBus* bus, GstMessage* message, gpointer user_data);

        SongInfo currentSong;

    public:
        AudioPlayer(std::shared_ptr<AudioController::Impl> controller, MusicCollection& collection): controller(controller), providerRepository(collection) {
            provider = providerRepository.get_shuffle_provider();
        }

        void main_loop();

        // The "request..." methods may be called from other threads, and have concurrency protection
        void request_end_loop();
        void request_toggle_play_pause();
        void request_next_song();
        void request_mode_change(PlayMode mode);

        // These methods may not be called directly by other threads, although they may be called
        // via a "request" function.
        void load_and_advance_song();
};
