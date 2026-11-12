#include "turbo.h"
#include "UITurbo.h"

#include "backend/backend.h"


struct UIController::Impl {
    std::shared_ptr<AudioApi> audioApi;
    std::shared_ptr<CollectionApi> collectionApi;
    Impl(std::shared_ptr<AudioApi> audioApi, std::shared_ptr<CollectionApi> collectionApi):
        audioApi(audioApi),
        collectionApi(collectionApi)
        {}
};


void UIController::API::on_song_change(const SongInfo& songInfo) {
    update_current_song(songInfo);
}
void UIController::API::on_mode_change(PlayMode mode) {
    update_mode(mode);
}
void UIController::API::on_play_state_change(bool isPlaying) {
    update_play_state(isPlaying);
}


void UIController::run_main_loop() {
    std::shared_ptr<API> api = get_api();
    impl->audioApi->register_announcer(api);
    do_ui_main(impl->audioApi, impl->collectionApi);
    impl->audioApi->unregister_announcer(api);
}

void UIController::request_quit_main_loop() {
    end_ui_main();
}

std::shared_ptr<UIController::API> UIController::get_api() {
    return std::make_shared<UIController::API>();
}


UIController::UIController(std::shared_ptr<AudioApi> audioApi, std::shared_ptr<CollectionApi> collectionApi):
    impl(std::make_unique<UIController::Impl>(audioApi, collectionApi))
    {}
UIController::~UIController() = default;
