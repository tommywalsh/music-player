
add_library("database"
    OBJECT
        Database.cpp
        Queries.cpp
)

target_link_libraries("database"
    "utils"
    sqlite3
)
