cmake_minimum_required(VERSION 3.15)
project(Hithand3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

add_library(Hithand3 MODULE src/PluginMain.cpp)

set_target_properties(Hithand3 PROPERTIES
    SUFFIX ".vst3"
    PREFIX ""
)

if(APPLE)
    target_sources(Hithand3 PRIVATE ../Hithand1/src/MacGuiEditor.mm)
    target_include_directories(Hithand3 PRIVATE ../Hithand1/src)
    set_target_properties(Hithand3 PROPERTIES
        BUNDLE TRUE
        BUNDLE_EXTENSION "vst3"
        MACOSX_BUNDLE_BUNDLE_NAME "Hithand3"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.hithandaudio.hithand3"
        MACOSX_BUNDLE_BUNDLE_VERSION "1.0.0"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0.0"
    )
    set(CMAKE_CXX_VISIBILITY_PRESET default)
    set(CMAKE_VISIBILITY_INLINES_HIDDEN NO)
    target_link_libraries(Hithand3 PRIVATE "-framework Cocoa")
    target_compile_options(Hithand3 PRIVATE -fobjc-arc)
    target_link_options(Hithand3 PRIVATE -Wl,-exported_symbol,_GetPluginFactory)
else()
    target_link_libraries(Hithand3 PRIVATE gdiplus user32 gdi32 shell32 ole32)
endif()
