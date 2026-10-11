#pragma once


#include "AudioController.h"

class AudioAnnouncementReceiver : public AudioControllerAnnouncer {
  public:
    void on_song_change(std::string songInfo);
    void on_mode_change(std::string modeInfo);
    void on_play_state_change(bool isPlaying);
};

class UIController {
    private:
        AudioControllerAPI& audioApi;
        AudioAnnouncementReceiver receiver;
    public:
        UIController(AudioControllerAPI& audioApi) : audioApi(audioApi) {}
        void main_loop();
};
