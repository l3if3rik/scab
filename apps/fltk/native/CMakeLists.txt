cmake_minimum_required(VERSION 3.20)
project(scab_fltk_bridge LANGUAGES C CXX)

if(NOT DEFINED SCAB_FLTK_SOURCE OR NOT EXISTS "${SCAB_FLTK_SOURCE}/CMakeLists.txt")
  message(FATAL_ERROR "FLTK is missing. Run scripts/setup with the fltk backend first.")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
foreach(option BUILD_SHARED_LIBS BUILD_TESTING)
  set(${option} OFF CACHE BOOL "" FORCE)
endforeach()
foreach(option FLTK_BUILD_SHARED_LIBS FLTK_BUILD_TEST FLTK_BUILD_TESTING FLTK_BUILD_EXAMPLES
    FLTK_BUILD_FLUID FLTK_BUILD_FLTK_OPTIONS FLTK_BUILD_FORMS FLTK_BUILD_GL
    FLTK_OPTION_SVG FLTK_OPTION_PRINT_SUPPORT FLTK_OPTION_CAIRO_WINDOW
    FLTK_OPTION_CAIRO_EXT FLTK_USE_SYSTEM_LIBPNG FLTK_USE_SYSTEM_LIBJPEG
    FLTK_USE_SYSTEM_ZLIB FLTK_BACKEND_WAYLAND FLTK_USE_PANGO FLTK_USE_XCURSOR
    FLTK_USE_XINERAMA FLTK_USE_XFIXES)
  set(${option} OFF CACHE BOOL "" FORCE)
endforeach()
add_subdirectory("${SCAB_FLTK_SOURCE}" "${CMAKE_BINARY_DIR}/fltk" EXCLUDE_FROM_ALL)
add_library(scab_fltk STATIC bridge.cpp theme.cpp)
target_link_libraries(scab_fltk PRIVATE fltk)
set(SCAB_LIBRARY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lib")
foreach(target scab_fltk fltk)
  set_target_properties(${target} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${SCAB_LIBRARY_DIR}"
    ARCHIVE_OUTPUT_DIRECTORY_RELEASE "${SCAB_LIBRARY_DIR}"
    ARCHIVE_OUTPUT_DIRECTORY_DEBUG "${SCAB_LIBRARY_DIR}")
endforeach()
if(MSVC)
  target_compile_options(scab_fltk PRIVATE /utf-8)
endif()

option(SCAB_BUILD_TESTS "Build Scab's native bridge regression tests" OFF)
if(SCAB_BUILD_TESTS)
  enable_testing()
  add_executable(scab_fltk_tests bridge_tests.cpp theme.cpp)
  target_link_libraries(scab_fltk_tests PRIVATE fltk)
  get_target_property(SCAB_FLTK_RUNTIME fltk MSVC_RUNTIME_LIBRARY)
  if(SCAB_FLTK_RUNTIME)
    set_property(TARGET scab_fltk_tests PROPERTY MSVC_RUNTIME_LIBRARY "${SCAB_FLTK_RUNTIME}")
  endif()
  if(MSVC)
    target_compile_options(scab_fltk_tests PRIVATE /utf-8)
  endif()
  add_test(NAME scab_fltk_scrollbars COMMAND scab_fltk_tests)
  add_test(NAME scab_fltk_themes COMMAND scab_fltk_tests --themes)
  set_tests_properties(scab_fltk_scrollbars scab_fltk_themes PROPERTIES TIMEOUT 20)
endif()
