# GLOWTIDE2 - one CMake tree for the Windows dev build and the Android libmain.so (TECH_SPEC 2.1).
# Desktop: scripts/build-desktop.ps1 (native CMake 4.x, Ninja, llvm-mingw clang).
# Android: android/ Gradle project points externalNativeBuild here (SDK CMake 3.22.1, NDK r29).
# Browser: scripts/build-web.ps1 (Emscripten: WebAssembly and WebGL 2, the page from web/shell.html).

cmake_minimum_required(VERSION 3.22)
project(glowtide2 VERSION 0.2.0 LANGUAGES C CXX)  # (android/app/build.gradle versionName is kept the same)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 11)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# Sanitizer build of the tests and the headless tool (P6): no counted operator new, dynamic link.
option(G2_SANITIZE "AddressSanitizer + UBSan build of the tests and the headless tool" OFF)
# Development builds (Debug, RelWithDebInfo) keep the dev-only tools such as the level stepper; Release drops them.
if(NOT CMAKE_BUILD_TYPE STREQUAL "Release")
  add_compile_definitions(G2_DEV=1)
endif()
set(G2_STATIC_LINK -static)
if(G2_SANITIZE)
  add_compile_definitions(G2_SANITIZE=1)
  set(G2_STATIC_LINK "")
endif()

