#include "DBusCollection.h"

#include "Deserialize.h"
#include "common/dbus_shared/generated/mcotp.h"
#include <bits/chrono.h>
#include <mutex>


void DBusCollection::load_band_cache_if_necessary() {
    bool mustLoad = false;
    {
        std::lock_guard lock{cache.changeMutex};
        mustLoad = cache.allBands.empty();
    }

    Collection* c = collection.load();
    if (c && mustLoad) {

        GVariant* resultPtr = nullptr;
        auto isSuccess = collection_call_get_all_bands_sync(collection, &resultPtr, nullptr, nullptr);
        if (isSuccess) {
            auto allBands = to_prop_value_list(resultPtr);
            g_variant_unref(resultPtr);

            std::map<UnicodeString, std::vector<PropValue>> prefixToBand;
            for (auto band: allBands) {
                auto prefix = band.text.codepoint_prefix(1);
                prefixToBand[prefix].push_back(band);
            }

            std::vector<UnicodeString> prefixes;
            for (auto entry: prefixToBand) {
                prefixes.push_back(entry.first);
            }

            {
                // Note: it's entirely possible that another thread has come along and set these values since the
                // check at the beginning of the function. That's not a problem though -- no harm in setting twice.
                std::lock_guard lock{cache.changeMutex};
                cache.allBands = std::move(allBands);
                cache.bandsForPrefix = std::move(prefixToBand);
                cache.bandPrefixes = std::move(prefixes);
            }
        }
    }
}

void DBusCollection::load_year_cache_if_necessary() {
    bool mustLoad = false;
    {
        std::lock_guard lock{cache.changeMutex};
        mustLoad = cache.years.empty();
    }

    Collection* c = collection.load();
    if (c && mustLoad) {

        GVariant* resultPtr = nullptr;
        auto isSuccess = collection_call_get_all_years_sync(collection, &resultPtr, nullptr, nullptr);
        if (isSuccess) {
            auto years = to_prop_value_list(resultPtr);
            g_variant_unref(resultPtr);
            {
                std::lock_guard lock{cache.changeMutex};
                cache.years = std::move(years);
            }
        }
    }
}


std::vector<PropValue> DBusCollection::get_all_bands() {
    load_band_cache_if_necessary();
    std::lock_guard lock{cache.changeMutex};
    return cache.allBands;
}


std::vector<PropValue> DBusCollection::get_bands_for_location(int locationId) {
    Collection* c = collection.load();
    if (c) {
        GVariant *result;
        auto success = collection_call_get_bands_for_location_sync(c, locationId, &result, nullptr, nullptr);
        if (success) {
            auto bands = to_prop_value_list(result);
            g_variant_unref(result);
            return bands;
        }
    }
    return {};
}

std::vector<UnicodeString> DBusCollection::get_band_prefixes() {
    load_band_cache_if_necessary();
    std::lock_guard lock{cache.changeMutex};
    return cache.bandPrefixes;
}

std::vector<PropValue> DBusCollection::get_bands_with_prefix(const UnicodeString& prefix) {
    load_band_cache_if_necessary();
    std::lock_guard lock{cache.changeMutex};
    return cache.bandsForPrefix[prefix];
}

std::vector<PropValue> DBusCollection::get_ordered_albums_for_band(int bandId) {
    Collection* c = collection.load();
    if (c) {
        GVariant *result;
        auto success = collection_call_get_albums_for_band_sync(c, bandId, &result, nullptr, nullptr);
        if (success) {
            auto albums = to_prop_value_list(result);
            g_variant_unref(result);
            return albums;
        }
    }
    return {};
}

std::vector<SongInfo> DBusCollection::get_loose_songs_for_band(int bandId) {
    Collection* c = collection.load();
    if (c) {
        GVariant *result;
        auto success = collection_call_get_loose_songs_for_band_sync(c, bandId, &result, nullptr, nullptr);
        if (success) {
            auto songs = to_song_info_list(result);
            g_variant_unref(result);
            return songs;
        }
    }
    return {};
}

std::vector<SongInfo> DBusCollection::get_ordered_songs_for_album(int albumId) {
    Collection* c = collection.load();
    if (c) {
        GVariant *result;
        auto success = collection_call_get_songs_for_album_sync(c, albumId, &result, nullptr, nullptr);
        if (success) {
            auto songs = to_song_info_list(result);
            g_variant_unref(result);
            return songs;
        }
    }
    return {};
}

std::vector<PropValue> DBusCollection::get_all_years() {
    load_year_cache_if_necessary();
    std::lock_guard lock{cache.changeMutex};
    return cache.years;
}

std::vector<PropValue> DBusCollection::get_years_for_band(int bandId) {
    Collection* c = collection.load();
    if (c) {
        GVariant *result;
        auto success = collection_call_get_years_for_band_sync(c, bandId, &result, nullptr, nullptr);
        if (success) {
            auto years = to_prop_value_list(result);
            g_variant_unref(result);
            return years;
        }
    }
    return {};
}

std::vector<PropValue> DBusCollection::get_root_locations() {
    Collection* c = collection.load();
    if (c) {
        GVariant *result;
        auto success = collection_call_get_root_locations_sync(c, &result, nullptr, nullptr);
        if (success) {
            auto locations = to_prop_value_list(result);
            g_variant_unref(result);
            return locations;
        }
    }
    return {};
}

std::vector<PropValue> DBusCollection::get_child_locations(int parentId) {
    Collection* c = collection.load();
    if (c) {
        GVariant *result;
        auto success = collection_call_get_child_locations_sync(c, parentId, &result, nullptr, nullptr);
        if (success) {
            auto locations = to_prop_value_list(result);
            g_variant_unref(result);
            return locations;
        }
    }
    return {};
}

std::vector<PropValue> DBusCollection::get_locations_for_band(int bandId) {
    Collection* c = collection.load();
    if (c) {
        GVariant *result;
        auto success = collection_call_get_locations_for_band_sync(c, bandId, &result, nullptr, nullptr);
        if (success) {
            auto locations = to_prop_value_list(result);
            g_variant_unref(result);
            return locations;
        }
    }
    return {};
}
