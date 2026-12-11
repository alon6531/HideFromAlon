cmake_minimum_required(VERSION 3.20)
project(HideFromAlon LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

include(FetchContent)

option(BUILD_CLIENT "Build the SFML graphical client" ON)

# enet
FetchContent_Declare(
        enet
        URL https://github.com/lsalzman/enet/archive/refs/tags/v1.3.18.tar.gz
)
FetchContent_MakeAvailable(enet)

# prometheus-cpp (options must be set BEFORE FetchContent_MakeAvailable)
set(ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(ENABLE_PUSH OFF CACHE BOOL "" FORCE)
set(ENABLE_COMPRESSION OFF CACHE BOOL "" FORCE)
set(USE_THIRDPARTY_LIBRARIES ON CACHE BOOL "" FORCE)

FetchContent_Declare(
        prometheus-cpp
        GIT_REPOSITORY https://github.com/jupp0r/prometheus-cpp.git
        GIT_TAG v1.3.0
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(prometheus-cpp)

# Server
add_executable(Server
        src/Server/game/main.cpp
        src/Server/game/NetServer.cpp
        src/Server/game/NetServer.h
        src/Server/game/Config.h
)
target_include_directories(Server PRIVATE
        "${enet_SOURCE_DIR}/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Server/game"
)
target_link_libraries(Server PRIVATE enet prometheus-cpp::pull)

if(WIN32)
    target_link_libraries(Server PRIVATE ws2_32 winmm)
endif()

# Client (with SFML & nlohmann/json)
if(BUILD_CLIENT)
    set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_TEST_SUITE OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
            sfml
            GIT_REPOSITORY https://github.com/SFML/SFML.git
            GIT_TAG 3.0.0
            GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(sfml)

    set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
            nlohmann_json
            GIT_REPOSITORY https://github.com/nlohmann/json.git
            GIT_TAG v3.11.3
            GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(nlohmann_json)

    add_executable(Client
            src/Client/main.cpp
            src/Client/NetClient.cpp
            src/Client/NetClient.h
            src/Client/engine/GameEngine.cpp
            src/Client/engine/GameEngine.h
            src/Client/engine/AppContext.h
            src/Client/states/State.h
            src/Client/engine/ClientSettings.h
            src/Client/states/HomePage/MenuState.cpp
            src/Client/states/HomePage/MenuState.h
            src/Client/engine/Ui/UiButton.h
            src/Client/engine/Ui/UiBasics.h
            src/Client/states/HomePage/LoginState.cpp
            src/Client/states/HomePage/LoginState.h
            src/Client/engine/Ui/UiTextField.h
            src/Client/states/HomePage/CreatePlayerState.cpp
            src/Client/states/HomePage/CreatePlayerState.h
            src/Client/states/HomePage/SettingsState.cpp
            src/Client/states/HomePage/SettingsState.h
            src/Client/states/HomePage/HomeState.cpp
            src/Client/states/HomePage/HomeState.h
            src/Client/states/Game/GameState.cpp
            src/Client/states/Game/GameState.h
    )

    target_include_directories(Client PRIVATE
            "${enet_SOURCE_DIR}/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/Client"
    )
    target_link_libraries(Client PRIVATE
            enet
            nlohmann_json::nlohmann_json
            SFML::Graphics
            SFML::Window
            SFML::System
            SFML::Network
    )

    if(WIN32)
        target_link_libraries(Client PRIVATE ws2_32 winmm)
    endif()
endif()