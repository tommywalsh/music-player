#include "ipc.h"
#include "IPC_impl.h"
#include "dbus.h"
#include "utils.h"

namespace{
    const int IQUIT = 1;
}


void ApiImpl::end_main_loop() {
    queue->push(GenericMessage(IQUIT));
}


void ApiImpl::on_song_change(const SongInfo& songInfo) {
    log() << "Got song change: " << songInfo.song.text.to_utf8_string() << "\n";
}
void ApiImpl::on_mode_change(PlayMode mode) {
    log() << "Got mode change: " << mode.major << "\n";
}
void ApiImpl::on_play_state_change(bool isPlaying) {
    log() << "Got play state change: " << isPlaying << "\n";
}


IPCControllerImpl::IPCControllerImpl(std::shared_ptr<AudioController::API> audioApi):
    audioApi(audioApi),
    queue(std::make_shared<ConcurrentQueue>()),
    session(get_standard_dbus_config(this))
    {}

std::shared_ptr<ApiImpl> IPCControllerImpl::get_api() {
    return std::make_shared<ApiImpl>(queue);
}


void IPCControllerImpl::main_loop() {
    auto listener = get_api();
    audioApi->register_announcer(listener);
    session.run();
    audioApi->unregister_announcer(listener);
}


// TODO: Does this belong here?
void IPCControllerImpl::process_requests() {
    GenericMessage command{0};
    while(queue->try_pop(command)) {
        switch(command.type) {
            case IQUIT:
                session.request_stop();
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


IPCController::IPCController(std::shared_ptr<AudioController::API> audioApi):  impl(std::make_unique<IPCControllerImpl>(audioApi)) {}


IPCController::~IPCController() = default;
