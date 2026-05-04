cmake_minimum_required(VERSION 3.10)
project(PoolSDL CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Try to find SDL2 and SDL2_ttf
# Option 1: Use pkg-config (MSYS2/MinGW)
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(SDL2 QUIET sdl2)
    pkg_check_modules(SDL2_TTF QUIET sdl2_ttf)
endif()

# Option 2: Use environment variables
if(NOT SDL2_FOUND)
    if(EXISTS "$ENV{SDL2_DIR}")
        set(SDL2_INCLUDE_DIRS "$ENV{SDL2_DIR}/include")
        set(SDL2_LIBRARIES "$ENV{SDL2_DIR}/lib/libSDL2.dll.a")
        set(SDL2_FOUND TRUE)
    endif()
endif()

if(NOT SDL2_TTF_FOUND)
    if(EXISTS "$ENV{SDL2_TTF_DIR}")
        set(SDL2_TTF_INCLUDE_DIRS "$ENV{SDL2_TTF_DIR}/include")
        set(SDL2_TTF_LIBRARIES "$ENV{SDL2_TTF_DIR}/lib/libSDL2_ttf.dll.a")
        set(SDL2_TTF_FOUND TRUE)
    endif()
endif()

# Option 3: Configurable manual paths (override with -DSDL2_DIR=path)
if(NOT SDL2_FOUND)
    set(SDL2_DIR "C:/SDL2" CACHE PATH "Path to SDL2 root directory")
    set(SDL2_INCLUDE_DIRS "${SDL2_DIR}/include")
    set(SDL2_LIBRARIES "${SDL2_DIR}/lib/x86_64-w64-mingw32/libSDL2.dll.a")
    set(SDL2_FOUND TRUE)
endif()

if(NOT SDL2_TTF_FOUND)
    set(SDL2_TTF_DIR "C:/SDL2_ttf" CACHE PATH "Path to SDL2_ttf root directory")
    set(SDL2_TTF_INCLUDE_DIRS "${SDL2_TTF_DIR}/include")
    set(SDL2_TTF_LIBRARIES "${SDL2_TTF_DIR}/lib/x86_64-w64-mingw32/libSDL2_ttf.dll.a")
    set(SDL2_TTF_FOUND TRUE)
endif()

add_executable(pool_sdl WIN32 main.cpp)

target_include_directories(pool_sdl PRIVATE ${SDL2_INCLUDE_DIRS} ${SDL2_TTF_INCLUDE_DIRS})
target_link_libraries(pool_sdl ${SDL2_LIBRARIES} ${SDL2_TTF_LIBRARIES})

# Copy DLLs
if(WIN32)
    add_custom_command(TARGET pool_sdl POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SDL2_DIR}/lib/x86_64-w64-mingw32/SDL2.dll"
            "$<TARGET_FILE_DIR:pool_sdl>"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SDL2_TTF_DIR}/lib/x86_64-w64-mingw32/SDL2_ttf.dll"
            "$<TARGET_FILE_DIR:pool_sdl>"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SDL2_TTF_DIR}/lib/x86_64-w64-mingw32/libfreetype-6.dll"
            "$<TARGET_FILE_DIR:pool_sdl>"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SDL2_TTF_DIR}/lib/x86_64-w64-mingw32/zlib1.dll"
            "$<TARGET_FILE_DIR:pool_sdl>"
    )
endif()

message(STATUS "SDL2 include dirs: ${SDL2_INCLUDE_DIRS}")
message(STATUS "SDL2_ttf include dirs: ${SDL2_TTF_INCLUDE_DIRS}")
