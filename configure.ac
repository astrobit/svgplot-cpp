# Release version
m4_define([package_version_major], [1])
m4_define([package_version_minor], [0])
m4_define([package_version_micro], [1])
m4_define([package_repository],[https://github.com/astrobit/svgplot-cpp])
m4_define([package_auth_email],[bwmulligan@astronaos.com])

# API version
m4_define([api_version], [package_version_major])

AC_PREREQ([2.69])
LT_PREREQ([2.4.6])
AC_INIT([svgplot-cpp],
        [package_version_major.package_version_minor.package_version_micro],
        [astrobit2@yahoo.com],
        [svgplot-cpp],
        [package_repository])
AC_CONFIG_MACRO_DIRS([m4])

AM_INIT_AUTOMAKE([foreign subdir-objects])

# Compilers and language
AC_PROG_CXX
AC_LANG([C++])
AX_CXX_COMPILE_STDCXX([11], [noext], [mandatory]) # C++20 is required

# Build tools
LT_INIT
AC_PROG_MKDIR_P
PKG_PROG_PKG_CONFIG
PKG_INSTALLDIR

PKG_CHECK_MODULES([xstdlib],[xstdlib-1],[],[AC_MSG_ERROR([" Could not find xstdlib development package (available at http://github.com/astrobit/xlibs)"])])

# TODO - need to add other header file checks

AC_SUBST([PACKAGE_VERSION_MAJOR], [package_version_major])
AC_SUBST([PACKAGE_VERSION_MINOR], [package_version_minor])
AC_SUBST([PACKAGE_VERSION_MICRO], [package_version_micro])
AC_SUBST([API_VERSION], [api_version])
AC_SUBST([LIB_NAME],[svgplot-cpp])
AC_SUBST([LIB_DESCRIPTION],["direct to svg plotting utility for c++"])
AC_SUBST([LIB_REQUIRES],["xstdlib-1 >= 1.0.0"])

AC_CONFIG_FILES([
  Makefile
])

# pkg-config files, named with the API version
AC_CONFIG_FILES([$PACKAGE_NAME-$API_VERSION.pc:lib.pc.in],[],[PACKAGE_NAME='$PACKAGE_NAME' API_VERSION='$API_VERSION'])

AC_OUTPUT

