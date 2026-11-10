#pragma once

#include "ipc.h"
#include "dbus.h"

#include <memory>
#include <mutex>

/**
 * This file gives IPC-specific implementation details. No code outside of the IPC directory should ever see this.
 */

struct IPCControllerImpl;
class ApiImpl: public IPCController::API {
    private:
        std::mutex setupTeardownMutex;
        IPCControllerImpl* controller = nullptr;
    public:
        // These functions may only be called from the main IPC thread
        void set_controller(IPCControllerImpl* controller);
        void clear_controller();

        // All of these functions are safe to call from outside of the main IPC thread
        void end_main_loop();
        void on_song_change(const SongInfo& songInfo);
        void on_mode_change(ProviderMode mode);
        void on_play_state_change(bool isPlaying);
};


struct IPCControllerImpl {
    std::shared_ptr<AudioController::API> audioApi;
    std::shared_ptr<ApiImpl> ipcApi;
    DBSession session;

    IPCControllerImpl(std::shared_ptr<AudioController::API> audioApi);
    void main_loop();
    void end_main_loop();

    // API to functions that are safe to call from outside of the main loop thread
    std::shared_ptr<ApiImpl> get_api();
};
