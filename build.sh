(cd build && g++ -c --std=c++20 -I ~/code/3p/tvision/include/ ../*.cpp) || exit
(cd build && g++ --std=c++20 *.o ../3p/libtvision.a -lncurses -o ../audio) || exit
