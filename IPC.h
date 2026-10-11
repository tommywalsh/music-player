#pragma once

#include "AudioController.h"
#include "ConcurrentQueue.h"


#include "gio/gio.h"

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
    void on_play_state_change(bool isPlaying) {
    //    std::cout << "UI learned about playstate change " << psInfo << "\n";
    }
};

enum IPCCommandType {
    NOOP,
    IQUIT
};


struct IPCCommand {
    IPCCommandType type;
    std::any data;

    IPCCommand(IPCCommandType type) : type(type) {}

    template<typename DataType>
    IPCCommand(IPCCommandType type, DataType d) : type(type), data(d) {}
};


class IPCControllerAPI {
    friend class IPCController;
    private:
        ConcurrentQueue<IPCCommand>& queue;

    protected:
        IPCControllerAPI(ConcurrentQueue<IPCCommand>& queue): queue(queue) {}

    public:
        // API callable from other threads
        void request_quit();
};

class IPCController {
    private:
        AudioControllerAPI& audioApi;
        IPCAudioAnnouncementReceiver receiver;
        ConcurrentQueue<IPCCommand> queue;
        GMainLoop* loop = nullptr;
        IPCControllerAPI api;

    public:
        IPCController(AudioControllerAPI& audioApi) : audioApi(audioApi), api(IPCControllerAPI(queue)) {}
        IPCControllerAPI& get_api() {return api;}
        void main_loop();
        void process_requests();

        void request_play_pause();
};
