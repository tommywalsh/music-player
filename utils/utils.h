#pragma once

#include <any>
#include <experimental/propagate_const>
#include <memory>
#include <mutex>
#include <fstream>
#include <optional>
#include <string>


struct SongData {
    std::string uri;

    std::string bandName;
    std::string songName;

    std::optional<std::string> albumName;
    std::optional<std::string> albumTrackIndex;

    std::optional<std::string> year;

    SongData(const std::string uri, const std::string& band, const std::string& name, std::optional<std::string> album, std::optional<std::string> albumTrackIndex, std::optional<std::string> year):
        uri(uri), bandName(band), songName(name), albumName(album), albumTrackIndex(albumTrackIndex), year(year)
        {}
};


struct GenericMessage {
    int type;
    std::any payload;
    GenericMessage(int type): type(type) {}

    template<typename T>
    GenericMessage(int type, T payload): type(type), payload(payload) {}
};

/**
 * A very simple queue useful for passing messages from thread to thread
 */
class ConcurrentQueue {
    private:
        struct Impl;
        std::experimental::propagate_const<std::unique_ptr<Impl>> impl;
    public:
        ConcurrentQueue();
        ~ConcurrentQueue();

        void push(const GenericMessage& newVal);

        // Returns the next item on the queue, blocking if necessary until the queue is nonempty
        GenericMessage pop();

        // Pops if the queue is non-empty and is not currently being used. Otherwise does nothing
        bool try_pop(GenericMessage& newVal);
};


/**
 * A shared storage area with simple mutex-protected read/write operations
 */
template<typename StorageType>
class SharedStorage {
    private:
        std::mutex mutex;
        StorageType data;
    public:
        SharedStorage(StorageType initialValue): data(initialValue) {}
        StorageType read() {
            std::lock_guard lock{mutex};
            return data;
        }
        void write(const StorageType& newData) {
            std::lock_guard lock{mutex};
            data = newData;
        }
};

// Call this from any thread to cause the application to exit
void global_quit();

// Call this from main thread to wait for a quit request
void wait_for_global_quit();

std::ofstream& log();
