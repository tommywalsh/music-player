#pragma once

#include <atomic>
#include "backend/backend.h"

extern std::atomic<bool> shouldUpdateUI;
void do_ui_main(std::shared_ptr<AudioApi> api, std::shared_ptr<CollectionApi> collection);
void end_ui_main();

void update_play_state(bool isPlaying);
void update_current_song(const SongInfo& songInfo);
void update_mode(const PlayMode& mode);
