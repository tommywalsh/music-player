
add_library(active_database
    STATIC Database.cpp Queries.cpp
)

target_link_libraries(active_database
    utils
    sqlite3
)
