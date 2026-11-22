cmake_minimum_required(VERSION 3.20)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

project(StreamDeckVirtual VERSION 1.0.0 LANGUAGES C CXX)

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

# M-27: miniz (MIT) para crear y leer los paquetes .sdprofile sin PowerShell
FetchContent_Declare(
    miniz
    URL https://github.com/richgel999/miniz/releases/download/3.0.2/miniz-3.0.2.zip
    URL_HASH SHA256=ada38db0b703a56d3dd6d57bf84a9c5d664921d870d8fea4db153979fb5332c5
)
FetchContent_MakeAvailable(miniz)
add_library(miniz STATIC ${miniz_SOURCE_DIR}/miniz.c)
target_include_directories(miniz PUBLIC ${miniz_SOURCE_DIR})
if(MSVC)
    target_compile_options(miniz PRIVATE /W0)
else()
    target_compile_options(miniz PRIVATE -w -O2)
endif()

# M-25: núcleo sin interfaz (configuración, atajos, ejecución) compartido por la app y los tests
set(CORE_SOURCES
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
)

set(SOURCES
    src/main.cpp
    src/ui/IconCache.cpp
    src/ui/GridEngine.cpp
    src/ui/MainWindow.cpp
    src/ui/ConfigDialog.cpp
    resources/app.rc
)

add_library(sdcore STATIC ${CORE_SOURCES})
target_include_directories(sdcore PUBLIC src)
target_link_libraries(sdcore PUBLIC
    nlohmann_json::nlohmann_json
    miniz
    user32
    shell32
    shlwapi
    ole32
    advapi32
)

add_executable(${PROJECT_NAME} WIN32 ${SOURCES})

target_link_libraries(${PROJECT_NAME} PRIVATE
    sdcore
    gdi32
    gdiplus
    dwmapi
    comctl32
    comdlg32
)

if(MSVC)
    target_compile_options(sdcore PRIVATE /W4 /O2 /utf-8)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /O2 /utf-8)
    set_target_properties(sdcore ${PROJECT_NAME} PROPERTIES
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    )
elseif(MINGW)
    target_compile_options(sdcore PRIVATE -Wall -Wextra -O2)
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -O2 -municode)
    target_link_options(${PROJECT_NAME} PRIVATE -static -static-libgcc -static-libstdc++ -mwindows -municode)
endif()

# M-25: tests unitarios del núcleo (ctest --test-dir build --output-on-failure)
option(SD_BUILD_TESTS "Compilar los tests unitarios (StreamDeckTests)" ON)
if(SD_BUILD_TESTS)
    enable_testing()
    add_executable(StreamDeckTests tests/TestMain.cpp)
    target_link_libraries(StreamDeckTests PRIVATE sdcore)
    if(MSVC)
        target_compile_options(StreamDeckTests PRIVATE /utf-8)
        set_target_properties(StreamDeckTests PROPERTIES
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
        )
    elseif(MINGW)
        target_compile_options(StreamDeckTests PRIVATE -Wall -Wextra -O2)
        target_link_options(StreamDeckTests PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    add_test(NAME StreamDeckTests COMMAND StreamDeckTests WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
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
