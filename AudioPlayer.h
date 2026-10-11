#pragma once

#include <optional>
#include <mutex>
#include <gst/gst.h>

#include "AudioController.h"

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

        AudioController& controller;

        void change_pipeline_state(GstState newState);

        friend gboolean on_bus_message(GstBus* bus, GstMessage* message, gpointer user_data);
    public:
        AudioPlayer(AudioController& controller): controller(controller) {}
        void main_loop();

        void request_end_loop();
        void request_play();
        void request_pause();
};
