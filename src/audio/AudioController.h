#pragma once
/*
 * This file contains implementation details for the AudioController, which is only of interest to other code in the
 * "audio" subdirectory. The public-facing API can be found in "audio.h".
 */
#include "audio.h"
#include "utils/utils.h"

#include <set>
#include <memory>

struct AudioController::Impl {
    std::shared_ptr<ConcurrentQueue> queue;
    std::set<std::shared_ptr<AudioListener>> listeners;
    std::shared_ptr<SharedStorage<AudioStatus>> status;

    Impl();
    void react_to_play_state_change(bool isPlaying);
    void react_to_song_change(const SongInfo& songInfo);
    void react_to_mode_change(ProviderMode providerMode);
};
