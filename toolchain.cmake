# Custom CMake toolchain file for cross-compiling to Raspberry Pi from macOS
# This file will be included by the Conan-generated toolchain file

# Set system information - already done by Conan, but included for clarity
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

# Specify the cross compiler - already set by Conan, but we add some flags
set(CMAKE_C_COMPILER aarch64-unknown-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER aarch64-unknown-linux-gnu-g++)

# Set the sysroot path - already set by Conan, but included for clarity
set(CMAKE_SYSROOT /Users/kartikaiyer/fun/campi/sysroot)

# Ensure CMake finds programs in the host system, not the target system
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)

# Search for libraries and headers in the target directories
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# Add important search paths for the linker to find the necessary runtime libraries
set(CMAKE_C_IMPLICIT_LINK_DIRECTORIES 
    ${CMAKE_SYSROOT}/usr/lib
    ${CMAKE_SYSROOT}/usr/lib/aarch64-linux-gnu
    ${CMAKE_SYSROOT}/usr/lib/aarch64-linux-gnu/12
    ${CMAKE_SYSROOT}/lib/aarch64-linux-gnu
    /opt/homebrew/lib/gcc/aarch64-unknown-linux-gnu/13.3.0
)
set(CMAKE_CXX_IMPLICIT_LINK_DIRECTORIES ${CMAKE_C_IMPLICIT_LINK_DIRECTORIES})

# Cross-compilers generally don't check default locations like /usr/lib
# Ensure CMake knows about specific paths in the sysroot
list(APPEND CMAKE_LIBRARY_PATH
    ${CMAKE_SYSROOT}/usr/lib
    ${CMAKE_SYSROOT}/usr/lib/aarch64-linux-gnu
    ${CMAKE_SYSROOT}/usr/lib/aarch64-linux-gnu/12
    ${CMAKE_SYSROOT}/lib/aarch64-linux-gnu
)

# Ensure target paths are used for finding include files
list(APPEND CMAKE_INCLUDE_PATH
    ${CMAKE_SYSROOT}/usr/include
    ${CMAKE_SYSROOT}/usr/include/aarch64-linux-gnu
)

# Additional flags needed for the cross compiler
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} --sysroot=${CMAKE_SYSROOT}")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} --sysroot=${CMAKE_SYSROOT}")

# Get GCC's search directories using print-search-dirs instead of print-resource-dir
execute_process(
    COMMAND /opt/homebrew/bin/aarch64-unknown-linux-gnu-g++ -print-search-dirs
    OUTPUT_VARIABLE GCC_SEARCH_DIRS
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

# Parse out the relevant include directories for the compiler
string(REGEX MATCH "install: ([^\n]*)" _ ${GCC_SEARCH_DIRS})
set(GCC_INSTALL_DIR ${CMAKE_MATCH_1})
string(REPLACE ":" ";" GCC_INSTALL_DIR ${GCC_INSTALL_DIR})
list(GET GCC_INSTALL_DIR 0 GCC_ROOT_DIR)

# Fix architecture-specific header paths
# The critical fix for <bits/wordsize.h> and similar headers
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -isystem ${CMAKE_SYSROOT}/usr/include/aarch64-linux-gnu -isystem ${CMAKE_SYSROOT}/usr/include")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -isystem ${CMAKE_SYSROOT}/usr/include/aarch64-linux-gnu -isystem ${CMAKE_SYSROOT}/usr/include")

# Map include paths for cross-compilation
set(CMAKE_C_COMPILER_EXTERNAL_TOOLCHAIN "${CMAKE_SYSROOT}")
set(CMAKE_CXX_COMPILER_EXTERNAL_TOOLCHAIN "${CMAKE_SYSROOT}")

# Add proper C++ include paths
# The ordering is critical: compiler's C++ headers must come first, then standard system headers
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -isystem ${GCC_ROOT_DIR}/include")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -isystem ${GCC_ROOT_DIR}/include/c++/13.3.0")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -isystem ${GCC_ROOT_DIR}/include/c++/13.3.0/aarch64-unknown-linux-gnu")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -isystem /opt/homebrew/Cellar/aarch64-unknown-linux-gnu/13.3.0/toolchain/aarch64-unknown-linux-gnu/include/c++/13.3.0")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -isystem /opt/homebrew/Cellar/aarch64-unknown-linux-gnu/13.3.0/toolchain/aarch64-unknown-linux-gnu/include/c++/13.3.0/aarch64-unknown-linux-gnu")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -isystem /opt/homebrew/Cellar/aarch64-unknown-linux-gnu/13.3.0/toolchain/lib/gcc/aarch64-unknown-linux-gnu/13.3.0/include")

# Additional compiler flags to help with system headers
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -B${CMAKE_SYSROOT}/usr/lib/aarch64-linux-gnu")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -B${CMAKE_SYSROOT}/usr/lib/aarch64-linux-gnu")

# Add runtime search paths
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath-link,${CMAKE_SYSROOT}/usr/lib/aarch64-linux-gnu -Wl,-rpath-link,${CMAKE_SYSROOT}/lib/aarch64-linux-gnu")
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -Wl,-rpath-link,${CMAKE_SYSROOT}/usr/lib/aarch64-linux-gnu -Wl,-rpath-link,${CMAKE_SYSROOT}/lib/aarch64-linux-gnu")

# Skip compiler tests that might not work with cross-compilation
set(CMAKE_C_COMPILER_WORKS TRUE)
set(CMAKE_CXX_COMPILER_WORKS TRUE)

# Help CMake find the runtime libraries
set(CMAKE_CXX_STANDARD_LIBRARIES "${CMAKE_CXX_STANDARD_LIBRARIES} -lstdc++")

# Force-enable pthreads - needed for spdlog
set(CMAKE_THREAD_LIBS_INIT "-lpthread")
set(CMAKE_HAVE_THREADS_LIBRARY 1)
set(CMAKE_USE_WIN32_THREADS_INIT 0)
set(CMAKE_USE_PTHREADS_INIT 1)
set(THREADS_PREFER_PTHREAD_FLAG ON)

# Add pthreads to both C and CXX flags
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -pthread")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -pthread")

