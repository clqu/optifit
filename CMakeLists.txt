cmake_minimum_required(VERSION 3.24)

project(OptiFit LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(CURL_STATICLIB ON CACHE BOOL "" FORCE)
set(BUILD_CURL_EXE OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_FORMS OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_FLUID OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_FLTK_OPTIONS OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_GL OFF CACHE BOOL "" FORCE)

set(CURL_DISABLE_HTTP OFF CACHE BOOL "" FORCE)
set(CURL_DISABLE_HTTPS OFF CACHE BOOL "" FORCE)

if (WIN32)
    set(CURL_USE_SCHANNEL ON CACHE BOOL "" FORCE)
    set(CURL_USE_OPENSSL OFF CACHE BOOL "" FORCE)
endif()

FetchContent_Declare(
        curl
        URL https://github.com/curl/curl/archive/refs/tags/curl-8_10_1.tar.gz
)
FetchContent_Declare(
        fltk
        GIT_REPOSITORY https://github.com/fltk/fltk.git
        GIT_TAG release-1.4.1
)
FetchContent_Declare(
        json
        URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)


FetchContent_MakeAvailable(fltk)
FetchContent_MakeAvailable(curl)
FetchContent_MakeAvailable(json)

if (WIN32)
    add_executable(OptiFit WIN32
            main.cpp
            UI.h
            Agent.h
            Request.h
    )
else()
    add_executable(OptiFit
            main.cpp
            UI.h
            Agent.h
            Request.h
    )
endif()

target_link_libraries(OptiFit PRIVATE
        libcurl_static
        nlohmann_json::nlohmann_json
        fltk
)

if (WIN32)
    target_link_libraries(OptiFit PRIVATE
            User32
            Gdi32
            Comdlg32
            Shell32
    )
endif()
