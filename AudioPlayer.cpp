#include "AudioPlayer.h"
#include <gst/gst.h>
#include <mutex>
#include <atomic>

#include <iostream>

struct GStreamerItems {
    GMainLoop* loop = nullptr;
    GstElement* pipeline = nullptr;
    GstBus* bus = nullptr;
    gulong finishCallbackId = 0;
};

std::atomic<bool> shouldProcessMessages{true};

gboolean on_bus_message(GstBus* bus, GstMessage* message, gpointer user_data) {
    if (!shouldProcessMessages.load()) return false;

    AudioPlayer* player = static_cast<AudioPlayer*>(user_data);
    if (GST_MESSAGE_SRC(message) == GST_OBJECT(player->streamerData->pipeline)) {
        if (GST_MESSAGE_TYPE(message) == GST_MESSAGE_STATE_CHANGED) {
            GstState oldState, newState, pendingState;
            gst_message_parse_state_changed (message, &oldState, &newState, &pendingState);
            // TODO: Actually announce this
            // player->announce_play_state_change(newState == GST_STATE_PLAYING);
            // std::cout << GST_MESSAGE_TYPE(message) << ": " << GST_MESSAGE_TYPE_NAME(message) << "   (old, new, pending) = (" << oldState << "," << newState << "," << pendingState << ")\n";
        }
    }
    return true;
}

void on_about_to_finish(GstElement* pipeline, gpointer userdata) {
    // The player is about to finish playing a song. This is our change to load the next song.
    g_object_set(pipeline, "uri", "file:///net/vault.local/storage/media/music/mcotp/Linda Lindas/2026 - Gotta Get Out/01 - Gotta Get Out.mp3", NULL);
}

void AudioPlayer::main_loop() {
    {
        auto sd = new GStreamerItems();

        gst_init(NULL, NULL);
        sd->pipeline = gst_element_factory_make("playbin", "playbin");
        if (!sd->pipeline) {
            delete sd;
            return;
        }
        sd->finishCallbackId = g_signal_connect(sd->pipeline, "about-to-finish", G_CALLBACK(on_about_to_finish), this);
        g_object_set(sd->pipeline, "uri", "file:///net/vault.local/storage/media/music/mcotp/Linda Lindas/2026 - Gotta Get Out/08 - Break.mp3", NULL);
        g_object_set(sd->pipeline, "flags", 0x2, NULL);
        gst_element_set_state(sd->pipeline, GST_STATE_PLAYING);

        sd->loop = g_main_loop_new(NULL, FALSE);

        sd->bus = gst_element_get_bus(sd->pipeline);
        gst_bus_add_watch(sd->bus, on_bus_message, this);

        // Now that the setup is completed, store the pointer to enable other threads to use it
        std::lock_guard setupLock{setupTeardownMutex};
        streamerData = sd;
    }

    // It's safe for us to access the shared pointer here without the mutex
    g_main_loop_run(streamerData->loop);
    shouldProcessMessages.store(false);

    g_signal_handler_disconnect(streamerData->pipeline, streamerData->finishCallbackId);

    GStreamerItems* sd = nullptr;
    {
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

void AudioPlayer::request_end_loop() {
    std::lock_guard lock{setupTeardownMutex};
    if (streamerData->loop) {
        g_main_loop_quit(streamerData->loop);
    }
}

void AudioPlayer::change_pipeline_state(GstState newState) {
    std::lock_guard lock{setupTeardownMutex};
    if (streamerData->pipeline) {
        gst_element_set_state(streamerData->pipeline, newState);
    }
}

void AudioPlayer::request_pause() {
    change_pipeline_state(GST_STATE_PAUSED);
}

void AudioPlayer::request_play() {
    change_pipeline_state(GST_STATE_PLAYING);
}
