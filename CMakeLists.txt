cmake_minimum_required(VERSION 3.16)
project(EmotionField)

# Match Cinder's static runtime: /MT (and /MTd for Debug)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Point to your Cinder folder 
set(CINDER_PATH "C:/Users/Ray/Downloads/Cinder")

# Build Cinder inside your build tree
add_subdirectory("${CINDER_PATH}" "${CMAKE_BINARY_DIR}/cinder_build_root")

# Mark the app as a Windows GUI exe so the linker expects WinMain from CINDER_APP
add_executable(EmotionField WIN32
    src/EmotionFieldApp.cpp
)

target_link_libraries(EmotionField PRIVATE cinder)
target_compile_definitions(EmotionField PRIVATE CINDER_GL)
