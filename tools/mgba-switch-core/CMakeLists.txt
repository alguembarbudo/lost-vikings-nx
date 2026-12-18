cmake_minimum_required(VERSION 3.13)
project(LostVikingsMGBACore C CXX)

set(MGBA_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../third_party/mgba")
if(NOT EXISTS "${MGBA_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "mGBA source tree missing at ${MGBA_SOURCE_DIR}")
endif()

# This is a static core embedded in the Lost Vikings SDL2 presenter, not the
# upstream mGBA Switch app. The official toolchain still supplies devkitA64,
# libnx headers, architecture flags and Switch ABI settings.
set(LIBMGBA_ONLY ON CACHE BOOL "Build only the mGBA library" FORCE)
set(MINIMAL_CORE 1 CACHE BOOL "Use the reduced embedded mGBA core API" FORCE)
set(ENABLE_EXTRA ON)
set(M_CORE_GBA ON CACHE BOOL "Build the GBA core" FORCE)
set(M_CORE_GB OFF CACHE BOOL "Do not build the GB/GBC core in this target" FORCE)
set(DISABLE_DEPS ON CACHE BOOL "Avoid desktop/external optional dependencies" FORCE)
set(USE_PTHREADS OFF CACHE BOOL "Run the core synchronously in the presenter" FORCE)
set(ENABLE_DEBUGGERS OFF CACHE BOOL "No debugger frontend in this embedded core" FORCE)
set(BUILD_TEST OFF CACHE BOOL "No mGBA tests in the game build" FORCE)
set(BUILD_PERF OFF CACHE BOOL "No mGBA perf frontend" FORCE)
set(BUILD_STATIC ON CACHE BOOL "Build static mGBA core" FORCE)
set(BUILD_SHARED OFF CACHE BOOL "No shared libraries on Switch" FORCE)
set(SKIP_LIBRARY OFF CACHE BOOL "Build libmgba" FORCE)

# The Switch toolchain file sets SWITCH=ON for the upstream frontend. We keep
# its compiler/ABI configuration but unset that CMake option before adding mGBA.
unset(SWITCH)
add_subdirectory("${MGBA_SOURCE_DIR}" mgba)

if(NOT TARGET mgba)
    message(FATAL_ERROR "Expected static mGBA target 'mgba' was not created")
endif()

# MGBA_MINIMAL_CORE_SKIP_VIDEO_LOGGER
# mGBA 0.10.5 puts video-logger.c in EXTRA_SRC even with MINIMAL_CORE.
# This optional recorder requires members omitted from the minimal mCore API.
get_target_property(MGBA_CORE_SOURCE_LIST mgba SOURCES)
list(FILTER MGBA_CORE_SOURCE_LIST EXCLUDE REGEX "src/feature/video-logger[.]c$")
set_property(TARGET mgba PROPERTY SOURCES "${MGBA_CORE_SOURCE_LIST}")
message(STATUS "mGBA: excluded optional video-logger.c for MINIMAL_CORE")


# mGBA 0.10.5 VFileOpen falls back to VFileOpenFD when USE_VFS_FILE is off.
# Include the POSIX-fd and dirent backends used by the official Switch port.
target_sources(mgba PRIVATE
    "${MGBA_SOURCE_DIR}/src/util/vfs/vfs-fd.c"
    "${MGBA_SOURCE_DIR}/src/util/vfs/vfs-dirent.c"
)
target_compile_definitions(mgba PRIVATE
    MINIMAL_CORE=1
    DISABLE_THREADING
    _GNU_SOURCE
    IOAPI_NO_64
    __SWITCH__
)
set_target_properties(mgba PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    POSITION_INDEPENDENT_CODE ON
    C_EXTENSIONS ON
)