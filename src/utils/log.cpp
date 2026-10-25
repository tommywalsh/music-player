#include "utils.h"

#include <mutex>

namespace {
    struct Logger {
        std::ofstream logFile;
        Logger() {
            logFile.open("runlog.txt");
        }
        ~Logger() {
            logFile.close();
        }
    };
}

Logger logger;

std::ofstream& log() {
    return logger.logFile;
}
