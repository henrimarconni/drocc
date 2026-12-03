include(FetchContent)

FetchContent_Declare(
    reproc
    GIT_REPOSITORY https://github.com/daandemeyer/reproc.git
    GIT_TAG        14.2.8
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(reproc)

add_subdirectory(lib)
add_subdirectory(driver)
add_subdirectory(sgrun)
add_subdirectory(saulsp)

