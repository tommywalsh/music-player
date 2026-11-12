#include "Serialization.h"

#include "backend/backend.h"
#include "common/utils/utils.h"

#include "glib.h"


GVariant* from_string(const UnicodeString& str) {
    return g_variant_new_string(str.to_utf8_string().c_str());
}

GVariant* from_int(int value) {
    return g_variant_new_int64(value);
}

GVariant* from_bool(bool value) {
    return g_variant_new_boolean(value);
}

GVariant* from_named_string(const UnicodeString& name, const UnicodeString& value) {
    GVariantBuilder builder;
    g_variant_builder_init(&builder, g_variant_type_new("(sv)"));
    g_variant_builder_add_value(&builder, from_string(name));
    g_variant_builder_add_value(&builder, g_variant_new_variant(from_string(value)));
    return g_variant_builder_end(&builder);
}

GVariant* from_named_int(const UnicodeString& name, int value) {
    GVariantBuilder builder;
    g_variant_builder_init(&builder, g_variant_type_new("(sv)"));
    g_variant_builder_add_value(&builder, from_string(name));
    g_variant_builder_add_value(&builder, g_variant_new_variant(from_int(value)));
    return g_variant_builder_end(&builder);
}

GVariant* from_named_bool(const UnicodeString& name, bool value) {
    GVariantBuilder builder;
    g_variant_builder_init(&builder, g_variant_type_new("(sv)"));
    g_variant_builder_add_value(&builder, from_string(name));
    g_variant_builder_add_value(&builder, g_variant_new_variant(from_bool(value)));
    return g_variant_builder_end(&builder);
}


GVariant* from_playback_status(bool isPlaying) {
    GVariantBuilder builder;
    g_variant_builder_init(&builder, g_variant_type_new("a(sv)"));
    g_variant_builder_add_value(&builder, from_named_bool("isPlaying"_us, isPlaying));
    return g_variant_builder_end(&builder);
}

#include <map>

GVariant* from_lock_type(const UnicodeString& name, SelectionSource lockType) {
    static std::map<SelectionSource, UnicodeString> typeToString{
        {NONE, "NONE"_us},
        {FULL, "FULL"_us},
        {BAND, "BAND"_us},
        {ALBUM, "ALBUM"_us},
        {YEAR, "YEAR"_us},
        {SONG, "SONG"_us},
        {LOCATION, "LOCATION"_us},
        {SPECIAL, "SPECIAL"_us}
    };
    return from_named_string(name, typeToString.at(lockType));
}


GVariant* from_selection_strategy(const UnicodeString& name, SelectionStrategy strategy) {
    UnicodeString val = (strategy == SHUFFLE) ? "SHUFFLE"_us : "SEQUENTIAL"_us;
    return from_named_string(name, val);
}


GVariant* from_playmode(const PlayMode& mode) {
    GVariantBuilder builder;
    g_variant_builder_init(&builder, g_variant_type_new("a(sv)"));
    g_variant_builder_add_value(&builder, from_lock_type("lockType"_us, mode.lockType));
    g_variant_builder_add_value(&builder, from_selection_strategy("selectionStrategy"_us, mode.strategy));
    g_variant_builder_add_value(&builder, from_named_int("lockId"_us, mode.lockItem.id));
    g_variant_builder_add_value(&builder, from_named_string("lockName"_us, mode.lockItem.text));
    g_variant_builder_add_value(&builder, from_named_bool("canChangeStrategy"_us, mode.canChangeStrategy));
    return g_variant_builder_end(&builder);
}


GVariant* from_song_info(const SongInfo& songInfo) {
    GVariantBuilder builder;
    g_variant_builder_init(&builder, g_variant_type_new("a(sv)"));
    g_variant_builder_add_value(&builder, from_named_int("songId"_us, songInfo.song.id));
    g_variant_builder_add_value(&builder, from_named_string("songName"_us, songInfo.song.text));
    g_variant_builder_add_value(&builder, from_named_int("bandId"_us, songInfo.bandInfo.band.id));
    g_variant_builder_add_value(&builder, from_named_string("bandName"_us, songInfo.bandInfo.band.text));
    g_variant_builder_add_value(&builder, from_named_string("uri"_us, songInfo.uri));
    if (songInfo.bandInfo.primaryLocation) {
        g_variant_builder_add_value(&builder, from_named_int("primaryLocationId"_us, songInfo.bandInfo.primaryLocation->id));
        g_variant_builder_add_value(&builder, from_named_string("primaryLocationName"_us, songInfo.bandInfo.primaryLocation->text));
    }
    if (songInfo.albumInfo) {
        g_variant_builder_add_value(&builder, from_named_int("albumId"_us, songInfo.albumInfo->album.id));
        g_variant_builder_add_value(&builder, from_named_string("albumName"_us, songInfo.albumInfo->album.text));
        if (songInfo.albumInfo->trackNumber) {
            g_variant_builder_add_value(&builder, from_named_int("trackNumber"_us, *(songInfo.albumInfo->trackNumber)));
        }
    }
    if (songInfo.year) {
        g_variant_builder_add_value(&builder, from_named_int("yearId"_us, songInfo.year->id));
        g_variant_builder_add_value(&builder, from_named_string("yearName"_us, songInfo.year->text));
    }
    return g_variant_builder_end(&builder);
}

GVariant* from_song_info_list(const std::vector<SongInfo>& songInfos) {
    GVariantBuilder builder;
    g_variant_builder_init(&builder, g_variant_type_new("aa(sv)"));
    for (auto si: songInfos) {
        g_variant_builder_add_value(&builder, from_song_info(si));
    }
    return g_variant_builder_end(&builder);
}


GVariant* from_pv(const PropValue& pv) {
    GVariantBuilder builder;
    g_variant_builder_init(&builder, g_variant_type_new("(xs)"));
    g_variant_builder_add_value(&builder, from_int(pv.id));
    g_variant_builder_add_value(&builder, from_string(pv.text));
    return g_variant_builder_end(&builder);
}

GVariant* from_pv_list(const std::vector<PropValue>& pvList) {
    GVariantBuilder builder;
    g_variant_builder_init(&builder, g_variant_type_new("a(xs)"));
    for (auto pv: pvList) {
        g_variant_builder_add_value(&builder, from_pv(pv));
    }
    return g_variant_builder_end(&builder);
}

GVariant* dummy_song_metadata() {
    GVariantBuilder builder;
    g_variant_builder_init(&builder, g_variant_type_new("a{sv}"));
    return g_variant_builder_end(&builder);
}
