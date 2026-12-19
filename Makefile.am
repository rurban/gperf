## Makefile for gperf
## Process this file with automake to produce Makefile.in.

# Copyright (C) 1989, 1992-1993, 1998, 2012, 2016, 2018, 2020, 2022, 2024-2026 Free Software Foundation, Inc.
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

SUBDIRS = lib src tests doc

EXTRA_DIST = \
  INSTALL.windows DEPENDENCIES HACKING JOIN-GNU LICENSE.mph \
  autogen.sh Makefile.devel

# Run the syntax checks that need gcc and g++.
extracheck : all
	cd tests && $(MAKE) $(AM_MAKEFLAGS) extracheck

.PHONY : extracheck
