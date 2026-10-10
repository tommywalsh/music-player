(cd build && g++ -c --std=c++20 -I ../3p/tvision/include/ ../*.cpp) || exit
(cd build && g++ --std=c++20 *.o ../3p/tvision/lib/libtvision.a -lncurses -o ../audio) || exit
