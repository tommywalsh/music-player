#pragma once

#include "ipc.h"
#include "dbus.h"
#include "utils/utils.h"

/**
 * This file gives IPC-specific implementation details. No code outside of the IPC directory should ever see this.
 */

class ApiImpl: public IPCController::API {
    private:
        std::shared_ptr<ConcurrentQueue> queue;

    public:
        ApiImpl(std::shared_ptr<ConcurrentQueue> queue): queue(queue) {}

        void end_main_loop();

        void on_song_change(const SongInfo& songInfo);
        void on_mode_change(std::string modeInfo);
        void on_play_state_change(bool isPlaying);
};


struct IPCControllerImpl {
    std::shared_ptr<AudioController::API> audioApi;
    std::shared_ptr<ConcurrentQueue> queue;
    DBSession session;

    IPCControllerImpl(std::shared_ptr<AudioController::API> audioApi);
    void main_loop();

    std::shared_ptr<ApiImpl> get_api();
    void process_requests();
};
