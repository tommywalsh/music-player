#pragma once


class Component {
    public:
        // To be run on its own thread!
        virtual void run_main_loop() = 0;

        // May be called from main thread
        virtual void request_quit_main_loop() = 0;
};
