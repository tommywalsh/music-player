#include <atomic>

namespace {
    std::atomic<bool> shouldQuit{false};
}

/*
 * Call this from any thread to cause the application to exit.
 * It's okay if this function is called multiple times -- we'll only pay attention to the first call.
 */
void global_quit() {
    shouldQuit.store(true);
    shouldQuit.notify_one();
}

// Call this from main thread to wait for a quit request
void wait_for_global_quit() {
    shouldQuit.wait(false);
}
