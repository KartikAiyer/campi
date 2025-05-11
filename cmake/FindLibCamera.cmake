# FindLibCamera.cmake
# Find the libcamera libraries
#
# This module defines the following variables:
#  LIBCAMERA_FOUND - True if libcamera was found
#  LIBCAMERA_INCLUDE_DIRS - The libcamera include directories
#  LIBCAMERA_LIBRARIES - The libraries needed to use libcamera
#  LIBCAMERA_DEFINITIONS - Compiler switches required for using libcamera

# Try to use pkg-config first
find_package(PkgConfig QUIET)
if(PKG_CONFIG_FOUND)
  pkg_check_modules(PC_LIBCAMERA QUIET libcamera)
  pkg_check_modules(PC_LIBCAMERA_BASE QUIET libcamera-base)
  pkg_check_modules(PC_LIBPISP QUIET libpisp)
endif()

# Find the include directories
find_path(LIBCAMERA_INCLUDE_DIR 
  NAMES libcamera/libcamera.h
  PATHS
    ${CMAKE_CURRENT_SOURCE_DIR}/libcamera/usr/local/include
    ${CMAKE_CURRENT_SOURCE_DIR}/sysroot/usr/include
    ${PC_LIBCAMERA_INCLUDE_DIRS}
  PATH_SUFFIXES libcamera
)

# Find the libraries
find_library(LIBCAMERA_LIBRARY 
  NAMES libcamera.so
  PATHS
    ${CMAKE_CURRENT_SOURCE_DIR}/libcamera/usr/local/lib
    ${CMAKE_CURRENT_SOURCE_DIR}/sysroot/usr/lib/aarch64-linux-gnu
    ${PC_LIBCAMERA_LIBRARY_DIRS}
)

find_library(LIBCAMERA_BASE_LIBRARY 
  NAMES libcamera-base.so
  PATHS
    ${CMAKE_CURRENT_SOURCE_DIR}/libcamera/usr/local/lib
    ${CMAKE_CURRENT_SOURCE_DIR}/sysroot/usr/lib/aarch64-linux-gnu
    ${PC_LIBCAMERA_BASE_LIBRARY_DIRS}
)

find_library(LIBPISP_LIBRARY 
  NAMES libpisp.so
  PATHS
    ${CMAKE_CURRENT_SOURCE_DIR}/libcamera/usr/local/lib
    ${CMAKE_CURRENT_SOURCE_DIR}/sysroot/usr/lib/aarch64-linux-gnu
    ${PC_LIBPISP_LIBRARY_DIRS}
)

# Set the include dirs and libraries
set(LIBCAMERA_INCLUDE_DIRS ${LIBCAMERA_INCLUDE_DIR})
set(LIBCAMERA_LIBRARIES ${LIBCAMERA_LIBRARY} ${LIBCAMERA_BASE_LIBRARY} ${LIBPISP_LIBRARY})
set(LIBCAMERA_DEFINITIONS ${PC_LIBCAMERA_CFLAGS_OTHER})

# Handle the QUIETLY and REQUIRED arguments and set LIBCAMERA_FOUND
include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(LibCamera DEFAULT_MSG
                                  LIBCAMERA_LIBRARY LIBCAMERA_BASE_LIBRARY LIBPISP_LIBRARY
                                  LIBCAMERA_INCLUDE_DIR)

mark_as_advanced(LIBCAMERA_INCLUDE_DIR LIBCAMERA_LIBRARY LIBCAMERA_BASE_LIBRARY LIBPISP_LIBRARY)

# Create an imported target for libcamera
if(LIBCAMERA_FOUND AND NOT TARGET libcamera::libcamera)
  add_library(libcamera::libcamera UNKNOWN IMPORTED)
  set_target_properties(libcamera::libcamera PROPERTIES
    IMPORTED_LOCATION "${LIBCAMERA_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${LIBCAMERA_INCLUDE_DIRS}"
    INTERFACE_COMPILE_OPTIONS "${LIBCAMERA_DEFINITIONS}"
    INTERFACE_LINK_LIBRARIES "${LIBCAMERA_BASE_LIBRARY};${LIBPISP_LIBRARY}"
  )
endif()
