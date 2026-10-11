(cd build && g++ -c --std=c++20 -I ../3p/tvision/include/ `pkg-config --cflags gstreamer-1.0` ../*.cpp) || exit
(cd build && g++ --std=c++20 *.o ../3p/tvision/lib/libtvision.a -lncurses `pkg-config --libs gstreamer-1.0` -o ../audio) || exit
