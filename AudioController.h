#ifndef AUDIO_CONTROLLER_H
#define AUDIO_CONTROLLER_H

#include "ConcurrentQueue.h"
#include <any>
#include <set>
#include <atomic>
#include <memory>

// TODO: Remove after fixing datatypes of status
#include <string>

enum AudioControllerCommandType {
    QUIT,
    TOGGLE_PLAY_PAUSE,
    NEXT_SONG,
    CHANGE_MODE, // (needs additional data: which mode?)
    REGISTER_ANNOUNCER,
    UNREGISTER_ANNOUNCER
};


struct AudioControllerCommand {
    AudioControllerCommandType type;
    std::any data;

    AudioControllerCommand(AudioControllerCommandType type) : type(type) {}

    template<typename DataType>
    AudioControllerCommand(AudioControllerCommandType type, DataType d) : type(type), data(d) {}
};


struct AudioStatus {
    // TODO: fix these datatypes!
    std::string song;
    std::string mode;
    bool isPlaying;
};


class AudioControllerAnnouncer {
  public:
    virtual void on_song_change(std::string songInfo) = 0;  // TODO: change from string
    virtual void on_mode_change(std::string modeInfo) = 0;
    virtual void on_play_state_change(bool isPlaying) = 0;
};


class AudioControllerAPI {
    friend class AudioController;
    private:
        ConcurrentQueue<AudioControllerCommand>& queue;
        std::atomic<std::shared_ptr<AudioStatus>> pStatus;
    protected:
        AudioControllerAPI(ConcurrentQueue<AudioControllerCommand>& queue): queue(queue) {}
    public:
        // API callable from other threads
        void quit(); // ends main loop
        void toggle_play_pause();
        void next_song();
        void change_mode(std::string mode);
        AudioStatus get_status();
        void set_status(const AudioStatus& status);
        void register_announcer(AudioControllerAnnouncer* announcer);
        void unregister_announcer(AudioControllerAnnouncer* announcer);
};


class AudioController {
    private:
        ConcurrentQueue<AudioControllerCommand> commandQueue;
        std::set<AudioControllerAnnouncer*> announcers;
        AudioStatus status;
        AudioControllerAPI api;

        void announce_song();
        void announce_mode();
        void announce_play_state();

        void next_song();
        void set_mode(std::string newMode);
    public:
        AudioController(): api(commandQueue) {}
        void main_loop();
        AudioControllerAPI& get_api();
        void set_play_status(bool isPlaying);
};


#endif
