#pragma once

#include "audio/audio.h"
#include "collection/collection.h"
#include "utils/utils.h"

#include "glib.h"

GVariant* from_string(const UnicodeString& str);
GVariant* from_int(int value);
GVariant* from_bool(bool value);
GVariant* from_named_string(const UnicodeString& name, const UnicodeString& value);
GVariant* from_named_int(const UnicodeString& name, int value);
GVariant* from_named_bool(const UnicodeString& name, bool value);
GVariant* from_playback_status(bool isPlaying);
GVariant* from_playmode(const ProviderMode& mode);
GVariant* from_song_info(const SongInfo& songInfo);
GVariant* from_song_info_list(const std::vector<SongInfo>& songInfo);
GVariant* from_pv_list(const std::vector<PropValue>& pvList);
GVariant* dummy_song_metadata();
