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
#      http://www.wizzerworks.com
#
# COPYRIGHT_END

# Stop if cmake version is below 3.10
cmake_minimum_required(VERSION 3.10 FATAL_ERROR)

# Project name and enable C++ support
project(dumpmedia VERSION 1.0.0 LANGUAGES C CXX)

# Require C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Specify where to find CMake modules
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

# Turn on verbose mode.
set(CMAKE_VERBOSE_MAKEFILE ON)

# Specify Debug postfix
set(CMAKE_DEBUG_POSTFIX "d")

message(STATUS "***** Processing dumpmedia *****")

# Fail early if one of the required packages cannot be found
include(FindMLUTIL)
find_package(MLUTIL REQUIRED)
include(FindMLMATH)
find_package(MLMATH REQUIRED)
# When built as part of the mastering project, libDPPGen is built in this
# same project; otherwise (standalone) it must be installed in MLE_ROOT.
if(TARGET dppgenShared)
  set(DPPGEN_LIBRARIES dppgenShared)
else()
  include(FindDPPGEN)
  find_package(DPPGEN REQUIRED)
endif()
include(FindDWP)
find_package(DWP REQUIRED)
find_package(PkgConfig REQUIRED)

# Check for Magic Lantern environment variables
if (DEFINED ENV{MLE_ROOT})
  message(STATUS "MLE_ROOT=" $ENV{MLE_ROOT})
else()
  message(STATUS "MLE_ROOT NOT SET")
  set(ENV{MLE_ROOT} "/opt/MagicLantern")
  message(STATUS "Using " $ENV{MLE_ROOT})
endif()

# Specify the executable

# Specify the include directories for the header files
include_directories(
  include
  ../../common/include
  ../../../runtime/common/include
  $ENV{MLE_ROOT}/include)

# Specify the compiler macro definitions
add_compile_definitions(
  MLE_NOT_UTIL_DLL
  MLE_NOT_MATH_DLL
  MLE_NOT_DWP_DLL)

# Specify the executable target.
add_executable(dumpmedia ../../common/src/dumpmedia/dumpmedia.cpp)

target_compile_options(dumpmedia
  PRIVATE
    $<$<CONFIG:Debug>:-O0>
    $<$<CONFIG:Release>:>)

target_compile_definitions(dumpmedia
  PRIVATE
    $<$<CONFIG:Debug>: MLE_DEBUG DEBUG>
    $<$<CONFIG:Release>:>)

# Link the static libraries, as the autotools build (Makefile.am) does.
set(dumpmedia_LIBRARIES
  ${DPPGEN_LIBRARIES}
  debug $ENV{MLE_ROOT}/lib/libdppd.a optimized $ENV{MLE_ROOT}/lib/libdpp.a
  debug $ENV{MLE_ROOT}/lib/libdwpd.a optimized $ENV{MLE_ROOT}/lib/libdwp.a
  debug $ENV{MLE_ROOT}/lib/libplayprintd.a optimized $ENV{MLE_ROOT}/lib/libplayprint.a
  debug $ENV{MLE_ROOT}/lib/libmlmathd.a optimized $ENV{MLE_ROOT}/lib/libmlmath.a
  debug $ENV{MLE_ROOT}/lib/libmlutild.a optimized $ENV{MLE_ROOT}/lib/libmlutil.a
  ${CMAKE_DL_LIBS})

target_link_libraries(dumpmedia ${dumpmedia_LIBRARIES})

# Install the executable
install(
    TARGETS
      dumpmedia
    DESTINATION
      bin)
