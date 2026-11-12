include_directories(.)

add_subdirectory(audio)
add_subdirectory(collection)
add_subdirectory(database)

add_library(active
    STATIC
    active.cpp
)

target_link_libraries(active
    active_audio
    active_collection
)
