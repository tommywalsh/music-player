#ifndef UI_CONTROLLER_H
#define UI_CONTROLLER_H

#include "AudioController.h"

// TODO: remove this after making a real receiver
#include <iostream>

// TODO: Make this a real receiver!
class AudioAnnouncementReceiver : public AudioControllerAnnouncer {
  public:
    void on_song_change(std::string songInfo) {
        std::cout << "IPC learned about song change " << songInfo << "\n";
    }
    void on_mode_change(std::string modeInfo) {
        std::cout << "IPC learned about mode change " << modeInfo << "\n";
    }
    void on_play_state_change(std::string psInfo) {
        std::cout << "IPC learned about playstate change " << psInfo << "\n";
    }
};

class UIController {
    private:
        AudioControllerAPI& audioApi;
        AudioAnnouncementReceiver receiver;
    public:
        UIController(AudioControllerAPI& audioApi) : audioApi(audioApi) {}
        void main_loop();
};

#endif
