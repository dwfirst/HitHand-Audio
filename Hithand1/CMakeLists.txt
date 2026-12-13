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

target_link_libraries(Hithand1 PRIVATE gdiplus user32 gdi32 ole32)
