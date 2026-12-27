#                                               -*- Autoconf -*-
# Process this file with autoconf to produce a configure script.

AC_PREREQ(2.59)
AC_INIT([madedit-nova], m4_esyscmd([tr -d '\r\n' < VERSION]))
AC_CONFIG_SRCDIR([src/MadEditApp.cpp])
AC_CONFIG_HEADER([config.h])
AC_PREFIX_DEFAULT([/usr])

if test "x$PACKAGE_VERSION" != "x`cat "$srcdir/VERSION"`" ||
   test "x${MADEDIT_VERSION:-$PACKAGE_VERSION}" != "x$PACKAGE_VERSION"; then
  echo "configure: version mismatch. Check VERSION, configure and MADEDIT_VERSION." >&2
  exit 1
fi

AM_INIT_AUTOMAKE
AM_MAINTAINER_MODE

ALL_LINGUAS="it_IT ja_JP zh_CN zh_TW"
AM_GNU_GETTEXT
AC_SUBST(ALL_LINGUAS)

# Checks for programs.
AC_PROG_CXX
AC_PROG_INSTALL
AC_LANG(C++)

# Use wx-config for all toolkit-specific flags and link the matching AUI.
AM_OPTIONS_WXCONFIG
AM_PATH_WXCONFIG([3.4.0], [], [
    AC_MSG_ERROR([wxWidgets 3.4.0 or newer is required. Use --with-wx-config=PATH to select it.])
])
WX_LIBS=`$WX_CONFIG_WITH_ARGS --libs aui,core,net,base`
CPPFLAGS="$CPPFLAGS $WX_CPPFLAGS"
CXXFLAGS="$CXXFLAGS $WX_CXXFLAGS_ONLY"
LIBS="$WX_LIBS $LIBS"
case `$WX_CONFIG_WITH_ARGS --selected-config` in
    gtk3-*)
        if ! ${PKG_CONFIG:-pkg-config} --exists gtk+-3.0; then
            AC_MSG_ERROR([pkg-config and GTK 3 development files are required for wxGTK 3])
        fi
        CPPFLAGS="$CPPFLAGS `${PKG_CONFIG:-pkg-config} --cflags gtk+-3.0`"
        LIBS="$LIBS `${PKG_CONFIG:-pkg-config} --libs gtk+-3.0`"
        ;;
esac

AC_MSG_CHECKING([whether wxWidgets supports AUI and IPC])
AC_LINK_IFELSE([AC_LANG_PROGRAM([[
    #include <wx/aui/auibook.h>
    #include <wx/ipc.h>
    #if !wxCHECK_VERSION(3, 4, 0) || !wxUSE_AUI || !wxUSE_IPC
    #error Unsupported wxWidgets configuration
    #endif
]], [[
    wxAuiNotebook notebook;
    wxClient client;
]])], [AC_MSG_RESULT([yes])], [
    AC_MSG_RESULT([no])
    AC_MSG_ERROR([cannot link wxWidgets 3.4.0 or newer with AUI, core, net and base])
])

# Prefer the Xpressive headers shipped with the selected Boost installation.
AC_ARG_WITH([xpressive],
    [  --with-xpressive=PATH   use additional Boost.Xpressive library path],
    [CPPFLAGS="$CPPFLAGS -I$withval"])
AC_ARG_WITH([boost],
    [  --with-boost=PATH       use additional Boost library path],
    [CPPFLAGS="$CPPFLAGS -I$withval"])
AC_CHECK_HEADERS([boost/config.hpp boost/xpressive/xpressive_dynamic.hpp], [],
    [AC_MSG_ERROR([Boost headers including Xpressive are required])])

# Checks for typedefs, structures, and compiler characteristics.
#AC_HEADER_STDBOOL
AC_C_CONST
AC_C_INLINE
AC_TYPE_SIZE_T

# Checks for library functions.
#AC_FUNC_MALLOC
#AC_HEADER_STDC
AC_CHECK_FUNCS([dup2])

AC_CONFIG_FILES([Makefile syntax/Makefile po/Makefile.in])

AC_OUTPUT
