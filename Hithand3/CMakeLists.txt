cmake_minimum_required(VERSION 3.15)
project(Hithand3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

add_library(Hithand3 MODULE src/PluginMain.cpp)

target_link_libraries(Hithand3 PRIVATE gdiplus user32 gdi32 shell32 ole32)

set_target_properties(Hithand3 PROPERTIES
    SUFFIX ".vst3"
    PREFIX ""
)
