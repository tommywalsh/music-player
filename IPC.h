#pragma once

#include "AudioController.h"

// TODO: remove this after making a real receiver
//#include <iostream>

// TODO: Make this a real receiver!
class IPCAudioAnnouncementReceiver : public AudioControllerAnnouncer {
  public:
    void on_song_change(std::string songInfo) {
//        std::cout << "UI learned about song change " << songInfo << "\n";
    }
    void on_mode_change(std::string modeInfo) {
  //      std::cout << "UI learned about mode change " << modeInfo << "\n";
    }
    void on_play_state_change(std::string psInfo) {
    //    std::cout << "UI learned about playstate change " << psInfo << "\n";
    }
};

class IPCController {
    private:
        AudioControllerAPI& audioApi;
        IPCAudioAnnouncementReceiver receiver;
    public:
        IPCController(AudioControllerAPI& audioApi) : audioApi(audioApi) {}
        void main_loop();
};
