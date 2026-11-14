#include "Deserialize.h"
#include "backend.h"
#include "glib.h"
#include "common/utils/utils.h"

#include <cassert>
#include <map>

PropValue to_prop_value(GVariant* val) {
    PropValue pv;
    gchar* textChars;
    g_variant_get(val, "(xs)", &pv.id, &textChars);
    pv.text = UnicodeString::from_utf8_char(textChars);
    g_free(textChars);
    return pv;
}


std::vector<PropValue> to_prop_value_list(GVariant* val) {
    GVariantIter it;
    g_variant_iter_init(&it, val);
    std::vector<PropValue> pvs;
    while(auto item = g_variant_iter_next_value(&it)) {
        pvs.push_back(to_prop_value(item));
    }
    return pvs;
}


UnicodeString to_string(GVariant* val) {
    auto strChars = g_variant_get_string(val, nullptr);
    return UnicodeString::from_utf8_char(strChars);
}

int to_int(GVariant* val) {
    return g_variant_get_int64(val);
}

bool to_bool(GVariant* val) {
    return g_variant_get_boolean(val);
}

std::map<UnicodeString, GVariant*> get_property_map(GVariant* val) {
    GVariantIter it;
    g_variant_iter_init(&it, val);

    std::map<UnicodeString, GVariant*> propertyMap;
    while (auto item = g_variant_iter_next_value(&it)) {
        char* nameChars;
        GVariant* itemValue;
        g_variant_get(item, "(sv)", &nameChars, &itemValue);
        auto name = UnicodeString::from_utf8_char(nameChars);
        g_free(nameChars);
        propertyMap[name] = itemValue;
    }
    return propertyMap;
}

bool to_playback_status(GVariant* val) {
    auto propertyMap = get_property_map(val);
    return to_bool(propertyMap["isPlaying"_us]);
}


SongInfo to_song_info(GVariant* val) {
    auto propertyMap = get_property_map(val);

    SongInfo si;
    si.song.id = to_int(propertyMap["songId"_us]);
    si.song.text = to_string(propertyMap["songName"_us]);
    si.uri = to_string(propertyMap["uri"_us]);
    si.bandInfo.band.id = to_int(propertyMap["bandId"_us]);
    si.bandInfo.band.text = to_string(propertyMap["bandName"_us]);
    if (propertyMap.contains("primaryLocationId"_us)) {
        auto id = to_int(propertyMap["primaryLocationId"_us]);
        auto name = to_string(propertyMap["primaryLocationName"_us]);
        si.bandInfo.primaryLocation = PropValue(id, name);
    }
    if (propertyMap.contains("albumId"_us)) {
        auto id = to_int(propertyMap["albumId"_us]);
        auto name = to_string(propertyMap["albumName"_us]);
        if (propertyMap.contains("trackNumber"_us)) {
            auto trackNum = to_int(propertyMap["trackNumber"_us]);
            si.albumInfo = AlbumSongInfo(id, name, trackNum);
        } else {
            si.albumInfo = AlbumSongInfo(id, name);
        }
    }
    if (propertyMap.contains("yearId"_us)) {
        auto id = to_int(propertyMap["yearId"_us]);
        auto name = to_string(propertyMap["yearName"_us]);
        si.year = PropValue(id, name);
    }

    return si;
}

std::vector<SongInfo> to_song_info_list(GVariant* val) {
    GVariantIter it;
    g_variant_iter_init(&it, val);
    std::vector<SongInfo> sis;
    while(auto item = g_variant_iter_next_value(&it)) {
        sis.push_back(to_song_info(item));
    }
    return sis;
}

SelectionSource to_lock_type(GVariant* val) {
    static std::map<UnicodeString, SelectionSource> stringToType {
        {"NONE"_us, NONE},
        {"FULL"_us, FULL},
        {"BAND"_us, BAND},
        {"ALBUM"_us, ALBUM},
        {"YEAR"_us, YEAR},
        {"SONG"_us, SONG},
        {"LOCATION"_us, LOCATION},
        {"SPECIAL"_us, SPECIAL}
    };

    return stringToType[to_string(val)];
}

SelectionStrategy to_selection_strategy(GVariant* val) {
    auto strategyName = to_string(val);
    return (strategyName == "SHUFFLE"_us) ? SHUFFLE : SEQUENTIAL;
}

PlayMode to_playmode(GVariant* val) {
    auto propertyMap = get_property_map(val);

    auto lockId = to_int(propertyMap["lockId"_us]);
    auto lockName = to_string(propertyMap["lockName"_us]);

    PlayMode pm;
    pm.lockItem = PropValue(lockId, lockName);
    pm.lockType = to_lock_type(propertyMap["lockType"_us]);
    pm.strategy = to_selection_strategy(propertyMap["selectionStrategy"_us]);
    pm.canChangeStrategy = to_bool(propertyMap["canChangeStrategy"_us]);
    return pm;
}
