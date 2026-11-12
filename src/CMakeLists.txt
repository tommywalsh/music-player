add_compile_options(
    --std=c++20 -g
)

include_directories(
    .
)

add_subdirectory(backend)
add_subdirectory(common)
add_subdirectory(frontend)

add_subdirectory(applications)