set(G2_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
set(G2_TP ${G2_ROOT}/third_party)
set(G2_GEN ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${G2_GEN})
if(NOT EXISTS ${G2_TP}/SDL/CMakeLists.txt)
  message(FATAL_ERROR "third_party/SDL is missing - run scripts/fetch-deps.ps1")
endif()

# Owner's rule: at most 4 parallel jobs, also for the Ninja that Gradle starts.
set(G2_MAX_JOBS 4 CACHE STRING "Parallel compile and link jobs (Ninja job pool)")
set_property(GLOBAL APPEND PROPERTY JOB_POOLS g2_jobs=${G2_MAX_JOBS})
set(CMAKE_JOB_POOL_COMPILE g2_jobs)
set(CMAKE_JOB_POOL_LINK g2_jobs)

if(ANDROID AND CMAKE_BUILD_TYPE STREQUAL "Release")
  add_compile_options(-g)  # unstripped libraries are kept beside the release APK
endif()

# ---- SDL3: static on the desktop, shared on Android ---------------------------------------------------------
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
# Subsystems the game never uses (the Android Java glue's own ones, joystick, haptic, hidapi, sensor, stay on).
set(SDL_VULKAN OFF CACHE BOOL "" FORCE)
set(SDL_GPU OFF CACHE BOOL "" FORCE)
set(SDL_RENDER OFF CACHE BOOL "" FORCE)
set(SDL_CAMERA OFF CACHE BOOL "" FORCE)
set(SDL_DIALOG OFF CACHE BOOL "" FORCE)
set(SDL_TRAY OFF CACHE BOOL "" FORCE)
if(ANDROID)
  set(SDL_SHARED ON CACHE BOOL "" FORCE)
  set(SDL_STATIC OFF CACHE BOOL "" FORCE)
else()
  set(SDL_SHARED OFF CACHE BOOL "" FORCE)
  set(SDL_STATIC ON CACHE BOOL "" FORCE)
endif()
add_subdirectory(${G2_TP}/SDL ${CMAKE_CURRENT_BINARY_DIR}/SDL)

# ---- Build stamp ---------------------------------------------------------------------------------------------
set(G2_BUILD_NUMBER 0 CACHE STRING "The GitHub release's build number (docs/RELEASE_PIPELINE.md); 0 for a local build")
add_custom_target(g2_stamp
  COMMAND ${CMAKE_COMMAND} -DOUT=${G2_GEN}/build_stamp.h -DVERSION=${PROJECT_VERSION} -DROOT=${G2_ROOT}
          -DBUILD_NUMBER=${G2_BUILD_NUMBER}
          -P ${G2_ROOT}/cmake/BuildStamp.cmake
  BYPRODUCTS ${G2_GEN}/build_stamp.h
  COMMENT "build stamp")

# ---- Shaders: validated as GLSL ES 3.00 with their prelude, embedded as raw strings (TECH_SPEC 2.1, 5.1) -------
file(GLOB G2_SHADER_FILES CONFIGURE_DEPENDS ${G2_ROOT}/shaders/*.vert ${G2_ROOT}/shaders/*.frag)
file(GLOB G2_SHADER_PRELUDES CONFIGURE_DEPENDS ${G2_ROOT}/shaders/*.glsl)
find_program(G2_GLSLANG glslangValidator HINTS $ENV{VULKAN_SDK}/Bin C:/VulkanSDK/1.4.363.0/Bin)
set(G2_SHADER_STAMPS)
if(G2_GLSLANG)
  foreach(src ${G2_SHADER_FILES})
    get_filename_component(name ${src} NAME)
    set(stamp ${G2_GEN}/glsl/${name}.ok)
    add_custom_command(OUTPUT ${stamp}
      COMMAND ${CMAKE_COMMAND} -DIN=${src} -DSHADERS=${G2_ROOT}/shaders -DOUT=${G2_GEN}/glsl/${name}
              -DGLSLANG=${G2_GLSLANG} -DSTAMP=${stamp} -P ${G2_ROOT}/cmake/ValidateShader.cmake
      DEPENDS ${src} ${G2_SHADER_PRELUDES} ${G2_ROOT}/cmake/ValidateShader.cmake
      COMMENT "glslangValidator ${name}"
      VERBATIM)
    list(APPEND G2_SHADER_STAMPS ${stamp})
  endforeach()
else()
  message(WARNING "glslangValidator not found: shaders are not validated at build time")
endif()
add_custom_command(OUTPUT ${G2_GEN}/shader_sources.inc
  COMMAND ${CMAKE_COMMAND} -DSHADERS=${G2_ROOT}/shaders -DOUT=${G2_GEN}/shader_sources.inc -P ${G2_ROOT}/cmake/EmbedShaders.cmake
  DEPENDS ${G2_SHADER_FILES} ${G2_SHADER_PRELUDES} ${G2_ROOT}/cmake/EmbedShaders.cmake ${G2_SHADER_STAMPS}
  COMMENT "embed shaders"
  VERBATIM)
add_custom_target(g2_shaders DEPENDS ${G2_GEN}/shader_sources.inc)

set(G2_WARN -Wall -Wextra -Wno-missing-field-initializers -Werror)
set(G2_LANG_FLAGS $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions -fno-rtti> -fno-math-errno)

# ---- Libraries -----------------------------------------------------------------------------------------------
file(GLOB G2_CORE_SRC CONFIGURE_DEPENDS ${G2_ROOT}/src/core/*.cpp)
if(G2_SANITIZE)
  list(FILTER G2_CORE_SRC EXCLUDE REGEX "alloc_counter\\.cpp$")
endif()
add_library(g2_core STATIC ${G2_CORE_SRC})
target_include_directories(g2_core PUBLIC ${G2_ROOT}/src ${G2_GEN})
target_compile_options(g2_core PUBLIC ${G2_LANG_FLAGS} PRIVATE ${G2_WARN})
add_dependencies(g2_core g2_stamp)
if(ANDROID)
  target_link_libraries(g2_core PUBLIC log)
endif()

file(GLOB G2_SIM_SRC CONFIGURE_DEPENDS ${G2_ROOT}/src/sim/*.cpp)
add_library(g2_sim STATIC ${G2_SIM_SRC})
target_link_libraries(g2_sim PUBLIC g2_core)
# Determinism (TECH_SPEC 4.2): no contraction, no fast-math; optimised even in Debug so bots and soaks are fast.
target_compile_options(g2_sim PRIVATE ${G2_WARN} -ffp-contract=off $<$<CONFIG:Debug>:-O2>)

file(GLOB G2_AUDIO_SRC CONFIGURE_DEPENDS ${G2_ROOT}/src/audio/*.cpp)
add_library(g2_audio STATIC ${G2_AUDIO_SRC})
target_link_libraries(g2_audio PUBLIC g2_core)
target_compile_options(g2_audio PRIVATE ${G2_WARN} $<$<CONFIG:Debug>:-O2>)

file(GLOB G2_APP_SRC CONFIGURE_DEPENDS ${G2_ROOT}/src/gfx/*.cpp ${G2_ROOT}/src/game/*.cpp ${G2_ROOT}/src/platform/*.cpp)

if(ANDROID)
  add_library(main SHARED ${G2_APP_SRC})
  target_link_libraries(main PRIVATE g2_sim g2_audio g2_core SDL3::SDL3-shared GLESv3 EGL android log)
  target_compile_options(main PRIVATE ${G2_WARN})
  target_link_options(main PRIVATE -Wl,--no-undefined -Wl,-z,max-page-size=16384)
  add_dependencies(main g2_shaders)
elseif(EMSCRIPTEN)
  # One thread (a page served over plain HTTP has no SharedArrayBuffer), WebGL 2 for OpenGL ES 3.0, the canvas and the
  # loading line from web/shell.html; index.html, index.js and index.wasm in the build directory.
  add_executable(glowtide2 ${G2_APP_SRC})
  set_target_properties(glowtide2 PROPERTIES OUTPUT_NAME index SUFFIX ".html")
  target_link_libraries(glowtide2 PRIVATE g2_sim g2_audio g2_core SDL3::SDL3-static)
  target_compile_options(glowtide2 PRIVATE ${G2_WARN})
  target_link_options(glowtide2 PRIVATE -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sGL_ENABLE_GET_PROC_ADDRESS=1
    -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=64MB -sSTACK_SIZE=2MB -sENVIRONMENT=web
    "SHELL:--shell-file ${G2_ROOT}/web/shell.html" $<$<CONFIG:Release>:-O3>)
  set_property(TARGET glowtide2 APPEND PROPERTY LINK_DEPENDS ${G2_ROOT}/web/shell.html)
  add_dependencies(glowtide2 g2_shaders)
else()
  add_executable(glowtide2 ${G2_APP_SRC})
  target_include_directories(glowtide2 SYSTEM PRIVATE ${G2_TP}/khronos)
  target_link_libraries(glowtide2 PRIVATE g2_sim g2_audio g2_core SDL3::SDL3-static)
  target_compile_options(glowtide2 PRIVATE ${G2_WARN})
  target_link_options(glowtide2 PRIVATE ${G2_STATIC_LINK})
  add_dependencies(glowtide2 g2_shaders)

  add_executable(glowtide2_headless ${G2_ROOT}/src/tools/headless.cpp ${G2_ROOT}/src/tools/audio_render.cpp
    ${G2_ROOT}/src/game/feedback.cpp)
  target_link_libraries(glowtide2_headless PRIVATE g2_sim g2_audio g2_core)
  target_compile_options(glowtide2_headless PRIVATE ${G2_WARN})
  target_link_options(glowtide2_headless PRIVATE ${G2_STATIC_LINK})

  add_executable(glowtide2_tests ${G2_ROOT}/src/tools/tests.cpp ${G2_ROOT}/src/tools/tests_sim.cpp ${G2_ROOT}/src/gfx/palette.cpp
    ${G2_ROOT}/src/gfx/camera.cpp ${G2_ROOT}/src/gfx/text.cpp ${G2_ROOT}/src/game/save.cpp
    ${G2_ROOT}/src/game/feedback.cpp)
  target_link_libraries(glowtide2_tests PRIVATE g2_sim g2_audio g2_core)
  target_compile_options(glowtide2_tests PRIVATE ${G2_WARN})
  target_link_options(glowtide2_tests PRIVATE ${G2_STATIC_LINK})
endif()
