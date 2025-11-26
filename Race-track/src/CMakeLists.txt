# src/CMakeLists.txt

# Collect all .cpp files under src/
file(GLOB_RECURSE APP_SRC CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
)

# Create the executable
add_executable(racetrack ${APP_SRC})

# Include this src folder for your own headers (algorithms/, editor/, graphics/, etc.)
target_include_directories(racetrack PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

#
# ---- Link GLFW ----
#
# glfw target is created in the root CMakeLists via FetchContent_Declare/MakeAvailable
if(TARGET glfw)
    target_link_libraries(racetrack PRIVATE glfw)
else()
    # Fallback: try system GLFW (rarely needed if FetchContent is ON)
    find_package(PkgConfig)
    if(PKG_CONFIG_FOUND)
        pkg_check_modules(GLFW REQUIRED glfw3)
        target_include_directories(racetrack PRIVATE ${GLFW_INCLUDE_DIRS})
        target_link_libraries(racetrack PRIVATE ${GLFW_LIBRARIES})
    else()
        message(FATAL_ERROR "GLFW target not found and pkg-config is not available.")
    endif()
endif()

#
# ---- Link GLAD ----
#
# Prefer the glad target defined in the root CMakeLists:
#   add_library(glad STATIC external/glad/src/glad.c)
if(TARGET glad)
    target_link_libraries(racetrack PRIVATE glad)
else()
    # Manual fallback: use external/glad if it exists
    if(EXISTS ${CMAKE_SOURCE_DIR}/external/glad/src/glad.c)
        add_library(glad_manual STATIC ${CMAKE_SOURCE_DIR}/external/glad/src/glad.c)
        target_include_directories(glad_manual PUBLIC ${CMAKE_SOURCE_DIR}/external/glad/include)
        target_link_libraries(racetrack PRIVATE glad_manual)
    else()
        message(FATAL_ERROR "No GLAD target or source found. Place glad under external/glad or enable USE_FETCHCONTENT.")
    endif()
endif()

#
# ---- Link ImGui ----
#
if(TARGET imgui)
    target_link_libraries(racetrack PRIVATE imgui)
else()
    message(WARNING "ImGui target not found. UI features may not work.")
endif()

#
# ---- Link GLM ----
#
# glm target is created by FetchContent in the root CMakeLists
if(TARGET glm)
    # glm is header-only, but linking the target is fine
    target_link_libraries(racetrack PRIVATE glm)
else()
    # Fallback: use system glm from Homebrew
    find_path(GLM_INCLUDE_DIR NAMES glm/glm.hpp PATHS /opt/homebrew/include /usr/local/include)
    if(GLM_INCLUDE_DIR)
        message(STATUS "Using system glm: ${GLM_INCLUDE_DIR}")
        target_include_directories(racetrack PRIVATE ${GLM_INCLUDE_DIR})
    else()
        message(FATAL_ERROR "glm not found. Install with: brew install glm")
    endif()
endif()

#
# ---- OpenGL ----
#
find_package(OpenGL REQUIRED)
if (TARGET OpenGL::GL)
    target_link_libraries(racetrack PRIVATE OpenGL::GL)
else()
    target_link_libraries(racetrack PRIVATE ${OPENGL_gl_LIBRARY})
endif()

#
# ---- macOS Homebrew paths (extra safety) ----
#
if(APPLE)
    include_directories(/opt/homebrew/include)
    link_directories(/opt/homebrew/lib)
endif()

#
# ---- Warnings ----
#
if (MSVC)
    target_compile_options(racetrack PRIVATE /W4 /permissive-)
else()
    target_compile_options(racetrack PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()