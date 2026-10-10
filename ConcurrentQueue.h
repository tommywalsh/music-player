#ifndef CONCURRENT_QUEUE_H
#define CONCURRENT_QUEUE_H

#include <queue>
#include <mutex>
#include <condition_variable>


/*
 * This is a multi-producer, single-consumer queue.
 * At this point, we have no need to worry about performance. That MIGHT change in the future, though.
 * So, we'll just use simple mutex-locing on push and pop operations. But, we do hide all of this
 * behind an API that will enable us to change from a mutex in future, if needed.
 */
template<typename T>
class ConcurrentQueue {
    private:
        std::queue<T> wrappedQ;
        std::mutex qMutex;
        std::condition_variable emptyCondition;
    public:
        void push(const T& newVal) {
            std::lock_guard lock{qMutex};
            wrappedQ.push(newVal);
            emptyCondition.notify_one();
        }

        T pop() {
            std::unique_lock lock{qMutex};
            while (wrappedQ.empty()) {
                emptyCondition.wait(lock); // Release the lock until we're signaled
            }
            // At this point, we own the lock and the queue is not empty
            T retval = wrappedQ.front();
            wrappedQ.pop();
            return retval;
        }

        // Pops if the queue is non-empty and is not currently being used. Otherwise does nothing
        bool try_pop(T& newVal) {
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

#endif
