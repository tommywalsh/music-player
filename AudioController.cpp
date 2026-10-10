#include "AudioController.h"

#include <algorithm>


#include <iostream>

void AudioControllerAPI::quit() {
    queue.push(AudioControllerCommand(QUIT));
}

void AudioControllerAPI::toggle_play_pause() {
    queue.push(AudioControllerCommand(TOGGLE_PLAY_PAUSE));
}

void AudioControllerAPI::change_mode(std::string mode) {
    queue.push(AudioControllerCommand(CHANGE_MODE, mode));
}

void AudioControllerAPI::register_announcer(AudioControllerAnnouncer* announcer) {
    queue.push(AudioControllerCommand(REGISTER_ANNOUNCER, announcer));
}

void AudioControllerAPI::unregister_announcer(AudioControllerAnnouncer* announcer) {
    queue.push(AudioControllerCommand(UNREGISTER_ANNOUNCER, announcer));
}

AudioStatus AudioControllerAPI::get_status() {
    auto ptr = pStatus.load(std::memory_order_acquire);
    return *ptr;
}

void AudioControllerAPI::set_status(const AudioStatus& status) {
    auto ptr = std::make_shared<AudioStatus>(status);
    pStatus.store(ptr, std::memory_order_release);
}


void AudioController::toggle_play_pause() {
    auto newState = status.playState == "PLAY" ? "PAUSE" : "PLAY";
    status.playState = newState;
    announce_play_state();
}

void AudioController::set_mode(std::string newMode) {
    status.mode = newMode;
    announce_mode();
}

void AudioController::main_loop() {
    while (true) {
        auto command = commandQueue.pop();
        switch (command.type) {
            case QUIT:
                std::cout << "Audio Controller: Received quit request, now stopping.\n";
                return;
            case TOGGLE_PLAY_PAUSE:
                std::cout << "Audio Controller: Received play/pause request, now toggling.\n";
                toggle_play_pause();
                break;
            case CHANGE_MODE:
                std::cout << "Audio Controller: Received mode request, now changing modes.\n";
                set_mode(std::any_cast<std::string>(command.data));
                break;
            case REGISTER_ANNOUNCER:
                announcers.insert(std::any_cast<AudioControllerAnnouncer*>(command.data));
                break;
            case UNREGISTER_ANNOUNCER:
                announcers.erase(std::any_cast<AudioControllerAnnouncer*>(command.data));
                break;
            default:
                // do nothing yet
                break;
        }
    }
}

AudioControllerAPI& AudioController::get_api() {
    return api;
}

void AudioController::announce_song() {
    std::for_each(announcers.begin(), announcers.end(), [](auto a) {a->on_song_change("foo");});
}
void AudioController::announce_mode() {
    api.set_status(status);
    std::for_each(announcers.begin(), announcers.end(), [&](auto a) {a->on_mode_change(status.mode);});
}
void AudioController::announce_play_state() {
    api.set_status(status);
    std::for_each(announcers.begin(), announcers.end(), [&](auto a) {a->on_play_state_change(status.playState);});
}
