cmake_minimum_required(VERSION 3.30)

# Defines the project's name
project(ozz)

# Check if project is top level or a sub project
get_directory_property(is_sub_project PARENT_DIRECTORY)

# Current version
set(OZZ_VERSION_MAJOR 0)
set(OZZ_VERSION_MINOR 17)
set(OZZ_VERSION_PATCH 0)
set(OZZ_VERSION ${OZZ_VERSION_MAJOR}.${OZZ_VERSION_MINOR}.${OZZ_VERSION_PATCH})

# Add project build options
option(BUILD_SHARED_LIBS "Build ozz as shared libraries" OFF)
option(ozz_build_tools "Build tools" ON)
option(ozz_build_fbx "Build Fbx pipeline (Requires Fbx SDK)" ON)
option(ozz_build_gltf "Build glTF importer (Requires c++11)" ON)
option(ozz_build_data "Build data on code change" OFF)
# [junkyard] Executes built tools during the build (dump2ozz reference.json).
option(ozz_build_run_tools "Run tools at build time to regenerate references" OFF)
option(ozz_build_samples "Build samples" ON)
option(ozz_build_howtos "Build howtos" ON)
# [junkyard] Unit tests depend on gtest and std containers, disabled by default.
option(ozz_build_tests "Build unit tests" OFF)
option(ozz_build_simd_ref "Force SIMD math reference implementation" OFF)
option(ozz_build_postfix "Use per config postfix name" ON)
# [junkyard] Junkyard uses msvc DLL runtime (/MD), so does ozz by default.
option(ozz_build_msvc_rt_dll "Select msvc DLL runtime library" ON)

# Checks DLL flags
if(WIN32 AND BUILD_SHARED_LIBS AND NOT ozz_build_msvc_rt_dll)
  message("Forcing ozz_build_msvc_rt_dll to ON as ozz is being built as dll (BUILD_SHARED_LIBS is ON).")
  set(ozz_build_msvc_rt_dll ON)
endif()

if(is_sub_project)
  set(ozz_build_msvc_rt_dll ${ozz_build_msvc_rt_dll} PARENT_SCOPE)
endif()

# [junkyard] Junkyard Core requires c++20.
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
endif()

# Include ozz cmake parameters and scripts
include(CheckCXXCompilerFlag)
include(${PROJECT_SOURCE_DIR}/build-utils/cmake/compiler_settings.cmake)
include(${PROJECT_SOURCE_DIR}/build-utils/cmake/package_settings.cmake)
include(${PROJECT_SOURCE_DIR}/build-utils/cmake/fuse_target.cmake)
include(${PROJECT_SOURCE_DIR}/build-utils/cmake/clang_format.cmake)
include(${PROJECT_SOURCE_DIR}/build-utils/cmake/shared_library.cmake)
# [junkyard] Junkyard Core library, that ozz is built on.
include(${PROJECT_SOURCE_DIR}/build-utils/cmake/junkyard.cmake)

# Add project execution options
option(ozz_run_tests_headless "Run samples without rendering (used for unit tests)" ON)
set(ozz_sample_testing_loops "20" CACHE STRING "Number of loops while running sample tests (used for unit tests)")

# Configure CMake module path
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${PROJECT_SOURCE_DIR}/build-utils/cmake/modules/")

# Detects Fbx SDK, required to build Fbx pipeline.
if(ozz_build_tools AND ozz_build_fbx)
  # Select a msvc runtime compatible with ozz_build_msvc_rt_dll
  set(FBX_SHARED ${BUILD_SHARED_LIBS})
  set(FBX_MSVC_RT_DLL ${ozz_build_msvc_rt_dll})

  # Search for FBX sdk package
  find_package(Fbx 2020)

  # Disables ozz_build_fbx if Fbx SDK isn't found.
  if(NOT FBX_FOUND)
    message("Fbx SDK not found, FBX tools libraries and samples will be skipped.")
    set(ozz_build_fbx OFF)
  endif()

else()
  # Disables fbx if tools are disabled
  set(ozz_build_fbx OFF)
endif()

if(is_sub_project)
  set(ozz_build_fbx ${ozz_build_fbx} PARENT_SCOPE)
