#include "utils.h"

#include <mutex>

namespace {
    /*
     * A simple logger intended only for debug use, not for end-user visibility
     */
    struct Logger {
        std::ofstream logFile;
        Logger() {
            logFile.open("runlog.txt");
        }
        ~Logger() {
            logFile.close();
        }
    };

    Logger logger;

}


std::ofstream& log() {
    return logger.logFile;
}
