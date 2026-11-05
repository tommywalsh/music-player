
#include "utils.h"

#include <queue>
#include <mutex>
#include <condition_variable>

/*
 * This queue class is designed for one thread to send data/messages to other threads.
 *
 * At this point, we have no need to worry about performance. That MIGHT change in the future, though.
 * So, we just use simple mutex-locking on push and pop operations. But, we do hide all of this
 * behind an API that will enable us to change away from a mutex in future, if needed.
 */


struct ConcurrentQueue::Impl {
    std::queue<GenericMessage> wrappedQ;
    std::mutex qMutex;
    std::condition_variable emptyCondition;

    void push(const GenericMessage& newVal) {
        std::lock_guard lock{qMutex};
        wrappedQ.push(newVal);
        emptyCondition.notify_one();
    }

    GenericMessage pop() {
        std::unique_lock lock{qMutex};

        // Wait forever, or for an item to appear on the queue, whichever comes first.
        while (wrappedQ.empty()) {
            emptyCondition.wait(lock); // Release the lock until we're signaled
        }

        // At this point, we own the lock and the queue is not empty
        GenericMessage retval = wrappedQ.front();
        wrappedQ.pop();
        return retval;
    }

    bool try_pop(GenericMessage& newVal) {
        std::unique_lock lock{qMutex, std::defer_lock}; // Don't lock the mutex right away!

        // Only lock the mutex if it is free
        if (lock.try_lock()) {
            // Only pop if the queue is not empty
            if (!wrappedQ.empty()) {
                newVal = wrappedQ.front();
                wrappedQ.pop();
                return true; // success
            }
        }

        return false;  // we never popped
    }

};

ConcurrentQueue::ConcurrentQueue(): impl(std::make_unique<Impl>()) {}
ConcurrentQueue::~ConcurrentQueue() = default;

void ConcurrentQueue::push(const GenericMessage& newVal) {
    impl->push(newVal);
}

GenericMessage ConcurrentQueue::pop() {
    return impl->pop();
}

bool ConcurrentQueue::try_pop(GenericMessage& newVal) {
    return impl->try_pop(newVal);
}
