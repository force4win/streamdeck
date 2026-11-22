cmake_minimum_required(VERSION 3.20)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

project(StreamDeckVirtual VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Force Unicode and Windows 10+
add_definitions(-DUNICODE -D_UNICODE -DWIN32_LEAN_AND_MEAN -DNOMINMAX -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00)

include(FetchContent)
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)
FetchContent_MakeAvailable(nlohmann_json)

set(SOURCES
    src/main.cpp
    src/core/Logger.cpp
    src/core/ConfigLoader.cpp
    src/core/ConfigWriter.cpp
    src/core/SettingsManager.cpp
    src/core/HotkeyManager.cpp
    src/core/ProfileIO.cpp
    src/core/ButtonFactory.cpp
    src/exec/ProcessLauncher.cpp
    src/exec/KeySender.cpp
    src/exec/ActionRunner.cpp
    src/exec/AudioController.cpp
    src/ui/IconCache.cpp
    src/ui/GridEngine.cpp
    src/ui/MainWindow.cpp
    src/ui/ConfigDialog.cpp
    resources/app.rc
)

add_executable(${PROJECT_NAME} WIN32 ${SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE src)

target_link_libraries(${PROJECT_NAME} PRIVATE
    nlohmann_json::nlohmann_json
    user32
    gdi32
    gdiplus
    shell32
    shlwapi
    dwmapi
    comctl32
    comdlg32
    ole32
    advapi32
)

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /O2 /utf-8)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    )
elseif(MINGW)
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -O2 -municode)
    target_link_options(${PROJECT_NAME} PRIVATE -static -static-libgcc -static-libstdc++ -mwindows -municode)
endif()

# Copy assets and default configs to build output directory
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/assets/config.json"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/config.json"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets/scripts"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/scripts"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets/icons"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/icons"
)
