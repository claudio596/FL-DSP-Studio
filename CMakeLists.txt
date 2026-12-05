cmake_minimum_required(VERSION 3.16)
project(FL_DSP_Studio VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/glfw)

set(IMGUI_DIR third_party/imgui)
set(IMPLOT_DIR third_party/implot)
set(KISSFFT_DIR third_party/kissfft)
set(TFD_DIR third_party/tinyfiledialogs)

set(THIRD_PARTY_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    ${IMPLOT_DIR}/implot.cpp
    ${IMPLOT_DIR}/implot_items.cpp
    ${KISSFFT_DIR}/kiss_fft.c
    ${TFD_DIR}/tinyfiledialogs.c
)

set(APP_SOURCES
    src/main.cpp
    src/dsp_engine.cpp
    src/audio_player.cpp
    src/ui_menu.cpp
    src/ui_main.cpp
    src/ui_stems.cpp
    src/stems_audio.cpp
    src/stems_row.cpp
    src/ui_compressor.cpp
    src/ui_loading.cpp
    src/ui_setup.cpp
    src/menu_file.cpp
    src/menu_stems.cpp
)

if(WIN32)
    add_executable(${PROJECT_NAME} WIN32 ${APP_SOURCES} ${THIRD_PARTY_SOURCES} assets/app.rc)
else()
    add_executable(${PROJECT_NAME} ${APP_SOURCES} ${THIRD_PARTY_SOURCES})
endif()

target_include_directories(${PROJECT_NAME} PRIVATE
    src
    third_party
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    ${IMPLOT_DIR}
    ${KISSFFT_DIR}
    ${TFD_DIR}
    third_party/miniaudio
)

find_package(OpenGL REQUIRED)
target_link_libraries(${PROJECT_NAME} PRIVATE glfw OpenGL::GL)

if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE mfplat mfreadwrite mfuuid)
endif()

if(UNIX AND NOT APPLE)
    target_link_libraries(${PROJECT_NAME} PRIVATE dl pthread m)
endif()
