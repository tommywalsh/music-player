#pragma once

#include "backend/backend.h"
#include "common/dbus_shared/generated/mcotp.h"

#include <atomic>

#include <map>

// A cache of DBus properties that we only have to retrieve once.
struct PropertyCache {
    std::vector<PropValue> allBands;
    std::map<UnicodeString, std::vector<PropValue>> bandsForPrefix;
    std::vector<UnicodeString> bandPrefixes;
    std::vector<PropValue> years;
    std::mutex changeMutex;
};

class DBusCollection: public CollectionApi {
        PropertyCache cache;
        std::atomic<Collection*> collection;

        void load_band_cache_if_necessary();
        void load_year_cache_if_necessary();
    public:
        DBusCollection(Collection* collection): collection(collection) {}
        void set_collection(Collection* collection) {
            this->collection = collection;
        }

        std::vector<PropValue> get_all_bands() override;
        std::vector<PropValue> get_bands_for_location(int locationId) override;
        std::vector<UnicodeString> get_band_prefixes() override;
        std::vector<PropValue> get_bands_with_prefix(const UnicodeString& prefix) override;

        std::vector<PropValue> get_ordered_albums_for_band(int bandId) override;

        std::vector<SongInfo> get_loose_songs_for_band(int bandId) override;
        std::vector<SongInfo> get_ordered_songs_for_album(int albumId) override;

        std::vector<PropValue> get_all_years() override;
        std::vector<PropValue> get_years_for_band(int bandId) override;

        std::vector<PropValue> get_root_locations() override;
        std::vector<PropValue> get_child_locations(int parentId) override;
        std::vector<PropValue> get_locations_for_band(int bandId) override;
};
