## Makefile for gperf/doc
## Process this file with automake to produce Makefile.in.

# Copyright (C) 1998, 2000, 2002-2003, 2006-2007, 2012, 2016, 2023-2024, 2026 Free Software Foundation, Inc.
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

# The performance graphs and table, made by tests/perf.py.
IMAGES = \
  run.svg run.png run.pdf run.eps \
  size.svg size.png size.pdf size.eps \
  tables.svg tables.png tables.pdf tables.eps \
  compile.svg compile.png compile.pdf compile.eps

info_TEXINFOS = gperf.texi
gperf_TEXINFOS = gpl-3.0.texi perf-intkeys.texi $(IMAGES)
# Use the texinfo.tex in this directory, not in build-aux/.
TEXINFO_TEX = texinfo.tex

MAKEINFO = LANG= LC_MESSAGES= LC_ALL= LANGUAGE= @MAKEINFO@
AM_MAKEINFOFLAGS = -c CHECK_NORMAL_MENU_STRUCTURE=1
# gperf.html: a single file, without navigation headers.
AM_MAKEINFOHTMLFLAGS = $(AM_MAKEINFOFLAGS) --no-headers --no-split
TEXI2HTML = perl $(srcdir)/texi2html -no-sec-nav -no-menu -toc-links

dist_man1_MANS = gperf.1

# Build all documentation formats, they are distributed.
all-local : pdf html

# We prefer the texi2html output, because it includes the titlepage.
html-local : gperf.t2h.html gperf_toc.html

gperf.t2h.html : gperf.texi $(gperf_TEXINFOS)
	cd $(srcdir) && $(TEXI2HTML) --output=gperf.t2h.html -number -monolithic gperf.texi

gperf_toc.html : gperf.texi $(gperf_TEXINFOS)
	cd $(srcdir) && rm -f gperf_*.html
	cd $(srcdir) \
	  && $(TEXI2HTML) -number -split_chapter gperf.texi \
	  && { mv gperf/gperf.html gperf_toc.html; \
	       for file in gperf/*.html; do \
	         sed -e 's/gperf\.html/gperf_toc.html/g' -e 's|src="\.\./\./|src="./|g' < $$file > `basename $$file` && rm -f $$file; \
	       done; \
	       rmdir gperf; \
	     }

install-data-local : gperf.t2h.html
	$(MKDIR_P) '$(DESTDIR)$(htmldir)'
	$(INSTALL_DATA) `test -f gperf.t2h.html || echo '$(srcdir)/'`gperf.t2h.html \
	  '$(DESTDIR)$(htmldir)/gperf.html'
	for f in run.png size.png tables.png compile.png; do \
	  $(INSTALL_DATA) $(srcdir)/$$f '$(DESTDIR)$(htmldir)/'$$f || exit 1; \
	done

installdirs-local :
	$(MKDIR_P) '$(DESTDIR)$(htmldir)'

uninstall-local :
	rm -f '$(DESTDIR)$(htmldir)/gperf.html'
	for f in run.png size.png tables.png compile.png; do \
	  rm -f '$(DESTDIR)$(htmldir)/'$$f; \
	done

man : gperf.1

# gperf.1 is distributed.  It is generated from the --help output.
gperf.1 : $(top_srcdir)/src/options.cc $(top_srcdir)/src/version.cc
	cd ../lib && $(MAKE) $(AM_MAKEFLAGS) all
	cd ../src && $(MAKE) $(AM_MAKEFLAGS) gperf$(EXEEXT)
	$(srcdir)/help2man --name='generate a perfect hash function from a key set' --section=1 ../src/gperf$(EXEEXT) > gperf.1-t \
	&& mv gperf.1-t $(srcdir)/gperf.1

EXTRA_DIST = \
  texinfo.tex texi2html help2man \
  gperf.pdf gperf.html gperf.t2h.html gperf_toc.html

# The other pages of gperf_toc.html.
dist-hook :
	cp -p $(srcdir)/gperf_[0-9]*.html $(srcdir)/gperf_abt.html '$(distdir)'/

CLEANFILES = gperf.1-t
MAINTAINERCLEANFILES = gperf.1 gperf.t2h.html gperf_*.html

.PHONY : man
