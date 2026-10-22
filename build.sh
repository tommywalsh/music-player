
(cd build && g++ -g -c --std=c++20 -I ../3p -I .. -I ../3p/tvision/include/ `pkg-config --cflags gstreamer-1.0` ../*.cpp) || exit

for d in audio collection ipc ui utils
do
 (cd build && g++ -g -c --std=c++20 -I ../3p -I .. -I ../3p/tvision/include/ -I ../"$d" `pkg-config --cflags gstreamer-1.0` ../"$d"/*.cpp) || exit
done
(cd build && g++ -g --std=c++20 *.o ../3p/tvision/lib/libtvision.a -lsqlite3 -lncurses `pkg-config --libs gstreamer-1.0` `pkg-config --libs gio-2.0` -o ../app) || exit
