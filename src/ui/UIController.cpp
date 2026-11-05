#include "ui.h"
#include "UITurbo.h"
#include "audio.h"
#include "utils.h"


struct UIController::Impl {
    std::shared_ptr<AudioController::API> audioApi;
    Impl(std::shared_ptr<AudioController::API> api):
        audioApi(api)
        {}
};


void UIController::API::on_song_change(const SongInfo& songInfo) {
    update_current_song(songInfo);
}
void UIController::API::on_mode_change(ProviderMode mode) {
    update_mode(mode);
}
void UIController::API::on_play_state_change(bool isPlaying) {
    update_play_state(isPlaying);
}


void UIController::main_loop(std::shared_ptr<MusicCollection> collection) {
    std::shared_ptr<API> api = get_api();
    impl->audioApi->register_announcer(api);
    do_ui_main(impl->audioApi, collection);
    impl->audioApi->unregister_announcer(api);
}

void UIController::end_main_loop() {
    end_ui_main();
}

std::shared_ptr<UIController::API> UIController::get_api() {
    return std::make_shared<UIController::API>();
}


UIController::UIController(std::shared_ptr<AudioController::API> api):
    impl(std::make_unique<UIController::Impl>(api))
    {}
UIController::~UIController() = default;
