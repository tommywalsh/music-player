#include "SongProvider.h"
#include "utils/utils.h"
#include "collection/collection.h"

#include <string>
#include <vector>

class DumbProvider: public SongProvider {
        const std::vector<std::string> songURIs = {
            "file:///net/vault.local/storage/media/music/mcotp/Linda Lindas/2026 - Gotta Get Out/08 - Break.mp3",
            "file:///net/vault.local/storage/media/music/mcotp/Linda Lindas/2026 - Gotta Get Out/01 - Gotta Get Out.mp3"
        };
        std::size_t index = 0;
    public:
        SongInfo current_song();
        void advance();
};

SongInfo DumbProvider::current_song() {
    SongInfo s;
    s.uri = songURIs[index];
    return s;
}

void DumbProvider::advance() {
    // For now, implement repeating. Eventually, we want to:
    //   - Have SongProvider report when it is "spent"
    //   - Have a way to auto-replace a spent SongProvider
    index = (index + 1) % songURIs.size();
}


class DumbShuffleProvider: public SongProvider {
    MusicCollection& collection;
    SongInfo currentSong;

    public:
        DumbShuffleProvider(MusicCollection& collection): collection(collection) {
            currentSong = collection.get_random_song();
        }

        virtual SongInfo current_song() {
            return currentSong;
        }

        virtual void advance() {
            currentSong = collection.get_random_song();
        }

};


ProviderRepository::ProviderRepository(MusicCollection& collection) {
    typeToProvider[DUMB] = std::make_shared<DumbProvider>();
    typeToProvider[SHUFFLE] = std::make_shared<DumbShuffleProvider>(collection);
}

std::shared_ptr<SongProvider> ProviderRepository::get_provider(SongProviderType type) {
    return typeToProvider[type];
}
