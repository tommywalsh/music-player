#include "ipc.h"
#include "IPC_impl.h"
#include "dbus.h"
#include "utils/utils.h"

namespace{
    const int IQUIT = 1;
}


void ApiImpl::end_main_loop() {
    queue->push(GenericMessage(IQUIT));
}


void ApiImpl::on_song_change(std::string songInfo) {
    log() << "Got song change: " << songInfo << "\n";
}
void ApiImpl::on_mode_change(std::string modeInfo) {
    log() << "Got mode change: " << modeInfo << "\n";
}
void ApiImpl::on_play_state_change(bool isPlaying) {
    log() << "Got play state change: " << isPlaying << "\n";
}


IPCController::Impl::Impl(std::shared_ptr<AudioController::API> audioApi):
    audioApi(audioApi),
    queue(std::make_shared<ConcurrentQueue>())
    {}


    std::shared_ptr<ApiImpl> IPCController::Impl::get_api() {
    return std::make_shared<ApiImpl>(queue);
}


void IPCController::Impl::main_loop() {
    auto listener = get_api();
    audioApi->register_announcer(listener);
    dbusLoopData = dbus_setup_loop(this);
    dbus_run_main_loop(dbusLoopData);
    dbus_cleanup_loop(dbusLoopData);
    audioApi->unregister_announcer(listener);
}


// TODO: Does this belong here?
void IPCController::Impl::process_requests() {
    GenericMessage command{0};
    while(queue->try_pop(command)) {
        switch(command.type) {
            case IQUIT:
                dbus_request_loop_end(dbusLoopData);
                break;
        }
    }
}


void IPCController::main_loop() {
    impl->main_loop();
}


std::shared_ptr<IPCController::API> IPCController::get_api() {
    return impl->get_api();
}


IPCController::IPCController(std::shared_ptr<AudioController::API> audioApi):  impl(std::make_unique<Impl>(audioApi)) {}


IPCController::~IPCController() = default;
