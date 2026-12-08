# COPYRIGHT_BEGIN
#
# The MIT License (MIT)
#
# Copyright (c) 2025 Wizzer Works
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.
#
#  For information concerning this header file, contact Mark S. Millard,
#  of Wizzer Works at msm@wizzerworks.com.
#
#  More information concerning Wizzer Works may be found at
#
#  For information concerning this header file, contact Mark S. Millard,
#  of Wizzer Works at msm@wizzerworks.com.
#
#  More information concerning Wizzer Works may be found at
#
#      http://www.wizzerworks.com
#
# COPYRIGHT_END

# Stop if cmake version is below 3.10
cmake_minimum_required(VERSION 3.10 FATAL_ERROR)

# Project name and enable C++ support
project(libmlloaders-rehearsal VERSION 1.0.0 LANGUAGES CXX)

# Require C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Specify Debug postfix
set(CMAKE_DEBUG_POSTFIX "d")

# Optionally enable log4cxx logging
option(WITH_LOG4CXX "Enable log4cxx logging" OFF)

# Check for Magic Lantern environment variables
if (DEFINED ENV{MLE_ROOT})
  message(STATUS "MLE_ROOT=" $ENV{MLE_ROOT})
else()
  message(STATUS "MLE_ROOT NOT SET")
  set(ENV{MLE_ROOT} "/opt/MagicLantern")
  message(STATUS "Using " $ENV{MLE_ROOT})
endif()

# Fail early if one of the required packages cannot be found. The loaders
# are built against the header files installed in $MLE_ROOT by
# mle-core-util, mle-core-dwp and mle-core-mlert, and mle-atk.
foreach(header mle/mlTypes.h mle/MleLoad.h mle/MleSet.h mle/DwpLoad.h mle/MleLoader.h mle/player.h)
  if (NOT EXISTS $ENV{MLE_ROOT}/include/${header})
    message(FATAL_ERROR
      "Could not find $ENV{MLE_ROOT}/include/${header}. "
      "Install mle-core-util, mle-core-dwp and mle-core-mlert into MLE_ROOT first.")
  endif()
endforeach()

# Specify the compiler macro definitions
add_compile_definitions(
  MLE_REHEARSAL
  MLE_DIGITAL_WORKPRINT
  MLE_NOT_UTIL_DLL
  MLE_NOT_RUNTIME_DLL
  MLE_NOT_DWP_DLL
  MLE_INTERNAL
  $<$<CONFIG:Debug>:MLE_DEBUG>)

# Specify the include directories for the header files
include_directories(../../common/include $ENV{MLE_ROOT}/include)

# The loaders library, libmlloaders. Like the autotools build, it is not
# linked against the Magic Lantern libraries.
add_library(mlloaders SHARED
  ../../common/src/loadDwp.cxx
  ../../common/src/loadSet.cxx
  ../../common/src/mlLoaders.cxx)
set_target_properties(mlloaders PROPERTIES VERSION 1.0.0 SOVERSION 1)
target_compile_options(mlloaders PRIVATE $<$<CONFIG:Debug>:-O0>)

if (WITH_LOG4CXX)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(LOG4CXX REQUIRED IMPORTED_TARGET liblog4cxx)
  target_compile_definitions(mlloaders PRIVATE HAVE_LOG4CXX)
  target_link_libraries(mlloaders PRIVATE PkgConfig::LOG4CXX)
endif()

install(TARGETS mlloaders LIBRARY DESTINATION lib/rehearsal)
install(FILES ../../common/include/mle/mlLoaders.h DESTINATION include/mle)

# Uninstall libraries
add_custom_target("uninstall" COMMENT "Uninstall installed files")
add_custom_command(
  TARGET "uninstall"
  POST_BUILD
  COMMENT "Uninstall files with install_manifest.txt"
  COMMAND xargs rm -vf < install_manifest.txt || echo Nothing in
          install_manifest.txt to be uninstalled!)
