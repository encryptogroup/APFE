cmake_minimum_required (VERSION 3.5)
project (APFE C CXX)

include(GNUInstallDirs)

# installed executables/libraries find the emp libraries in <prefix>/lib (and OpenSSL wherever it was linked from)
set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_FULL_LIBDIR}")
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH ON)

enable_testing()

add_subdirectory(emp-tool)
add_subdirectory(emp-ot)
add_subdirectory(emp-sh2pc)
add_subdirectory(emp-ag2pc)
