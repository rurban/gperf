## Makefile for gperf/src
## Process this file with automake to produce Makefile.in.

# Copyright (C) 1989, 1992-1993, 1998, 2000, 2002-2003, 2006, 2009, 2012, 2020, 2025-2026 Free Software Foundation, Inc.
# Written by Douglas C. Schmidt <schmidt@ics.uci.edu>
# and Bruno Haible <bruno@clisp.org>.
#
# This file is part of GNU GPERF.
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

bin_PROGRAMS = gperf

AM_CPPFLAGS = -I$(top_builddir)/lib -I$(top_srcdir)/lib
LDADD = $(top_builddir)/lib/libgp.a $(GPERF_LIBM)

gperf_SOURCES = \
  main.cc \
  version.cc version.h \
  positions.cc positions.h positions.icc \
  options.cc options.h options.icc \
  keyword.cc keyword.h keyword.icc \
  keyword-list.cc keyword-list.h keyword-list.icc \
  input.cc input.h \
  arraylist.cc arraylist.h \
  bool-array.cc bool-array.h bool-array.icc \
  hash-table.cc hash-table.h \
  search.cc search.h \
  output.cc output.h \
  mph-chm.cc mph-chm3.cc mph-bdz.cc \
  graph.h graph.icc graph2.cc graph3.cc

CLEANFILES = *.manifest
