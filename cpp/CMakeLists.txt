cmake_minimum_required(VERSION 3.20)
project(ColabBridge VERSION 1.0.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Statically link the C/C++ runtime so binaries run on clean machines without
# needing VC++ Redistributable or MinGW runtime DLLs installed.
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
elseif(MINGW)
    add_link_options(-static-libgcc -static-libstdc++ -static)
endif()

option(COLABBRIDGE_BUILD_GATEWAY "Build the optional local HTTP gateway daemon" ON)
option(COLABBRIDGE_BUILD_EXAMPLES "Build example applications" ON)
option(COLABBRIDGE_BUILD_TESTS "Build unit tests" ON)

include(FetchContent)

# Disable cpp-httplib optional OpenSSL requirement by default so builds work
# cleanly out of the box on Windows and Linux without extra system SDKs.
set(HTTPLIB_REQUIRE_OPENSSL OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_OPENSSL_IF_AVAILABLE ON CACHE BOOL "" FORCE)

FetchContent_Declare(
    httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.18.3
    GIT_SHALLOW TRUE
)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(httplib nlohmann_json)

find_package(Threads REQUIRED)

add_library(colabbridge SHARED
    src/colab_bridge.cpp
    src/colab_bridge_c.cpp
)

add_library(ColabBridge::colabbridge ALIAS colabbridge)

target_include_directories(colabbridge
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(colabbridge
    PRIVATE
        httplib::httplib
        nlohmann_json::nlohmann_json
        Threads::Threads
)

target_compile_definitions(colabbridge
    PRIVATE
        COLABBRIDGE_EXPORTS
        COLABBRIDGE_BUILD_SHARED
)

if(MSVC)
    target_compile_options(colabbridge PRIVATE /W4 /EHsc)
    target_compile_definitions(colabbridge PRIVATE _WIN32_WINNT=0x0A00 WIN32_LEAN_AND_MEAN NOMINMAX)
else()
    target_compile_options(colabbridge PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(COLABBRIDGE_BUILD_GATEWAY)
    add_executable(colabbridge_gateway
        src/gateway_main.cpp
    )
    target_link_libraries(colabbridge_gateway
        PRIVATE
            colabbridge
            httplib::httplib
            nlohmann_json::nlohmann_json
            Threads::Threads
    )
    if(MSVC)
        target_compile_options(colabbridge_gateway PRIVATE /W4 /EHsc)
        target_compile_definitions(colabbridge_gateway PRIVATE _WIN32_WINNT=0x0A00 WIN32_LEAN_AND_MEAN NOMINMAX)
    else()
        target_compile_options(colabbridge_gateway PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()

if(COLABBRIDGE_BUILD_EXAMPLES)
    add_executable(quickstart examples/quickstart.cpp)
    target_link_libraries(quickstart PRIVATE colabbridge)
    if(MSVC)
        target_compile_options(quickstart PRIVATE /W4 /EHsc)
    else()
        target_compile_options(quickstart PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()

if(COLABBRIDGE_BUILD_TESTS)
    enable_testing()
    add_executable(test_client tests/test_client.cpp)
    target_link_libraries(test_client PRIVATE colabbridge)
    if(MSVC)
        target_compile_options(test_client PRIVATE /W4 /EHsc)
    else()
        target_compile_options(test_client PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_client COMMAND test_client)
endif()

install(TARGETS colabbridge
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

if(COLABBRIDGE_BUILD_GATEWAY)
    install(TARGETS colabbridge_gateway RUNTIME DESTINATION bin)
endif()

install(DIRECTORY include/colabbridge DESTINATION include)
