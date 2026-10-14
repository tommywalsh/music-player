#pragma once

#include <atomic>
#include "audio/audio.h"

extern std::atomic<bool> shouldUpdateUI;
void do_ui_main(std::shared_ptr<AudioController::API> api);
void end_ui_main();

void update_play_mode(bool isPlaying);
void update_current_song(const SongInfo& songInfo);
