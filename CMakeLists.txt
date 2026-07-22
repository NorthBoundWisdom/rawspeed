cmake_minimum_required(VERSION 3.22) # FIXME: 3.24.2 / 3.25

cmake_policy(SET CMP0011 NEW)
cmake_policy(SET CMP0025 NEW)
cmake_policy(SET CMP0067 NEW)

# Avoid source tree pollution
set(CMAKE_DISABLE_SOURCE_CHANGES ON)
set(CMAKE_DISABLE_IN_SOURCE_BUILD ON)

If(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not permitted. Make a separate folder for building:\nmkdir build; cd build; cmake ..\nBefore that, remove the files already created:\nrm -rf CMakeCache.txt CMakeFiles")
endif(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)

# NOTE: if rawspeed is being added as a submodule to another build,
# this CMakeLists.txt should be added via add_subdirectory().

project(rawspeed CXX)

include(FeatureSummary)

if(NOT DEFINED RAWSPEED_STANDALONE_BUILD)
  set(RAWSPEED_STANDALONE_BUILD "${PROJECT_IS_TOP_LEVEL}")
endif()

option(RAWSPEED_DEVELOPER_MODE
       "Apply RawSpeed's standalone build types, compiler flags, and warnings."
       ${RAWSPEED_STANDALONE_BUILD})
option(RAWSPEED_INSTALL "Install RawSpeed data files."
       ${RAWSPEED_STANDALONE_BUILD})
option(RAWSPEED_ENABLE_LEGACY_TARGET_NAMES
       "Create the historical generic aggregate targets."
       ${RAWSPEED_STANDALONE_BUILD})
option(RAWSPEED_VALIDATE_DEPENDENCIES
       "Run RawSpeed's additional dependency compile checks."
       ${RAWSPEED_STANDALONE_BUILD})

if(RAWSPEED_INSTALL)
  include(GNUInstallDirs)
endif()

set(RAWSPEED_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
set(RAWSPEED_BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}")

set(CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake/Modules/" ${CMAKE_MODULE_PATH})
set(CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake/" ${CMAKE_MODULE_PATH})

if(RAWSPEED_STANDALONE_BUILD AND NOT DEFINED CMAKE_EXPORT_COMPILE_COMMANDS)
  set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif()

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Work around CMake 3.28 adding non-existent module-map files to compilation
# commands for a project that does not use C++ modules.
set(CMAKE_CXX_SCAN_FOR_MODULES NO)
set(CMAKE_CXX_MODULE_MAP_FORMAT "")

if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
  # RawSpeed uses C++20 variadic macros and GNU diagnostic pragmas. Select the
  # conforming MSVC preprocessor and silence pragmas that are intentionally
  # meaningful only to GCC-compatible frontends.
  add_compile_options(/Zc:preprocessor /Zc:__cplusplus /permissive- /wd4068)
endif()

macro(rawspeed_scoped_option _name _description _standalone_default _subproject_default)
  if(RAWSPEED_STANDALONE_BUILD)
    option(${_name} "${_description}" ${_standalone_default})
  else()
    set(_rawspeed_scoped_name "RAWSPEED_${_name}")
    option(${_rawspeed_scoped_name} "${_description}" ${_subproject_default})
    set(${_name} "${${_rawspeed_scoped_name}}")
    unset(_rawspeed_scoped_name)
  endif()
endmacro()

macro(rawspeed_scoped_cache _name _type _default _description)
  if(RAWSPEED_STANDALONE_BUILD)
    set(${_name} "${_default}" CACHE ${_type} "${_description}")
  else()
    set(_rawspeed_scoped_name "RAWSPEED_${_name}")
    set(${_rawspeed_scoped_name} "${_default}" CACHE ${_type} "${_description}")
    set(${_name} "${${_rawspeed_scoped_name}}")
    unset(_rawspeed_scoped_name)
  endif()
endmacro()

rawspeed_scoped_option(BINARY_PACKAGE_BUILD
  "Sets march optimization to generic" OFF OFF)
rawspeed_scoped_option(WITH_SSE2
  "If SSE2 support is available, do build SSE2 codepaths" ON ON)

if(CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  option(RAWSPEED_USE_LIBCXX "(Clang only) Build using libc++ as the standard library." OFF)

  # when OSX_DEPLOYMENT_TARGET is 10.9 and newer, the default is libc++,
  # but for no reason let's always specify/use libc++ for apple.
  if(APPLE AND RAWSPEED_STANDALONE_BUILD)
    set(RAWSPEED_USE_LIBCXX ON)
  endif()
else()
  set(RAWSPEED_USE_LIBCXX OFF)
endif()

option(RAWSPEED_ENABLE_DEBUG_INFO "Whether to generate debug info or not."
       ${RAWSPEED_DEVELOPER_MODE})

option(RAWSPEED_ENABLE_WERROR "Stop and fail the build, if a compiler warning is triggered."
       ${RAWSPEED_DEVELOPER_MODE})
option(RAWSPEED_ENABLE_CLANG_TIDY_WERROR "Stop and fail the build, if a clang-tidy warning is triggered."
       ${RAWSPEED_DEVELOPER_MODE})

rawspeed_scoped_option(WITH_OPENMP "Enable OpenMP support." ON OFF)
if(WITH_OPENMP)
  rawspeed_scoped_option(USE_BUNDLED_LLVMOPENMP
    "Build and use LLVM OpenMP runtime library in-tree" OFF OFF)
else()
  set(USE_BUNDLED_LLVMOPENMP OFF)
endif()
if(WITH_OPENMP AND USE_BUNDLED_LLVMOPENMP)
  rawspeed_scoped_cache(LLVMOPENMP_PATH PATH "/usr/src/openmp"
    "Path to the LLVM OpenMP runtime library root tree.")
  rawspeed_scoped_option(ALLOW_DOWNLOADING_LLVMOPENMP
    "If LLVM OpenMP runtime library src tree is not found in location specified by LLVMOPENMP_PATH, do fetch the archive from internet" OFF OFF)
else()
  set(ALLOW_DOWNLOADING_LLVMOPENMP OFF)
endif()

rawspeed_scoped_option(WITH_PUGIXML
  "Enable XML support for cameras.xml reading" ON ON)
if(WITH_PUGIXML)
  rawspeed_scoped_option(USE_BUNDLED_PUGIXML
    "Build and use pugixml in-tree" OFF OFF)
else()
  set(USE_BUNDLED_PUGIXML OFF)
endif()
if(WITH_PUGIXML AND USE_BUNDLED_PUGIXML)
  rawspeed_scoped_cache(PUGIXML_PATH PATH "/usr/src/pugixml"
    "Path to the pugixml root tree.")
  rawspeed_scoped_option(ALLOW_DOWNLOADING_PUGIXML
    "If pugixml src tree is not found in location specified by PUGIXML_PATH, do fetch the archive from internet" OFF OFF)
else()
  set(ALLOW_DOWNLOADING_PUGIXML OFF)
endif()
rawspeed_scoped_option(WITH_JPEG
  "Enable JPEG support for DNG Lossy JPEG support" ON ON)
rawspeed_scoped_option(WITH_ZLIB
  "Enable ZLIB support for DNG deflate support" ON ON)
if(WITH_ZLIB)
  rawspeed_scoped_option(USE_BUNDLED_ZLIB
    "Build and use zlib in-tree" OFF OFF)
else()
  set(USE_BUNDLED_ZLIB OFF)
endif()
if(WITH_ZLIB AND USE_BUNDLED_ZLIB)
  rawspeed_scoped_cache(ZLIB_PATH PATH "/usr/src/zlib"
    "Path to the zlib root tree.")
  rawspeed_scoped_option(ALLOW_DOWNLOADING_ZLIB
    "If ZLIB src tree is not found in location specified by ZLIB_PATH, do fetch the archive from internet" OFF OFF)
else()
  set(ALLOW_DOWNLOADING_ZLIB OFF)
endif()
rawspeed_scoped_option(USE_XMLLINT
  "Run xmllint to test if data/cameras.xml is valid" ON OFF)
rawspeed_scoped_option(USE_CLANG_TIDY
  "Run clang-tidy tool when compiling sources" OFF OFF)
if(RAWSPEED_STANDALONE_BUILD)
  option(USE_RAWSPEED_CLANG_TIDY_MODULE
    "Use the RawSpeed clang-tidy module" ${USE_CLANG_TIDY})
else()
  option(RAWSPEED_USE_CLANG_TIDY_MODULE
    "Use the RawSpeed clang-tidy module" ${RAWSPEED_USE_CLANG_TIDY})
  set(USE_RAWSPEED_CLANG_TIDY_MODULE "${RAWSPEED_USE_CLANG_TIDY_MODULE}")
endif()

rawspeed_scoped_option(BUILD_TESTING "Build the testing tree." ON OFF)
if(BUILD_TESTING)
  rawspeed_scoped_cache(GOOGLETEST_PATH PATH "/usr/src/googletest"
    "Path to the googletest root tree. Should contain googletest and googlemock subdirs and their CMakeLists.txt files.")
  rawspeed_scoped_option(ALLOW_DOWNLOADING_GOOGLETEST
    "If googletest src tree is not found in location specified by GOOGLETEST_PATH, do fetch the archive from internet" OFF OFF)
else()
  set(ALLOW_DOWNLOADING_GOOGLETEST OFF)
endif()
rawspeed_scoped_option(BUILD_TOOLS
  "Build some tools (identify, rstest)." ON OFF)
rawspeed_scoped_option(BUILD_BENCHMARKING
  "Build some benchmarks." ON OFF)
if(BUILD_BENCHMARKING)
  rawspeed_scoped_cache(GOOGLEBENCHMARK_PATH PATH "/usr/src/googlebenchmark"
    "Path to the googlebenchmark root tree.")
  rawspeed_scoped_option(ALLOW_DOWNLOADING_GOOGLEBENCHMARK
    "If googlebenchmark src tree is not found in location specified by GOOGLEBENCHMARK_PATH, do fetch the archive from internet" OFF OFF)
else()
  set(ALLOW_DOWNLOADING_GOOGLEBENCHMARK OFF)
endif()
rawspeed_scoped_option(BUILD_DOCS
  "Build the documentation (Sphinx+Doxygen)." OFF OFF)
rawspeed_scoped_option(BUILD_FUZZERS
  "Build the fuzzing tree." ON OFF)
if(BUILD_TOOLS)
  option(RAWSPEED_ENABLE_SAMPLE_BASED_TESTING "If enabled, allows to use rstest to check the samples specified by RAWSPEED_REFERENCE_SAMPLE_ARCHIVE" OFF)
else()
  set(RAWSPEED_ENABLE_SAMPLE_BASED_TESTING OFF)
endif()
if(RAWSPEED_ENABLE_SAMPLE_BASED_TESTING)
  set(RAWSPEED_REFERENCE_SAMPLE_ARCHIVE
      "~/raw-camera-samples/raw.pixls.us-unique" CACHE PATH
      "The location of the reference sample set to use. Should contain filelist.sha256 and timestamp.txt")
endif()
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  rawspeed_scoped_option(USE_LLVM_OPT_REPORT
    "(Clang only) Save compiler optimizations records and show them" OFF OFF)
else()
  set(USE_LLVM_OPT_REPORT OFF)
endif()

if(BUILD_FUZZERS)
  rawspeed_scoped_cache(LIB_FUZZING_ENGINE STRING "OFF"
    "Either OFF, or overrides the fuzzing engine library that needs to be linked with all fuzz targets.")
else()
  set(LIB_FUZZING_ENGINE OFF)
endif()

option(RAWSPEED_ENABLE_LTO "Add appropriate flag to the compile and link command lines, enabling link-time optimization." OFF)

if(RAWSPEED_DEVELOPER_MODE AND CMAKE_MAKE_PROGRAM MATCHES "ninja")
  set(RAWSPEED_PARALLEL_LINK_JOBS "" CACHE STRING
    "Define the maximum number of concurrent link jobs.")

  if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND
     RAWSPEED_ENABLE_LTO AND NOT RAWSPEED_PARALLEL_LINK_JOBS)
     message(STATUS "Clang's ThinLTO provides its own parallel linking - limiting parallel link jobs to 2.")
     set(RAWSPEED_PARALLEL_LINK_JOBS "2")
  endif()

  if(RAWSPEED_PARALLEL_LINK_JOBS)
    set_property(GLOBAL APPEND PROPERTY
                 JOB_POOLS link_job_pool=${RAWSPEED_PARALLEL_LINK_JOBS})
    set(CMAKE_JOB_POOL_LINK link_job_pool)
  endif()
elseif(RAWSPEED_DEVELOPER_MODE)
  set(RAWSPEED_PARALLEL_LINK_JOBS "")
  if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND RAWSPEED_ENABLE_LTO)
    message(WARNING "RAWSPEED_ENABLE_LTO is enabled but RAWSPEED_PARALLEL_LINK_JOBS is only supported for Ninja.\nConsider using Ninja Generator!")
  endif()
else()
  set(RAWSPEED_PARALLEL_LINK_JOBS "")
endif()

include(cmake-command-wrappers)

if(RAWSPEED_DEVELOPER_MODE)
  include(build-type)
endif()

if(RAWSPEED_COVERAGE_BUILD)
  set(RAWSPEED_PROFDATA_FILE "${PROJECT_BINARY_DIR}/rawspeed.profdata"
      CACHE FILEPATH "The location of the .profdata file")
endif()

if(RAWSPEED_USE_LIBCXX)
  include(libc++)
endif()

if(USE_LLVM_OPT_REPORT)
  include(llvm-opt-report)
endif()

if((UNIX OR APPLE) AND USE_CLANG_TIDY)
  include(clang-tidy)
endif()

if(BUILD_TESTING)
  enable_testing()
endif()

include(compiler-versions)
if(RAWSPEED_DEVELOPER_MODE)
  include(compiler-flags)
  include(compiler-warnings)

  if(RAWSPEED_ENABLE_WERROR)
    CHECK_CXX_COMPILER_FLAG_AND_ENABLE_IT("-Werror")
  endif()
endif()

add_custom_target(rawspeed-check)
add_custom_target(rawspeed-dependencies)
if(BUILD_TESTING)
  add_custom_target(rawspeed-tests)
endif()
if(BUILD_BENCHMARKING)
  add_custom_target(rawspeed-benchmarks)
endif()

if(RAWSPEED_ENABLE_LEGACY_TARGET_NAMES)
  add_custom_target(check-rawspeed ALL)
  add_dependencies(check-rawspeed rawspeed-check)
  add_custom_target(dependencies ALL)
  add_dependencies(dependencies rawspeed-dependencies)
  add_custom_target(tests ALL)
  if(TARGET rawspeed-tests)
    add_dependencies(tests rawspeed-tests)
  endif()
  if(TARGET rawspeed-benchmarks)
    add_custom_target(benchmarks ALL)
    add_dependencies(benchmarks rawspeed-benchmarks)
  endif()
endif()

rawspeed_add_library(rawspeed STATIC)

if(lto_link)
  # If LTO is enabled, advertise the matching link flags on the externally
  # visible rawspeed library.
  separate_arguments(lto_link UNIX_COMMAND "${lto_link}")
  target_link_options(rawspeed PUBLIC ${lto_link})
endif()

include(src-dependencies)

add_subdirectory(src)

if(BUILD_TESTING)
  add_subdirectory(test)
endif()

if(BUILD_BENCHMARKING)
  add_subdirectory(bench)
endif()

if(BUILD_FUZZERS)
  add_subdirectory(fuzz)
  if(RAWSPEED_ENABLE_LEGACY_TARGET_NAMES)
    add_custom_target(fuzzers ALL)
    add_dependencies(fuzzers rawspeed-fuzzers)
  endif()
endif()

add_subdirectory(data)

if(BUILD_DOCS)
  add_subdirectory(docs)
endif()

if(BUILD_TESTING AND RAWSPEED_COVERAGE_BUILD)
  if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    include(llvm-profdata)
    include(llvm-cov)
  elseif(CMAKE_COMPILER_IS_GNUCXX OR
         CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
    include(gcc-gcov)

    find_package(LCov)
    find_package(GenHtml)

    if(LCov_FOUND AND GenHtml_FOUND)
      include(lcov)
      include(genhtml)
      include(gcc-coverage)
    else()
      message(WARNING "Did not find lcov and genhtml. "
                      "Will not be able to generate HTML reports")
    endif()
  endif()
endif()

if(RAWSPEED_STANDALONE_BUILD)
  feature_summary(WHAT ALL)
endif()
