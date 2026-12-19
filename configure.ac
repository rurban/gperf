dnl autoconf configuration for gperf

dnl Copyright (C) 1998-2026 Free Software Foundation, Inc.
dnl Written by Douglas C. Schmidt <schmidt@ics.uci.edu>
dnl and Bruno Haible <bruno@clisp.org>.
dnl
dnl This file is part of GNU GPERF.
dnl
dnl This program is free software: you can redistribute it and/or modify
dnl it under the terms of the GNU General Public License as published by
dnl the Free Software Foundation; either version 3 of the License, or
dnl (at your option) any later version.
dnl
dnl This program is distributed in the hope that it will be useful,
dnl but WITHOUT ANY WARRANTY; without even the implied warranty of
dnl MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
dnl GNU General Public License for more details.
dnl
dnl You should have received a copy of the GNU General Public License
dnl along with this program.  If not, see <https://www.gnu.org/licenses/>.

AC_PREREQ([2.70])
AC_INIT([gperf], [package], [bug-gperf@gnu.org], [],
  [https://www.gnu.org/software/gperf/])
AC_CONFIG_SRCDIR([src/main.cc])
AC_CONFIG_AUX_DIR([build-aux])
AC_CONFIG_MACRO_DIRS([lib/gnulib-m4])
dnl The version is maintained in src/version.cc.
VERSION_NUMBER=`sed -n -e 's/.*version_string = "\(.*\)".*/\1/p' < $srcdir/src/version.cc`
gl_INIT_PACKAGE_VERSION([$VERSION_NUMBER])
AM_INIT_AUTOMAKE([1.16.3 gnu -Wall])
AC_CONFIG_HEADERS([config.h])

dnl
dnl           checks for programs
dnl
AC_PROG_MAKE_SET
AC_PROG_CC
                      dnl sets variable CC
AC_PROG_CXX
                      dnl sets variable CXX
gl_EARLY
                      dnl Early macro expansions from gnulib
AM_PROG_AR
                      dnl sets variable AR
AC_PROG_RANLIB
                      dnl sets variable RANLIB

dnl
dnl           checks for compiler characteristics
dnl
AC_CACHE_CHECK([for stack-allocated variable-size arrays],
  [gp_cv_cxx_dynamic_array],
  [AC_LANG_PUSH([C++])
   AC_COMPILE_IFELSE(
     [AC_LANG_PROGRAM([[int func (int n) { int dynamic_array[n]; }]], [[]])],
     [gp_cv_cxx_dynamic_array=yes], [gp_cv_cxx_dynamic_array=no])
   AC_LANG_POP([C++])
  ])
if test $gp_cv_cxx_dynamic_array = yes; then
  AC_DEFINE([HAVE_DYNAMIC_ARRAY], [1],
    [Define if the C++ compiler supports stack-allocated variable-size arrays.])
fi

dnl The tests/check-lang-syntax checks need gcc and g++.
if test $ac_cv_c_compiler_gnu = yes && test $ac_cv_cxx_compiler_gnu = yes; then
  CHECK_LANG_SYNTAX='check-lang-syntax'
else
  CHECK_LANG_SYNTAX=''
fi
AC_SUBST([CHECK_LANG_SYNTAX])

dnl
dnl           checks for functions and declarations
dnl
AC_CHECK_FUNCS([strndup])

dnl
dnl           checks for libraries
dnl
AC_CHECK_LIB([m], [rand], [GPERF_LIBM="-lm"], [GPERF_LIBM=""])
AC_SUBST([GPERF_LIBM])

gl_INIT
                      dnl Main macro expansions from gnulib

dnl
dnl           That's it.
dnl
AC_CONFIG_FILES([
  Makefile
  lib/Makefile
  src/Makefile
  tests/Makefile
  doc/Makefile
])
AC_OUTPUT
