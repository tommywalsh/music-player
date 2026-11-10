
add_library("ipc"
    OBJECT
    dbus.cpp
    IPC.cpp
    Serialize.cpp
)

target_link_libraries("ipc"
    "utils"
    "audio"
    "collection"
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GSTREAMER REQUIRED gstreamer-1.0)
pkg_check_modules(GIO REQUIRED gio-2.0)
target_include_directories(ipc PUBLIC ${GSTREAMER_INCLUDE_DIRS} ${GIO_INCLUDE_DIRS})
target_link_libraries(ipc ${GSTREAMER_LIBRARIES} ${GIO_LIBRARIES})
target_compile_options(ipc PUBLIC ${GSTREAMER_CFLAGS_OTHER} ${GIO_CFLAGS_OTHER})
