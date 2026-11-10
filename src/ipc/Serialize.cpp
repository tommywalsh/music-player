#include "Serialize.h"

#include <map>

const UnicodeString s_int = "x"_us;
const UnicodeString s_str = "s"_us;
const UnicodeString s_bool = "b"_us;

const UnicodeString s_obj(std::initializer_list<UnicodeString> subTypes) {
    UnicodeString rep = "("_us;
    for (auto subType: subTypes) {
        rep += subType;
    }
    rep += ")"_us;
    return rep;
}
const UnicodeString s_pv = s_obj({s_int, s_str});

// DBUS does not have a "maybe" type, so we just use the given type, but with a sentinal "null-like" value
const UnicodeString s_maybe(const UnicodeString subType) {
    return subType;
}
const UnicodeString s_bi = s_obj({s_pv, s_maybe(s_pv)});
const UnicodeString s_asi = s_obj({s_pv, s_maybe(s_int)});
const UnicodeString s_si = s_obj({s_pv, s_bi, s_maybe(s_asi), s_maybe(s_pv), s_str});
const UnicodeString s_pm = s_obj({s_str, s_bool, s_pv, s_bool});
const UnicodeString AUDIO_STATUS_TYPESPEC = s_obj({s_si, s_bool, s_pm});

GVariant* fromString(const UnicodeString& str) {
    return g_variant_new_string(str.to_utf8_string().c_str());
}

GVariant* fromInt(gint64 val) {
    return g_variant_new_int64(val);
}

GVariant* fromBool(gboolean val) {
    return g_variant_new_boolean(val);
}

GVariant* fromOptionalInt(std::optional<int> val) {
    if (val) {
        return fromInt(*val);
    } else {
        return fromInt(-1);
    }
}

GVariant* fromSelectionSource(SelectionSource ss) {
    static const std::map<SelectionSource, UnicodeString> valToStr{
        {NONE, "None"_us},
        {FULL, "Full"_us},
        {BAND, "Band"_us},
        {ALBUM, "Album"_us},
        {YEAR, "Year"_us},
        {SONG, "Song"_us},
        {LOCATION, "Location"_us},
        {SPECIAL, "Special"_us}
    };
    UnicodeString str = valToStr.at(ss);
    return fromString(str);
}

GVariant* fromPropValue(const PropValue& pv) {
    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE(s_pv.to_utf8_string().c_str()));
    g_variant_builder_add_value(&builder, fromInt(pv.id));
    g_variant_builder_add_value(&builder, fromString(pv.text));
    return g_variant_builder_end(&builder);
}

const PropValue EMPTY_PV{-1, ""_us};

GVariant* fromOptionalPV(const std::optional<PropValue>& maybePV) {
    if (maybePV) {
        return fromPropValue(*maybePV);
    } else {
        return fromPropValue(EMPTY_PV);
    }
}

GVariant* fromAlbumSongInfo(const AlbumSongInfo& albumSongInfo) {
    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE(s_asi.to_utf8_string().c_str()));
    g_variant_builder_add_value(&builder, fromPropValue(albumSongInfo.album));
    g_variant_builder_add_value(&builder, fromOptionalInt(albumSongInfo.trackNumber));
    return g_variant_builder_end(&builder);
}

const AlbumSongInfo EMPTY_ASI{ EMPTY_PV, -1 };

GVariant* fromOptionalAlbumSongInfo(const std::optional<AlbumSongInfo>& maybeASI) {
    if (maybeASI) {
        return fromAlbumSongInfo(*maybeASI);
    } else {
        return fromAlbumSongInfo(EMPTY_ASI);
    }
}


GVariant* fromBandInfo(const BandInfo& bandInfo) {
    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE(s_bi.to_utf8_string().c_str()));
    g_variant_builder_add_value(&builder, fromPropValue(bandInfo.band));
    g_variant_builder_add_value(&builder, fromOptionalPV(bandInfo.primaryLocation));
    return g_variant_builder_end(&builder);
}

GVariant* fromSongInfo(const SongInfo& songInfo) {
    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE(s_si.to_utf8_string().c_str()));
    g_variant_builder_add_value(&builder, fromPropValue(songInfo.song));
    g_variant_builder_add_value(&builder, fromBandInfo(songInfo.bandInfo));
    g_variant_builder_add_value(&builder, fromOptionalAlbumSongInfo(songInfo.albumInfo));
    g_variant_builder_add_value(&builder, fromOptionalPV(songInfo.year));
    g_variant_builder_add_value(&builder, fromString(songInfo.uri));
    return g_variant_builder_end(&builder);
}

GVariant* fromProviderMode(const ProviderMode& mode) {
    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE(s_pm.to_utf8_string().c_str()));
    g_variant_builder_add_value(&builder, fromSelectionSource(mode.lockType));
    g_variant_builder_add_value(&builder, fromBool(mode.strategy == SHUFFLE));
    g_variant_builder_add_value(&builder, fromPropValue(mode.lockItem));
    g_variant_builder_add_value(&builder, fromBool(mode.canChangeStrategy));
    return g_variant_builder_end(&builder);
}

GVariant* serialize_audio_status(const AudioStatus& status) {
    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE(AUDIO_STATUS_TYPESPEC.to_utf8_string().c_str()));
    g_variant_builder_add_value(&builder, fromSongInfo(status.currentSong));
    g_variant_builder_add_value(&builder, fromBool(status.isPlaying));
    g_variant_builder_add_value(&builder, fromProviderMode(status.providerMode));
    return g_variant_builder_end(&builder);
}
