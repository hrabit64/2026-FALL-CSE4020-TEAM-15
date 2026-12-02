cmake_minimum_required(VERSION 3.20)

project(InteractiveFurnitureExhibition LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Shared OpenGL/GLFW settings. Dependencies are stored inside this repository.
add_library(CG_COMMON INTERFACE)

target_include_directories(CG_COMMON INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_directories(CG_COMMON INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/lib-vc2022
)

target_link_libraries(CG_COMMON INTERFACE
    glfw3
    opengl32
    gdi32
    user32
    shell32
)

# Main team-project executable.
file(GLOB_RECURSE FURNITURE_EXHIBITION_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

set(IMGUI_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/include/imgui/imgui.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/include/imgui/imgui_draw.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/include/imgui/imgui_tables.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/include/imgui/imgui_widgets.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/include/imgui/imgui_impl_glfw.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/include/imgui/imgui_impl_opengl3.cpp
)

add_executable(FURNITURE_EXHIBITION
    main.cpp
    glad.c
    InitShader.h
    ${IMGUI_SOURCES}
    ${FURNITURE_EXHIBITION_SOURCES}
)

target_link_libraries(FURNITURE_EXHIBITION PRIVATE CG_COMMON)

# Keep the executable beside the project's shaders and assets for every build configuration.
set_target_properties(FURNITURE_EXHIBITION PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_CURRENT_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_CURRENT_SOURCE_DIR}"
)

# An absolute source path makes shader lookup independent of the IDE working directory.
target_compile_definitions(FURNITURE_EXHIBITION
    PRIVATE
        FURNITURE_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        FURNITURE_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
        FURNITURE_PACK_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/models/furniture_pack_used"
)

# Keep the existing standalone practice files buildable when they exist.
file(GLOB EXAMPLE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/main_*.cpp"
)

file(GLOB SHADER_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.glsl"
)

foreach(SOURCE ${EXAMPLE_SOURCES})
    get_filename_component(EXAMPLE_NAME ${SOURCE} NAME_WE)
    string(REGEX REPLACE "^main_" "CG_CH4_" TARGET_NAME "${EXAMPLE_NAME}")
    string(TOUPPER "${TARGET_NAME}" TARGET_NAME)

    add_executable(${TARGET_NAME}
        ${SOURCE}
        glad.c
        InitShader.h
    )

    add_custom_command(
        TARGET ${TARGET_NAME}
        POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${SHADER_FILES}
            $<TARGET_FILE_DIR:${TARGET_NAME}>
    )

    target_link_libraries(${TARGET_NAME} PRIVATE CG_COMMON)
endforeach()
