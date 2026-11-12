
include_directories(
    ../shared
)

add_library(dbus_server
    OBJECT
    DBusServer.cpp
    McotpMethods.cpp
    MprisMethods.cpp
    Serialization.cpp
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GSTREAMER REQUIRED gstreamer-1.0)
pkg_check_modules(GIO REQUIRED gio-2.0)
target_include_directories(dbus_server PUBLIC ${GSTREAMER_INCLUDE_DIRS} ${GIO_INCLUDE_DIRS})
target_link_libraries(dbus_server ${GSTREAMER_LIBRARIES} ${GIO_LIBRARIES})
target_compile_options(dbus_server PUBLIC ${GSTREAMER_CFLAGS_OTHER} ${GIO_CFLAGS_OTHER})

target_link_libraries(dbus_server
    "dbus_shared"
    "audio"
    "collection"
)
