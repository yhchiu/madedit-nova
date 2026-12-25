# A native x86-64 build with the compiler, headers and libraries from Buster.
# Keep CMake, pkg-config and binutils on the build host.
set(CMAKE_C_COMPILER "${CMAKE_SYSROOT}/usr/bin/gcc-8")
set(CMAKE_CXX_COMPILER "${CMAKE_SYSROOT}/usr/bin/g++-8")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
set(ENV{PKG_CONFIG_PATH} "")
set(ENV{PKG_CONFIG_SYSROOT_DIR} "${CMAKE_SYSROOT}")
set(ENV{PKG_CONFIG_LIBDIR}
    "${CMAKE_SYSROOT}/usr/lib/x86_64-linux-gnu/pkgconfig:${CMAKE_SYSROOT}/usr/share/pkgconfig")

# GCC 8 ships std::filesystem in a separate archive.
set(CMAKE_CXX_STANDARD_LIBRARIES_INIT "-lstdc++fs")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static-libstdc++ -static-libgcc")
set(CMAKE_CXX_STANDARD 17)
set(wxUSE_WAYLAND OFF CACHE BOOL "Disable native Wayland extensions" FORCE)
set(wxUSE_OPENGL OFF CACHE BOOL "Disable OpenGL" FORCE)
set(MADEDIT_DEBIAN10 ON)
