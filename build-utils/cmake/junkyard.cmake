# [junkyard] Builds Junkyard Core (extern/junkyard/Core) as a static library
# that ozz libraries are built on top of. Core sources are synced from the
# Junkyard repository with build-utils/junkyard/sync-junkyard-core.bat.
#
# When ozz is a sub project of Junkyard (or any project already providing a
# Junkyard Core target), set ozz_junkyard_core_target to that target name so
# ozz links with it instead of building its own copy.

set(ozz_junkyard_dir "${PROJECT_SOURCE_DIR}/extern/junkyard" CACHE PATH "Junkyard root, containing Core/ directory")
set(ozz_junkyard_core_target "" CACHE STRING "Existing Junkyard Core target to link with (empty to build extern/junkyard/Core)")

if(ozz_junkyard_core_target)
  add_library(ozz_junkyard_core INTERFACE)
  target_link_libraries(ozz_junkyard_core INTERFACE ${ozz_junkyard_core_target})
  target_include_directories(ozz_junkyard_core SYSTEM INTERFACE ${ozz_junkyard_dir})
  return()
endif()

# All Core/*.cpp files are compiled, as Junkyard's own CMake does. Platform
# specific files (SystemWin.cpp, SystemPosix.cpp...) are guarded by PLATFORM_*
# macros. 3rd parties are #included by Core sources.
file(GLOB ozz_junkyard_core_sources CONFIGURE_DEPENDS ${ozz_junkyard_dir}/Core/*.cpp)
if(NOT ozz_junkyard_core_sources)
  message(FATAL_ERROR "Junkyard Core sources not found in ${ozz_junkyard_dir}/Core. Run build-utils/junkyard/sync-junkyard-core.bat")
endif()

add_library(ozz_junkyard_core STATIC ${ozz_junkyard_core_sources})

# Junkyard Core requires c++20.
target_compile_features(ozz_junkyard_core PUBLIC cxx_std_20)

# Core headers are treated as system headers, so ozz strict warnings (/W4 -Wall
# as errors) don't apply to them.
target_include_directories(ozz_junkyard_core SYSTEM PUBLIC ${ozz_junkyard_dir})

# Junkyard code isn't warning free with ozz warning levels.
target_link_libraries(ozz_junkyard_core PRIVATE ozz_suppress_warnings)

if(WIN32)
  # Also needed by clang on Windows, ozz only defines it for msvc.
  target_compile_definitions(ozz_junkyard_core PUBLIC _CRT_SECURE_NO_WARNINGS)
endif()

if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  target_compile_options(ozz_junkyard_core PRIVATE /wd4005)
else()
  # Junkyard asserts are keyed on _DEBUG, which msvc defines but not gcc/clang.
  target_compile_definitions(ozz_junkyard_core PUBLIC $<$<CONFIG:Debug>:_DEBUG>)
  target_compile_options(ozz_junkyard_core PRIVATE -fno-exceptions -fno-rtti)
endif()

if(WIN32)
  target_link_libraries(ozz_junkyard_core PUBLIC ws2_32 dbghelp shell32 ole32)
elseif(APPLE)
  target_link_libraries(ozz_junkyard_core PUBLIC "-framework Foundation")
else()
  find_package(Threads REQUIRED)
  target_link_libraries(ozz_junkyard_core PUBLIC Threads::Threads ${CMAKE_DL_LIBS})
endif()

set_target_properties(ozz_junkyard_core PROPERTIES FOLDER "extern")
