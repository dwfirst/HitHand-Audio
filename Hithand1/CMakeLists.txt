cmake_minimum_required(VERSION 3.15)
project(Hithand1 VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_library(Hithand1 MODULE
    src/Vst3Core.h
    src/DspEngine.h
    src/GuiEditor.h
    src/PluginMain.cpp
)

set_target_properties(Hithand1 PROPERTIES
    SUFFIX ".vst3"
    PREFIX ""
)

if(APPLE)
    target_sources(Hithand1 PRIVATE src/MacGuiEditor.mm)
    set_target_properties(Hithand1 PROPERTIES
        BUNDLE TRUE
        BUNDLE_EXTENSION "vst3"
        MACOSX_BUNDLE_BUNDLE_NAME "Hithand1"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.hithandaudio.hithand1"
        MACOSX_BUNDLE_BUNDLE_VERSION "1.0.0"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0.0"
    )
    set(CMAKE_CXX_VISIBILITY_PRESET default)
    set(CMAKE_VISIBILITY_INLINES_HIDDEN NO)
    target_link_libraries(Hithand1 PRIVATE "-framework Cocoa")
    target_compile_options(Hithand1 PRIVATE -fobjc-arc)
    target_link_options(Hithand1 PRIVATE -Wl,-exported_symbol,_GetPluginFactory)
else()
    target_link_libraries(Hithand1 PRIVATE gdiplus user32 gdi32 ole32)
endif()
