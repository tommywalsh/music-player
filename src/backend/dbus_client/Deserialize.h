#pragma once

#include "backend.h"
#include "glib.h"


std::vector<PropValue> to_prop_value_list(GVariant* val);

bool to_playback_status(GVariant* val);

PlayMode to_playmode(GVariant* val);

SongInfo to_song_info(GVariant* val);

std::vector<SongInfo> to_song_info_list(GVariant* val);
