#include "AudioController.h"
#include "AudioPlayer.h"

#include <thread>
#include <algorithm>


void AudioControllerAPI::quit() {
    queue.push(AudioControllerCommand(QUIT));
}

void AudioControllerAPI::toggle_play_pause() {
    queue.push(AudioControllerCommand(TOGGLE_PLAY_PAUSE));
}

void AudioControllerAPI::next_song() {
    queue.push(AudioControllerCommand(NEXT_SONG));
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

void AudioController::set_play_status(bool isPlaying) {
    auto status = api.get_status();
    status.isPlaying = isPlaying;
    api.set_status(status);

}

void AudioController::next_song() {
    // TODO
}

void AudioController::set_mode(std::string newMode) {
    status.mode = newMode;
    announce_mode();
}

void AudioController::main_loop() {
    AudioPlayer player(*this);
    std::thread playerThread {[&]{player.main_loop();}};

    while (true) {
        auto command = commandQueue.pop();
        switch (command.type) {
            case QUIT:
                // TODO: interrupt player loop!
                player.request_end_loop();
                playerThread.join();
                return;
            case TOGGLE_PLAY_PAUSE:
                // TODO: Listen for announcements, rather than setting the playstate ourselves!
                if (status.isPlaying) {
                    player.request_pause();
                    status.isPlaying = false;
                } else {
                    player.request_play();
                    status.isPlaying = true;
                }
                announce_play_state();
                break;
            case NEXT_SONG:
                next_song();
                break;
            case CHANGE_MODE:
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
    std::for_each(announcers.begin(), announcers.end(), [&](auto a) {a->on_play_state_change(status.isPlaying);});
}
