



include(FetchContent)
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

if(NSMBU_HAS_VULKAN)
  find_package(Vulkan 1.3 REQUIRED)
  if(NOT NSMBU_BUNDLED_DEPS)
    find_package(glslang CONFIG QUIET)
  endif()
  if(NOT TARGET glslang::glslang)
    set(ENABLE_GLSLANG_BINARIES OFF CACHE BOOL "" FORCE)
    set(ENABLE_OPT OFF CACHE BOOL "" FORCE)
    set(GLSLANG_TESTS OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(glslang
      URL https://github.com/KhronosGroup/glslang/archive/refs/tags/16.7.0.tar.gz
      URL_HASH SHA256=68b6beb0d4575fdac61b0530a46a427993543124f751fd08954048b4bf6ec04e)
    FetchContent_MakeAvailable(glslang)


    set(GLSLANG_SHIM "${CMAKE_BINARY_DIR}/glslang-include")
    file(COPY "${glslang_SOURCE_DIR}/SPIRV/" DESTINATION "${GLSLANG_SHIM}/glslang/SPIRV"
         FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")
    target_include_directories(SPIRV INTERFACE "$<BUILD_INTERFACE:${GLSLANG_SHIM}>")
  endif()
endif()

if(NSMBU_SDL_HOST)
  find_package(SDL3 CONFIG QUIET HINTS "$ENV{VULKAN_SDK}")
  if(NOT TARGET SDL3::SDL3)
    set(SDL_TESTS OFF CACHE BOOL "" FORCE)
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
    set(SDL_SHARED ON CACHE BOOL "" FORCE)

    if(NSMBU_SETUP_GUI)
      set(SDL_STATIC ON CACHE BOOL "" FORCE)
    else()
      set(SDL_STATIC OFF CACHE BOOL "" FORCE)
    endif()
    FetchContent_Declare(SDL3
      URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz
      URL_HASH SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427)
    FetchContent_MakeAvailable(SDL3)
  endif()
endif()

set(ZLIB_USE_STATIC_LIBS ON)
if(NOT NSMBU_BUNDLED_DEPS)
  find_package(ZLIB QUIET)
endif()
if(NOT TARGET ZLIB::ZLIB)
  set(ZLIB_BUILD_TESTING OFF CACHE BOOL "" FORCE)
  set(ZLIB_BUILD_SHARED OFF CACHE BOOL "" FORCE)
  set(ZLIB_BUILD_STATIC ON CACHE BOOL "" FORCE)
  FetchContent_Declare(zlib
    URL https://github.com/madler/zlib/archive/refs/tags/v1.4.tar.gz
    URL_HASH SHA256=4331355048e286908260fdbeaa0b8cf75ceaf2907c75855a093a6487c7032aaa)
  FetchContent_MakeAvailable(zlib)
  if(NOT TARGET ZLIB::ZLIB)
    add_library(ZLIB::ZLIB ALIAS zlibstatic)
  endif()
endif()

if(NSMBU_SDL_HOST)
  if(NOT NSMBU_BUNDLED_DEPS)
    find_path(LZ4_INCLUDE_DIR lz4.h)
    find_library(LZ4_LIBRARY NAMES lz4)
  endif()
  if(NOT LZ4_INCLUDE_DIR OR NOT LZ4_LIBRARY)
    set(LZ4_BUILD_CLI OFF CACHE BOOL "" FORCE)
    set(LZ4_BUILD_LEGACY_LZ4C OFF CACHE BOOL "" FORCE)
    set(LZ4_BUNDLED_MODE ON)
    FetchContent_Declare(lz4
      URL https://github.com/lz4/lz4/archive/refs/tags/v1.11.1.tar.gz
      URL_HASH SHA256=683fed08a844ad012196381e40badf80c0bbe4962959761416d41c9e67d77ec7
      SOURCE_SUBDIR build/cmake)
    FetchContent_MakeAvailable(lz4)
  endif()
endif()
