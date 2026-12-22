# Unit tests of the Digital Playprint libraries and tools for Windows 11, built
# with Visual Studio 2022 or later. The tests are the ones in
# ../../linux/libDPP-test. See README.md for how to build and run them.

cmake_minimum_required(VERSION 3.22 FATAL_ERROR)

project(libDPP-test VERSION 1.0.0 LANGUAGES CXX)

if (NOT WIN32 OR NOT MSVC)
  message(FATAL_ERROR
    "This build is for Windows. The Linux build is in ../../linux/libDPP-test.")
endif()
if (NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "libdpp is built for x64. Configure with -A x64.")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CONFIGURATION_TYPES Debug Release CACHE STRING "" FORCE)

# The static libraries link the C runtime statically. The tests must use the
# same one.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# The tests run against the static libraries that the Debug and Release
# configurations install into MLE_ROOT\lib64\tools. Debug libraries end in "d".
set(MLE_ROOT "$ENV{MLE_ROOT}" CACHE PATH "The Magic Lantern installation to test")
file(TO_CMAKE_PATH "${MLE_ROOT}" root)
set(MLE_LIB_DIR ${root}/lib64/tools)
if (NOT EXISTS ${MLE_LIB_DIR}/DPP.lib AND NOT EXISTS ${MLE_LIB_DIR}/DPPd.lib)
  message(FATAL_ERROR
    "Could not find libdpp in '${MLE_LIB_DIR}'. Set MLE_ROOT, and build the "
    "solutions of DigitalPlayprint first (see README.md).")
endif()
message(STATUS "Using libdpp in ${MLE_LIB_DIR}")

set(MLE_LIBRARIES "")
foreach(lib DPPGen DPP DPPBase DPPModel DPPType playprint
            DWP DWPBase DWPModel DWPType mlmath mlutil)
  list(APPEND MLE_LIBRARIES ${MLE_LIB_DIR}/${lib}$<$<CONFIG:Debug>:d>.lib)
endforeach()

include(FetchContent)
set(gtest_force_shared_crt OFF CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_Declare(googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.17.0
  GIT_SHALLOW ON)
FetchContent_MakeAvailable(googletest)

set(TEST_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../linux/libDPP-test)
cmake_path(NORMAL_PATH TEST_DIR)

# libdwp only treats a path that starts with "/" as absolute, so the tests are
# given their directories without the drive letter. The build tree therefore
# has to be on the same drive as the sources.
string(REGEX REPLACE "^[A-Za-z]:" "" TEST_DIR_NO_DRIVE "${TEST_DIR}")
string(SUBSTRING "${TEST_DIR}" 0 2 source_drive)
string(SUBSTRING "${CMAKE_CURRENT_BINARY_DIR}" 0 2 build_drive)
string(TOLOWER "${source_drive}" source_drive)
string(TOLOWER "${build_drive}" build_drive)
if (NOT source_drive STREQUAL build_drive)
  message(FATAL_ERROR "The build folder must be on the same drive as the sources.")
endif()

# The files that the tests write go in the build tree.
set(TMP_DIR ${CMAKE_CURRENT_BINARY_DIR}/tmp)
file(MAKE_DIRECTORY ${TMP_DIR})
string(REGEX REPLACE "^[A-Za-z]:" "" TMP_DIR_NO_DRIVE "${TMP_DIR}")

# MLE_DEBUG must match the library build because it changes the layout of some
# of its classes.
add_compile_definitions(
  MLE_NOT_UTIL_DLL
  MLE_NOT_MATH_DLL
  MLE_NOT_DWP_DLL
  MLE_NOT_DPP_DLL
  $<$<CONFIG:Debug>:MLE_DEBUG>)

# /FI: compat/unistd.h is seen by every test file, so that _exit() in code that
# runInChild() runs is the one of the test support.
add_compile_options(/utf-8)

# The headers of libplayprint and libDPPGen are found in the source tree.
include_directories(
  compat
  ${TEST_DIR}/include
  ${TEST_DIR}/../../../master/common/include
  ${TEST_DIR}/../../../runtime/common/include
  ${root}/include)

# The test runner. On Linux the tests are in a shared library, libdpptest; here
# they are compiled into the program.
add_executable(exampleProgram
  ${TEST_DIR}/exampleProgram/exampleProgram.cxx
  ${TEST_DIR}/libdpptest/libdpptest.cxx
  ${TEST_DIR}/libdpptest/fixtures.cxx
  ${TEST_DIR}/libdpptest/testInfrastructure.cxx
  ${TEST_DIR}/libdpptest/testSwap.cxx
  ${TEST_DIR}/libdpptest/testChunk.cxx
  ${TEST_DIR}/libdpptest/testPlayprint.cxx
  ${TEST_DIR}/libdpptest/testChunkFiles.cxx
  ${TEST_DIR}/libdpptest/testCheckers.cxx
  ${TEST_DIR}/libdpptest/testBadInput.cxx
  ${TEST_DIR}/libdpptest/testChunkMarker.cxx
  ${TEST_DIR}/libdpptest/testGenMakefile.cxx
  ${TEST_DIR}/libdpptest/testGenPpscript.cxx
  ${TEST_DIR}/libdpptest/testTitleAnt.cxx
  ${TEST_DIR}/libdpptest/testGroupOutput.cxx
  ${TEST_DIR}/libdpptest/testGenAnt.cxx
  ${TEST_DIR}/libdpptest/testTblMgr.cxx
  ${TEST_DIR}/libdpptest/testDppItems.cxx
  ${TEST_DIR}/libdpptest/testGenCode.cxx
  ${TEST_DIR}/libdpptest/testTools.cxx
  compat/testSupportWin32.cxx)
target_compile_definitions(exampleProgram PRIVATE
  DPPTEST_WORKPRINT_DIR="${TEST_DIR_NO_DRIVE}/workprints"
  DPPTEST_GOLDEN_DIR="${TEST_DIR_NO_DRIVE}/golden"
  DPPTEST_TMP_DIR="${TMP_DIR_NO_DRIVE}")
target_compile_options(exampleProgram PRIVATE /bigobj
  "/FI${CMAKE_CURRENT_SOURCE_DIR}/compat/unistd.h")
target_link_libraries(exampleProgram ${MLE_LIBRARIES} psapi GTest::gtest)

enable_testing()

# Register each test with ctest, so a failure is reported for the test that
# failed and tests can be selected with "ctest -R".
include(GoogleTest)
gtest_discover_tests(exampleProgram
  WORKING_DIRECTORY ${TEST_DIR}
  PROPERTIES TIMEOUT 600
  DISCOVERY_TIMEOUT 30)
