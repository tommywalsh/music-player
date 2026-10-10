#include "UIController.h"
#include "UITurbo.h"

void UIController::main_loop() {

    audioApi.register_announcer(&receiver);

    do_ui_main(audioApi);

    audioApi.unregister_announcer(&receiver);

}

void AudioAnnouncementReceiver::on_song_change(std::string songInfo) {
    shouldUpdateUI.store(true);
}

void AudioAnnouncementReceiver::on_mode_change(std::string modeInfo) {
    shouldUpdateUI.store(true);
}

void AudioAnnouncementReceiver::on_play_state_change(std::string psInfo) {
    shouldUpdateUI.store(true);
}
