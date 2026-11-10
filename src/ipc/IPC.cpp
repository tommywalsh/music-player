#include "ipc.h"

#include "IPC_impl.h"
#include "dbus.h"

#include "utils/utils.h"
#include <mutex>

void ApiImpl::set_controller(IPCControllerImpl* controller) {
    std::lock_guard lock{setupTeardownMutex};
    this->controller = controller;
}

void ApiImpl::clear_controller() {
    std::lock_guard lock{setupTeardownMutex};
    this->controller = nullptr;
}


void ApiImpl::end_main_loop() {
    std::lock_guard lock{setupTeardownMutex};
    log() << "Maybe ending main loop" << std::endl;
    if (controller) {
        log() << "Ending main loop" << std::endl;
        controller->end_main_loop();
    }
}


void ApiImpl::on_song_change(const SongInfo& songInfo) {
    log() << "Got song change: " << songInfo.song.text.to_utf8_string() << "\n";
}
void ApiImpl::on_mode_change(ProviderMode mode) {
    log() << "Got mode change: " << mode.lockType << "\n";
}
void ApiImpl::on_play_state_change(bool isPlaying) {
    log() << "Got play state change: " << isPlaying << "\n";
}


IPCControllerImpl::IPCControllerImpl(std::shared_ptr<AudioController::API> audioApi):
    audioApi(audioApi),
    ipcApi(std::make_shared<ApiImpl>()),
    session(get_standard_dbus_config(this))
    {
        ipcApi->set_controller(this);
    }

std::shared_ptr<ApiImpl> IPCControllerImpl::get_api() {
    return ipcApi;
}


void IPCControllerImpl::main_loop() {
    auto listener = get_api();
    audioApi->register_announcer(listener);
    session.run();
    ipcApi->clear_controller();
    audioApi->unregister_announcer(listener);
}


void IPCControllerImpl::end_main_loop() {
    session.request_stop();
}


void IPCController::main_loop() {
    impl->main_loop();
}


std::shared_ptr<IPCController::API> IPCController::get_api() {
    return impl->get_api();
}


IPCController::IPCController(std::shared_ptr<AudioController::API> audioApi):  impl(std::make_unique<IPCControllerImpl>(audioApi)) {}


IPCController::~IPCController() = default;
