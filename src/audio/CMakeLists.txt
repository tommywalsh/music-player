
add_library("audio"
    OBJECT
        AudioController.cpp
        AudioPlayer.cpp
        SongProvider.cpp
)

target_link_libraries("audio"
    "utils"
    "collection"
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GSTREAMER REQUIRED gstreamer-1.0)
target_include_directories(audio PUBLIC ${GSTREAMER_INCLUDE_DIRS})
target_link_libraries(audio ${GSTREAMER_LIBRARIES})
target_compile_options(audio PUBLIC ${GSTREAMER_CFLAGS_OTHER})
