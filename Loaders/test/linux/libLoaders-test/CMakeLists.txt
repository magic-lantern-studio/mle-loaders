cmake_minimum_required(VERSION 3.14 FATAL_ERROR)

project(libLoaders-test LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The flavor of the loaders to test.
set(LOADERS_FLAVOR rehearsal CACHE STRING "rehearsal, inventor or runtime")
set_property(CACHE LOADERS_FLAVOR PROPERTY STRINGS rehearsal inventor runtime)
if (NOT LOADERS_FLAVOR MATCHES "^(rehearsal|inventor|runtime)$")
  message(FATAL_ERROR "LOADERS_FLAVOR must be rehearsal, inventor or runtime")
endif()

if (NOT DEFINED ENV{MLE_ROOT})
  set(ENV{MLE_ROOT} "/opt/MagicLantern")
endif()
message(STATUS "MLE_ROOT=" $ENV{MLE_ROOT})

find_package(GTest REQUIRED)

# The tests run against the installed libmlloaders, libmlert (in lib/<flavor>)
# and the libraries that they need. A Debug build uses the Debug libraries.
set(LOADERS_LIBS mlloaders mlert)
if (LOADERS_FLAVOR STREQUAL "runtime")
  list(APPEND LOADERS_LIBS dpp playprint dwp mlmath mlutil)
else()
  list(APPEND LOADERS_LIBS dwp mlmath mlutil)
endif()
foreach(lib ${LOADERS_LIBS})
  string(TOUPPER ${lib} upper)
  if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(names ${lib}d ${lib})
  else()
    set(names ${lib} ${lib}d)
  endif()
  find_library(${upper}_LIBRARY
    NAMES ${names}
    HINTS $ENV{MLE_ROOT}/lib/${LOADERS_FLAVOR} $ENV{MLE_ROOT}/lib
    NO_DEFAULT_PATH)
  if (NOT ${upper}_LIBRARY)
    message(FATAL_ERROR "Could not find lib${lib} in $ENV{MLE_ROOT}/lib.")
  endif()
  message(STATUS "Using ${${upper}_LIBRARY}")
  list(APPEND LOADERS_LIBRARIES ${${upper}_LIBRARY})
endforeach()

# The macros must match the library build.
add_compile_definitions(
  MLE_NOT_UTIL_DLL
  MLE_NOT_MATH_DLL
  MLE_NOT_DWP_DLL
  MLE_NOT_RUNTIME_DLL
  MLE_INTERNAL
  ML_MATH_DEBUG=0
  ML_FIXED_POINT=0
  $<$<CONFIG:Debug>:MLE_DEBUG>
  $<$<CONFIG:Debug>:DEBUG>)
set(LOADERS_SYSTEM_LIBS)
if (LOADERS_FLAVOR STREQUAL "runtime")
  add_compile_definitions(MLE_DIGITAL_PLAYPRINT)
  set(LOADERS_TESTS testPlayprintLoaders.cxx)
else()
  add_compile_definitions(MLE_DIGITAL_WORKPRINT)
  set(LOADERS_TESTS testWorkprintLoaders.cxx testSetLoading.cxx testItems.cxx)
  if (LOADERS_FLAVOR STREQUAL "rehearsal")
    list(APPEND LOADERS_TESTS testToolItems.cxx)
  endif()
  if (LOADERS_FLAVOR STREQUAL "rehearsal")
    add_compile_definitions(MLE_REHEARSAL)
    find_package(X11 REQUIRED)
    set(LOADERS_SYSTEM_LIBS X11::X11)
  endif()
endif()

add_executable(loadersTest ${LOADERS_TESTS})
target_include_directories(loadersTest PRIVATE $ENV{MLE_ROOT}/include)
target_compile_definitions(loadersTest PRIVATE
  LOADERS_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
# A set class that the tests load with mlLoadDSO. It is built in dso/, which is
# not on the default search path; the program resolves its symbols.
if (NOT LOADERS_FLAVOR STREQUAL "runtime")
  set(LOADERS_DSO_DIR ${CMAKE_CURRENT_BINARY_DIR}/dso)
  add_library(DsoSet MODULE DsoSet.cxx)
  target_include_directories(DsoSet PRIVATE $ENV{MLE_ROOT}/include)
  set_target_properties(DsoSet PROPERTIES
    PREFIX "" LIBRARY_OUTPUT_DIRECTORY ${LOADERS_DSO_DIR})
  target_compile_definitions(loadersTest PRIVATE LOADERS_DSO_DIR="${LOADERS_DSO_DIR}")
  add_dependencies(loadersTest DsoSet)
endif()
target_link_libraries(loadersTest
  ${LOADERS_LIBRARIES}
  ${LOADERS_SYSTEM_LIBS}
  GTest::gtest_main
  ${CMAKE_DL_LIBS})
include(GoogleTest)
enable_testing()
gtest_discover_tests(loadersTest
  DISCOVERY_TIMEOUT 30
  PROPERTIES ENVIRONMENT
    "LD_LIBRARY_PATH=$ENV{MLE_ROOT}/lib/${LOADERS_FLAVOR}:$ENV{MLE_ROOT}/lib")
