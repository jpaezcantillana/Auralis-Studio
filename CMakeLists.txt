cmake_minimum_required(VERSION 3.22)
project(AuralisStudio VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(AURALIS_FETCH_JUCE "Download JUCE 8.0.18-security when JUCE_PATH is not supplied" ON)
option(AURALIS_ENABLE_FLUIDSYNTH "Enable the SF2/SF3 sample engine when FluidSynth is installed" ON)
option(AURALIS_ENABLE_ASIO "Enable JUCE ASIO backend (enable only when you accept its GPLv3 licensing terms)" OFF)
set(JUCE_PATH "" CACHE PATH "Path to a local JUCE 8 source checkout")

if (JUCE_PATH)
    add_subdirectory("${JUCE_PATH}" JUCE)
elseif (AURALIS_FETCH_JUCE)
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.18-security
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
    )
    FetchContent_MakeAvailable(JUCE)
else()
    message(FATAL_ERROR "JUCE not found. Set JUCE_PATH or enable AURALIS_FETCH_JUCE.")
endif()

set(AURALIS_SOURCES
    src/main.cpp
    src/App/AuralisApplication.cpp
    src/Audio/AudioEngine.cpp
    src/Library/SoundFontLibrary.cpp
    src/Presets/PresetStore.cpp
    src/UI/Theme.cpp
    src/UI/KeyboardView.cpp
    src/UI/MainComponent.cpp
)

juce_add_gui_app(AuralisStudio
    PRODUCT_NAME "Auralis Studio"
    COMPANY_NAME "Auralis Audio"
    BUNDLE_ID "audio.auralis.studio"
    VERSION "${PROJECT_VERSION}"
)

target_sources(AuralisStudio PRIVATE ${AURALIS_SOURCES})
target_include_directories(AuralisStudio PRIVATE src)

target_compile_definitions(AuralisStudio PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_VST3_CAN_REPLACE_VST2=0
    AURALIS_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(AuralisStudio PRIVATE
    juce::juce_audio_utils
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

set(AURALIS_HAS_FLUIDSYNTH 0)
if (AURALIS_ENABLE_FLUIDSYNTH)
    # vcpkg's official port exports this target on Windows.
    find_package(unofficial-fluidsynth CONFIG QUIET)
    if (TARGET unofficial::fluidsynth::fluidsynth)
        target_link_libraries(AuralisStudio PRIVATE unofficial::fluidsynth::fluidsynth)
        set(AURALIS_HAS_FLUIDSYNTH 1)
    else()
        # Also support conventional pkg-config installations (Linux/MSYS2).
        find_package(PkgConfig QUIET)
        if (PkgConfig_FOUND)
            pkg_check_modules(FLUIDSYNTH QUIET IMPORTED_TARGET fluidsynth)
        endif()
        if (TARGET PkgConfig::FLUIDSYNTH)
            target_link_libraries(AuralisStudio PRIVATE PkgConfig::FLUIDSYNTH)
            set(AURALIS_HAS_FLUIDSYNTH 1)
        else()
            find_path(FLUIDSYNTH_INCLUDE_DIR fluidsynth.h)
            find_library(FLUIDSYNTH_LIBRARY NAMES fluidsynth libfluidsynth-3 libfluidsynth-2)
            if (FLUIDSYNTH_INCLUDE_DIR AND FLUIDSYNTH_LIBRARY)
                target_include_directories(AuralisStudio PRIVATE "${FLUIDSYNTH_INCLUDE_DIR}")
                target_link_libraries(AuralisStudio PRIVATE "${FLUIDSYNTH_LIBRARY}")
                set(AURALIS_HAS_FLUIDSYNTH 1)
            endif()
        endif()
    endif()
endif()

target_compile_definitions(AuralisStudio PRIVATE AURALIS_HAS_FLUIDSYNTH=${AURALIS_HAS_FLUIDSYNTH})

if (WIN32)
    target_compile_definitions(AuralisStudio PRIVATE _WIN32_WINNT=0x0A00 NOMINMAX WIN32_LEAN_AND_MEAN)
    if (AURALIS_ENABLE_ASIO)
        target_compile_definitions(AuralisStudio PRIVATE JUCE_ASIO=1)
    endif()
    target_link_libraries(AuralisStudio PRIVATE d2d1 dwrite dxgi)
endif()

message(STATUS "Auralis Studio: FluidSynth support = ${AURALIS_HAS_FLUIDSYNTH}")
