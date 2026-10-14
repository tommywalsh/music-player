#pragma once

#include <experimental/propagate_const>
#include <memory>


struct AudioStatus {
    // TODO: fix these datatypes!
    //std::string song;
    //std::string mode;
    bool isPlaying = false;
};


class AudioListener {
  public:
    virtual void on_song_change(std::string songInfo) = 0;  // TODO: change from string
    virtual void on_mode_change(std::string modeInfo) = 0;
    virtual void on_play_state_change(bool isPlaying) = 0;
};



class AudioController {
    public:
        struct Impl;

    private:
        std::shared_ptr<Impl> impl;

    public:

        // API that may be safely called from other threads
        class API {
            public:
                virtual void end_main_loop() = 0;
                virtual void toggle_play_pause() = 0;
                virtual void next_song() = 0;

                virtual AudioStatus get_status() = 0;

                virtual void register_announcer(std::shared_ptr<AudioListener> announcer) = 0;
                virtual void unregister_announcer(std::shared_ptr<AudioListener> announcer) = 0;

        };

        // Object which can be used to access the threadsafe API. New object is created on each call.
        std::shared_ptr<API> get_api();

        AudioController();/*: commandQueue(std::make_shared<ConcurrentQueue>())*//*, api(commandQueue)*/ //{}
        ~AudioController();

        // Must be called on its own thread
        void main_loop();

};
