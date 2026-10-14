#pragma once

#include <any>
#include <experimental/propagate_const>
#include <memory>
#include <mutex>
#include <fstream>

/**
 * This file provides a very simple queue useful for passing messages from thread to thread
 */

struct GenericMessage {
    int type;
    std::any payload;
    GenericMessage(int type): type(type) {}

    template<typename T>
    GenericMessage(int type, T payload): type(type), payload(payload) {}
};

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
