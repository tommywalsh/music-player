
add_library(active_audio
    STATIC
    AudioController.cpp
    AudioPlayer.cpp
    SongProvider.cpp
)

target_link_libraries(active_audio
    utils
    active_collection
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GSTREAMER REQUIRED gstreamer-1.0)
target_include_directories(active_audio PUBLIC ${GSTREAMER_INCLUDE_DIRS})
target_link_libraries(active_audio ${GSTREAMER_LIBRARIES})
target_compile_options(active_audio PUBLIC ${GSTREAMER_CFLAGS_OTHER})