endif()

# gltf
if(ozz_build_tools AND ozz_build_gltf)
else()
  set(ozz_build_gltf OFF)
endif()

if(is_sub_project)
  set(ozz_build_gltf ${ozz_build_gltf} PARENT_SCOPE)
endif()

# Enables unit tests.
if(ozz_build_tests)
  enable_testing()
endif()

# Locates media directory.
set(ozz_media_directory "${PROJECT_SOURCE_DIR}/media" CACHE PATH "Media directory")

# Creates temporary directory for tests inputs/outputs.
set(ozz_temp_directory "${PROJECT_BINARY_DIR}/temp" CACHE PATH "Temporary directory")
file(MAKE_DIRECTORY ${ozz_temp_directory})

# Outputs selected options (can be modified by the command line)
message("-- ---------------------------------------------------------")
message("-- Selected options:")
message("-- - BUILD_SHARED_LIBS: " ${BUILD_SHARED_LIBS})
message("-- - ozz_build_tools: " ${ozz_build_tools})
message("-- - ozz_build_fbx: " ${ozz_build_fbx})
message("-- - ozz_build_gltf: " ${ozz_build_gltf})
message("-- - ozz_build_data: " ${ozz_build_data})
message("-- - ozz_build_samples: " ${ozz_build_samples})
message("-- - ozz_build_howtos: " ${ozz_build_howtos})
message("-- - ozz_build_tests: " ${ozz_build_tests})
message("-- - ozz_build_simd_ref: " ${ozz_build_simd_ref})
message("-- - ozz_build_msvc_rt_dll: " ${ozz_build_msvc_rt_dll})
message("-- - ozz_build_postfix: " ${ozz_build_postfix})

# Starts building the sources tree
add_subdirectory(src)

# Continues with howtos
if(ozz_build_howtos AND NOT EMSCRIPTEN)
  add_subdirectory(howtos)
endif()

# Continues with samples
if(ozz_build_samples)
  add_subdirectory(samples)
endif()

# Continues with the tests tree
if(ozz_build_tests AND NOT EMSCRIPTEN)
  add_subdirectory(test)
endif()

install(FILES
  ${PROJECT_SOURCE_DIR}/CHANGES.md
  ${PROJECT_SOURCE_DIR}/LICENSE.md
  ${PROJECT_SOURCE_DIR}/README.md
  DESTINATION "share/doc/ozz-animation/")

# [junkyard] CMAKE_<CONFIG>_POSTFIX only applies to libraries, so all
# configurations of an executable (and its pdb) were written to the same file
# (outputs all go to the binary directory, next to media). With multi-config
# generators (Visual Studio), building Release after Debug overwrote the Debug
# exe and pdb, and the debugger ended up running an optimized binary. Applies
# the same postfixes to executables.
function(ozz_junkyard_postfix_executables _dir)
  get_property(targets DIRECTORY ${_dir} PROPERTY BUILDSYSTEM_TARGETS)
  foreach(target ${targets})
    get_target_property(type ${target} TYPE)
    if(type STREQUAL "EXECUTABLE")
      set_target_properties(${target} PROPERTIES
        DEBUG_POSTFIX "${CMAKE_DEBUG_POSTFIX}"
        RELEASE_POSTFIX "${CMAKE_RELEASE_POSTFIX}"
        MINSIZEREL_POSTFIX "${CMAKE_MINSIZEREL_POSTFIX}"
        RELWITHDEBINFO_POSTFIX "${CMAKE_RELWITHDEBINFO_POSTFIX}")
    endif()
  endforeach()
  get_property(subdirs DIRECTORY ${_dir} PROPERTY SUBDIRECTORIES)
  foreach(subdir ${subdirs})
    ozz_junkyard_postfix_executables(${subdir})
  endforeach()
endfunction()
if(ozz_build_postfix)
  ozz_junkyard_postfix_executables(${PROJECT_SOURCE_DIR})
endif()

# [junkyard] Visual Studio: start with the playback sample. Samples load media
# relative to their binary directory, which is VS default debugger working
# directory ($(ProjectDir)).
if(TARGET sample_playback)
  set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT sample_playback)
endif()
