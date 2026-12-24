#                                               -*- Autoconf -*-
# Process this file with autoconf to produce a configure script.

AC_PREREQ([2.71])
AC_INIT([h16],[1.9.1],[apw@adrianwise.co.uk])

AM_INIT_AUTOMAKE
LT_INIT
AC_PROG_MAKE_SET

AC_COPYRIGHT([Copyright (c) 1997-1999, 2004-2014, 2016-2020, 2024, 2026 Adrian Wise])
AC_CONFIG_MACRO_DIRS([m4])
AC_CONFIG_SRCDIR([proc.cpp])
AC_CONFIG_HEADERS([config.h])

# Checks for programs.
AC_PROG_CC
AC_PROG_CXX
AX_CXX_COMPILE_STDCXX([20],[noext],[mandatory])
AX_COMPILER_FLAGS()

# Warnings are not errors by default, so that a newer compiler with new
# warnings does not break the build.  CI sets WERROR_FLAGS=-Werror (at
# configure or make time) so that new warnings are caught there.
AC_ARG_VAR([WERROR_FLAGS], [Extra compiler flags to make warnings fatal, e.g. -Werror])

AC_ARG_ENABLE([gui],
              AS_HELP_STRING([--disable-gui],[Compile a text-only version with no GUI]),
              [], [enable_gui=yes])
AM_CONDITIONAL([ENABLE_GUI], [test x$enable_gui = xyes])
if test x$enable_gui = xyes; then
  AC_DEFINE_UNQUOTED([ENABLE_GUI], [1], [Define to 1 to compile with the GUI])
  PKG_CHECK_MODULES(GTK, gtk+-3.0)
fi

AC_ARG_ENABLE([verif],
              AS_HELP_STRING([--enable-verif],[Compile with support for verification devices]),
              [], [enable_verif=no])
AM_CONDITIONAL([ENABLE_VERIF], [test x$enable_verif = xyes])
if test x$enable_verif = xyes; then
  AC_DEFINE_UNQUOTED([ENABLE_VERIF], [1], [Define to 1 to compile with verification devices])
fi

AC_ARG_ENABLE([spi],
              AS_HELP_STRING([--enable-spi],[Compile with support for experimental SPI devices]),
              [], [enable_spi=no])
AM_CONDITIONAL([ENABLE_SPI], [test x$enable_spi = xyes])
if test x$enable_spi = xyes; then
  AC_DEFINE_UNQUOTED([ENABLE_SPI], [1], [Define to 1 to compile with SPI])
fi

AC_ARG_ENABLE([ukc],
              AS_HELP_STRING([--enable-ukc],[Compile with support for UKC devices]),
              [], [enable_ukc=no])
AM_CONDITIONAL([ENABLE_UKC], [test x$enable_ukc = xyes])
if test x$enable_ukc = xyes; then
  AC_DEFINE_UNQUOTED([ENABLE_UKC], [1], [Define to 1 to compile with UKC devices])
fi

# Checks for libraries.
AC_CHECK_LIB([termcap], [tgoto])
AC_CHECK_LIB([history], [add_history])
AC_CHECK_LIB([readline], [readline])

AC_CHECK_FILE([/usr/include/digilent/adept], [CFLAGS="$CFLAGS -I/usr/include/digilent/adept"])
AC_CHECK_FILE([/usr/lib/digilent/adept], [LDFLAGS="$LDFLAGS -L/usr/lib/digilent/adept"])
AC_CHECK_LIB([depp], [DeppEnable])
AM_CONDITIONAL([ENABLE_DEPP], [test x$ac_cv_lib_depp_DeppEnable = xyes])

# Checks for header files.
AC_CHECK_HEADERS([unistd.h readline/readline.h readline/history.h])

# Checks for typedefs, structures, and compiler characteristics.
AC_HEADER_STDBOOL
AC_C_CONST
AC_C_INLINE
AC_TYPE_SIZE_T

# Checks for library functions.
AC_FUNC_MALLOC
AC_CHECK_FUNCS([floor strdup strtol])

AC_CONFIG_FILES([Makefile])

AC_OUTPUT
