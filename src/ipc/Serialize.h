#pragma once

#include "utils/utils.h"
#include "audio/audio.h"
#include "glib.h"


extern const UnicodeString AUDIO_STATUS_TYPESPEC;

GVariant* serialize_audio_status(const AudioStatus& status);
