cmake_minimum_required(VERSION 3.22)
project(MorphDrum VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")   # one .exe, nothing to install

# JUCE: a local copy with -DCEX_JUCE_DIR=<folder>, otherwise it is downloaded
set(CEX_JUCE_DIR "" CACHE PATH "Local copy of JUCE")
if(CEX_JUCE_DIR)
    add_subdirectory(${CEX_JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.6 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()
juce_add_binary_data(MorphDrumScripts SOURCES src/app.js src/roto.js scripts/roto_setup.json scripts/md_engine.js scripts/md_view.js scripts/md_launchpad.js scripts/launchpad_map.json)

juce_add_gui_app(MorphDrum PRODUCT_NAME "MorphDrum" COMPANY_NAME "Cex" VERSION ${PROJECT_VERSION}
    ICON_BIG icon/MorphDrum.png ICON_SMALL icon/MorphDrum_small.png)
target_sources(MorphDrum PRIVATE src/Main.cpp)
target_compile_definitions(MorphDrum PRIVATE JUCE_ASIO=1 JUCE_WASAPI=1 JUCE_DIRECTSOUND=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="MorphDrum" JUCE_APPLICATION_VERSION_STRING="${PROJECT_VERSION}")
target_link_libraries(MorphDrum PRIVATE MorphDrumScripts juce::juce_audio_utils juce::juce_javascript
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# the same program that presses its own buttons and keeps pictures of itself
juce_add_gui_app(MorphDrumUiTest PRODUCT_NAME "MorphDrumUiTest" COMPANY_NAME "Cex" VERSION ${PROJECT_VERSION})
target_sources(MorphDrumUiTest PRIVATE src/Main.cpp)
target_compile_definitions(MorphDrumUiTest PRIVATE MORPHDRUM_TEST=1 JUCE_ASIO=1 JUCE_WASAPI=1 JUCE_DIRECTSOUND=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="MorphDrumUiTest" JUCE_APPLICATION_VERSION_STRING="${PROJECT_VERSION}")
target_link_libraries(MorphDrumUiTest PRIVATE MorphDrumScripts juce::juce_audio_utils juce::juce_javascript PUBLIC juce::juce_recommended_config_flags)

juce_add_console_app(morphdrum_test)
target_sources(morphdrum_test PRIVATE tests/test.cpp)
target_compile_definitions(morphdrum_test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(morphdrum_test PRIVATE MorphDrumScripts juce::juce_audio_formats juce::juce_javascript PUBLIC juce::juce_recommended_config_flags)
