cmake_minimum_required(VERSION 3.18)
project(afraidapes_mod CXX)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)

FetchContent_Declare(imgui GIT_REPOSITORY https://github.com/ocornut/imgui.git GIT_TAG v1.90.9)
FetchContent_MakeAvailable(imgui)

set(DOBBY_GENERATE_SHARED OFF CACHE BOOL "" FORCE)
FetchContent_Declare(dobby GIT_REPOSITORY https://github.com/jmpews/Dobby.git GIT_TAG master)
FetchContent_MakeAvailable(dobby)

add_library(mod SHARED
  afraidapes_mod.cpp
  menu.cpp
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_android.cpp)

target_include_directories(mod PRIVATE ${imgui_SOURCE_DIR} ${dobby_SOURCE_DIR}/include)
target_link_libraries(mod dobby_static EGL GLESv3 android log dl)
