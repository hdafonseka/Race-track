cmake_minimum_required(VERSION 3.16)
project(RaceTrackBuilder3D LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(USE_FETCHCONTENT "Fetch external dependencies" ON)
option(BUILD_TESTS "Build tests" OFF)

# Force macOS Homebrew include path if present
if(APPLE)
  if(EXISTS /opt/homebrew/include)
    include_directories(/opt/homebrew/include)
  endif()
endif()

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

if(USE_FETCHCONTENT)
  include(FetchContent)
  # GLFW
  FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG latest
  )
  FetchContent_MakeAvailable(glfw)
  # glm
  FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG master
  )
  FetchContent_MakeAvailable(glm)
  # ImGui
  FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG docking
  )
  FetchContent_MakeAvailable(imgui)
endif()

# Manual glad integration (external/glad expected with include/ and src/glad.c)
set(GLAD_ROOT ${CMAKE_SOURCE_DIR}/external/glad)
if(EXISTS ${GLAD_ROOT}/src/glad.c AND EXISTS ${GLAD_ROOT}/include/glad/glad.h)
  add_library(glad STATIC ${GLAD_ROOT}/src/glad.c)
  target_include_directories(glad PUBLIC ${GLAD_ROOT}/include)
elseif(USE_FETCHCONTENT)
  # Fetch glad if not vendored and FetchContent enabled
  include(FetchContent)
  FetchContent_Declare(glad
    GIT_REPOSITORY https://github.com/Dav1dde/glad.git
    GIT_TAG master
  )
  FetchContent_MakeAvailable(glad)
else()
  message(WARNING "GLAD not found in external/glad. Please generate glad (OpenGL 3.3 Core) and place glad.c + glad.h + khrplatform.h under external/glad/src and external/glad/include respectively.")
endif()

# ImGui setup
if(USE_FETCHCONTENT)
  set(IMGUI_DIR ${imgui_SOURCE_DIR})
  add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
  )
  target_include_directories(imgui PUBLIC 
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
  )
  target_link_libraries(imgui PUBLIC glfw glad)
endif()

add_subdirectory(src)
