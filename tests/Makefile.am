## Makefile for gperf/tests
## Process this file with automake to produce Makefile.in.

# Copyright (C) 1989, 1992-1993, 1995, 1998, 2000, 2002-2004, 2007-2009, 2012, 2016, 2018, 2022, 2025-2026 Free Software Foundation, Inc.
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

# $(origin) and $(if) are GNU make features.
AUTOMAKE_OPTIONS = -Wno-portability

GPERF = ../src/gperf
PYTHON = python3
#GPERF = valgrind --num-callers=20 --leak-check=yes --leak-resolution=high --show-reachable=yes ../src/gperf

# When testing another gperf, e.g. "make check GPERF=/usr/bin/gperf", the
# "Command-line:" comment in the generated code differs, too.
DIFF = diff -I 'code produced by gperf version' \
  $(if $(filter command,$(origin GPERF)),-I 'Command-line:')

check-local : check-c check-ada check-modula3 check-pascal check-lang-utf8	\
	check-lang-ucs2 check-smtp check-test check-large check-languages \
	check-languages-S check-chm check-bdz check-intkeys
	@true

extracheck : @CHECK_LANG_SYNTAX@
	@true

check-c: test.$(OBJEXT)
	@echo "testing ANSI C reserved words, all items should be found in the set"
	$(GPERF) -c -l -S1 -I -o $(srcdir)/c.gperf > cinset.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o cout cinset.c test.$(OBJEXT)
	./cout -v < $(srcdir)/c.gperf | LC_ALL=C tr -d '\r' > c.out
	$(DIFF) $(srcdir)/c.exp c.out

check-chm: check-c-chm check-languages-chm check-languages-chm3 \
  check-mph-dup check-hash-only check-mph-default
check-bdz: check-c-bdz check-languages-bdz

check-c-chm: test.$(OBJEXT)
	$(GPERF) --chm -I < $(srcdir)/c.gperf > c2.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o cout2 c2.c test.$(OBJEXT)
	@echo "testing C reserved words with chm, all items should be found in the set"
	./cout2 $(srcdir)/c.gperf

# The keywords of the permut tests need -D with the default algorithm.
# The MPH algorithms ignore -D.
check-mph-dup: test.$(OBJEXT)
	@echo "testing that the MPH algorithms ignore -D"
	for algo in chm chm3 bdz; do \
	  for f in permut2 permut3 permutc2; do \
	    sed -e '/^%{/,/^%%/d' $(srcdir)/$$f.gperf > mphdup.txt; \
	    $(GPERF) --$$algo -D -I mphdup.txt > mphdup.c || exit 1; \
	    $(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o mphdup mphdup.c test.$(OBJEXT) || exit 1; \
	    ./mphdup mphdup.txt || exit 1; \
	  done; \
	done

# From 10000 keywords on, --chm is the default.
check-mph-default: test.$(OBJEXT)
	@echo "testing that --chm is the default for 10000 keywords"
	awk 'BEGIN { for (i = 0; i < 10000; i++) printf "key%d\n", i * 7 }' > mphdefault.txt
	$(GPERF) -I mphdefault.txt > mphdefault.c
	grep 'static const .* g\[' mphdefault.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o mphdefault mphdefault.c test.$(OBJEXT)
	./mphdefault mphdefault.txt
	@echo "testing that --classic and %classic exclude the MPH algorithms"
	if $(GPERF) --classic --chm3 mphdefault.txt > /dev/null 2> mphdefault.err; then exit 1; fi
	grep 'another algorithm already selected' mphdefault.err
	(echo '%classic'; echo '%%'; cat $(srcdir)/c.gperf) > mphdefault.gperf
	if $(GPERF) --chm mphdefault.gperf > /dev/null 2> mphdefault.err; then exit 1; fi
	grep 'classic illegal with MPH algos' mphdefault.err

# With --omit-lookup-function, only the hash function is generated.  It
# returns the index of the keyword in the input, for the test program's own
# keyword array.
check-hash-only:
	@echo "testing the hash function without lookup function, in C and C++"
	(echo '%omit-lookup-function'; echo '%%'; cat $(srcdir)/c.gperf) > tmp-hashonly.gperf
	$(GPERF) --chm -I tmp-hashonly.gperf > hashonly.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o hashonly hashonly.c $(srcdir)/test-hash.c
	./hashonly $(srcdir)/c.gperf
	$(GPERF) --chm3 -I -L C++ --omit-lookup-function $(srcdir)/c.gperf > hashonly.cc
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(LDFLAGS) -o hashonly-cxx hashonly.cc $(srcdir)/test-hash.cc
	./hashonly-cxx $(srcdir)/c.gperf
	@echo "testing that --omit-lookup-function needs --chm or --chm3"
	if $(GPERF) tmp-hashonly.gperf > /dev/null 2> hashonly-err.out; then exit 1; fi
	grep -- '--omit-lookup-function needs --chm or --chm3' hashonly-err.out
	if $(GPERF) --bdz --omit-lookup-function $(srcdir)/c.gperf > /dev/null 2> hashonly-err.out; then exit 1; fi
	grep -- '--omit-lookup-function needs --chm or --chm3' hashonly-err.out

check-c-bdz: test.$(OBJEXT)
	$(GPERF) --bdz -I < $(srcdir)/c.gperf > c4.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o cout4 c4.c test.$(OBJEXT)
	@echo "testing C reserved words with bdz, all items should be found in the set"
	./cout4 $(srcdir)/c.gperf

check-ada: test.$(OBJEXT)
	$(GPERF) -k1,4,'$$' -I $(srcdir)/ada.gperf > adainset.c
# double '$$' is only there since make gets confused; program wants only 1 '$'
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o aout adainset.c test.$(OBJEXT)
	@echo "testing Ada reserved words, all items should be found in the set"
	./aout -v < $(srcdir)/ada.gperf | LC_ALL=C tr -d '\r' > ada-res.out
	$(DIFF) $(srcdir)/ada-res.exp ada-res.out
	$(GPERF) -D -k1,'$$' -s 2 -I -o $(srcdir)/adadefs.gperf > preinset.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o preout preinset.c test.$(OBJEXT)
	@echo "testing Ada predefined words, all items should be found in the set"
	./preout -v < $(srcdir)/adadefs.gperf | LC_ALL=C tr -d '\r' > ada-pred.out
	$(DIFF) $(srcdir)/ada-pred.exp ada-pred.out

check-modula3: test.$(OBJEXT)
	$(GPERF) -k1,2,'$$' -I -o $(srcdir)/modula3.gperf > m3inset.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o m3out m3inset.c test.$(OBJEXT)
	@echo "testing Modula3 reserved words, all items should be found in the set"
	./m3out -v < $(srcdir)/modula3.gperf | LC_ALL=C tr -d '\r' > modula.out
	$(DIFF) $(srcdir)/modula.exp modula.out

check-pascal: test.$(OBJEXT)
	$(GPERF) -o -S2 -I < $(srcdir)/pascal.gperf > pinset.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o pout pinset.c test.$(OBJEXT)
	@echo "testing Pascal reserved words, all items should be found in the set"
	./pout -v < $(srcdir)/pascal.gperf | LC_ALL=C tr -d '\r' > pascal.out
	$(DIFF) $(srcdir)/pascal.exp pascal.out

check-languages: test1.$(OBJEXT)
	$(GPERF) -I < $(srcdir)/languages.gperf > languages0.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o lout0 languages0.c test1.$(OBJEXT)
	@echo "testing 685 languages, all items should be found in the set"
	./lout0 $(srcdir)/languages.gperf

check-languages-S: test1.$(OBJEXT)
	$(GPERF) -S 2 -I < $(srcdir)/languages.gperf > languages1.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o lout1 languages1.c test1.$(OBJEXT)
	@echo "testing languages with --switch 2, all items should be found in the set"
	./lout1 $(srcdir)/languages.gperf

check-languages-chm: test1.$(OBJEXT)
	$(GPERF) --chm -I < $(srcdir)/languages.gperf > languages2.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o lout2 languages2.c test1.$(OBJEXT)
	@echo "testing languages with chm, all items should be found in the set"
	./lout2 $(srcdir)/languages.gperf

check-languages-chm3: test1.$(OBJEXT)
	$(GPERF) --chm3 -I < $(srcdir)/languages.gperf > languages3.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o lout3 languages3.c test1.$(OBJEXT)
	@echo "testing languages with chm3, all items should be found in the set"
	./lout3 $(srcdir)/languages.gperf

check-languages-bdz: test1.$(OBJEXT)
	$(GPERF) --bdz -I < $(srcdir)/languages.gperf > languages4.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o lout4 languages4.c test1.$(OBJEXT)
	@echo "testing languages with bdz, all items should be found in the set"
	./lout4 $(srcdir)/languages.gperf

# check for 8-bit cleanliness
check-lang-utf8: test.$(OBJEXT)
	$(GPERF) -k1 -t -I -K foreign_name < $(srcdir)/lang-utf8.gperf > lu8inset.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o lu8out lu8inset.c test.$(OBJEXT)
	@echo "testing UTF-8 encoded languages, all items should be found in the set"
	sed -e '1,6d' -e 's/,.*//' < $(srcdir)/lang-utf8.gperf | ./lu8out -v | LC_ALL=C tr -d '\r' > lang-utf8.out
	$(DIFF) $(srcdir)/lang-utf8.exp lang-utf8.out

test.$(OBJEXT) : $(srcdir)/test.c
	$(CC) -c $(CFLAGS) $(CPPFLAGS) $(srcdir)/test.c

test1.$(OBJEXT) : $(srcdir)/test1.c
	$(CC) -c $(CFLAGS) $(CPPFLAGS) $(srcdir)/test1.c

# check for binary keywords with NUL bytes
check-lang-ucs2: test2.$(OBJEXT)
	$(GPERF) -k4 -t -l -I -K foreign_name < $(srcdir)/lang-ucs2.gperf > lu2inset.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o lu2out lu2inset.c test2.$(OBJEXT)
	@echo "testing UCS-2 encoded languages, all items should be found in the set"
	./lu2out -v < $(srcdir)/lang-ucs2.in | LC_ALL=C tr -d '\r' > lang-ucs2.out
	$(DIFF) $(srcdir)/lang-ucs2.exp lang-ucs2.out

test2.$(OBJEXT) : $(srcdir)/test2.c
	$(CC) -c $(CFLAGS) $(CPPFLAGS) $(srcdir)/test2.c

# check case-insensitive lookup
check-smtp:
	@echo "testing SMTP keywords, case-insensitive"
	$(GPERF) --struct-type --readonly-table --enum --global -K field_name -N header_entry --ignore-case $(srcdir)/smtp.gperf > smtp.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o smtp smtp.c
	./smtp
	$(GPERF) --struct-type --readonly-table --enum --global -K field_name -N header_entry --ignore-case --compare-strncmp $(srcdir)/smtp.gperf > smtp.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o smtp smtp.c
	./smtp
	$(GPERF) --struct-type --readonly-table --enum --global -K field_name -N header_entry --ignore-case --compare-lengths $(srcdir)/smtp.gperf > smtp.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o smtp smtp.c
	./smtp

# these next 5 are demos that show off the generated code
POSTPROCESS_FOR_MINGW = LC_ALL=C tr -d '\r' | LC_ALL=C sed -e 's|[^ ]*[/\\][\\]*src[/\\][\\]*gperf[^ ]*|../src/gperf|'
check-test: check-ada
	$(GPERF) -L C -F ', 0, 0' -j1 -i 1 -g -o -t -G -N is_reserved_word -k1,3,'$$' < $(srcdir)/c-parse.gperf | $(POSTPROCESS_FOR_MINGW) > c-parse.out
	$(DIFF) $(srcdir)/c-parse.exp c-parse.out
	$(GPERF) -j1 -i 1 -g -o -t -N is_reserved_word -k1,3,'$$' < $(srcdir)/objc.gperf | $(POSTPROCESS_FOR_MINGW) > objc.out
	$(DIFF) $(srcdir)/objc.exp objc.out
	$(GPERF) -L C -F ', 0, 0, 0' -D -E -S1 -j1 -i 1 -g -o -t -k'*' < $(srcdir)/chill.gperf | $(POSTPROCESS_FOR_MINGW) > chill.out
	$(DIFF) $(srcdir)/chill.exp chill.out
	$(GPERF) -L C -F ', 0, 0' -j1 -g -o -t -N is_reserved_word -k1,4,7,'$$' < $(srcdir)/cplusplus.gperf | $(POSTPROCESS_FOR_MINGW) > cplusplus.out
	$(DIFF) $(srcdir)/cplusplus.exp cplusplus.out
	$(GPERF) -L C -F ', 0' -t -j1 -i 1 -g -o -N java_keyword -k1,3,'$$' < $(srcdir)/java.gperf | $(POSTPROCESS_FOR_MINGW) > java.out
	$(DIFF) $(srcdir)/java.exp java.out
	$(GPERF) -n -k1-8 -l < $(srcdir)/modula2.gperf | $(POSTPROCESS_FOR_MINGW) > modula2.out
	$(DIFF) $(srcdir)/modula2.exp modula2.out
	$(GPERF) -D -t -k1,'$$' < $(srcdir)/c-parse.gperf | $(POSTPROCESS_FOR_MINGW) > test-4.out
	$(DIFF) $(srcdir)/test-4.exp test-4.out
	$(GPERF) -g -o -j1 -t -N is_reserved_word < $(srcdir)/gpc.gperf | $(POSTPROCESS_FOR_MINGW) > gpc.out
	$(DIFF) $(srcdir)/gpc.exp gpc.out
	$(GPERF) -m5 < $(srcdir)/permut2.gperf | $(POSTPROCESS_FOR_MINGW) > permut2.out
	$(DIFF) $(srcdir)/permut2.exp permut2.out
	$(GPERF) -m5 < $(srcdir)/permut3.gperf | $(POSTPROCESS_FOR_MINGW) > permut3.out
	$(DIFF) $(srcdir)/permut3.exp permut3.out
	$(GPERF) -m5 --ignore-case < $(srcdir)/permutc2.gperf | $(POSTPROCESS_FOR_MINGW) > permutc2.out
	$(DIFF) $(srcdir)/permutc2.exp permutc2.out
	$(GPERF) -C -E -G -I -t < $(srcdir)/charsets.gperf | $(POSTPROCESS_FOR_MINGW) > charsets.out
	$(DIFF) $(srcdir)/charsets.exp charsets.out
	$(GPERF) -C -E -G -I -t < $(srcdir)/languages.gperf | $(POSTPROCESS_FOR_MINGW) > languages.out
	$(DIFF) $(srcdir)/languages.exp languages.out
	$(GPERF) -t < $(srcdir)/incomplete.gperf | $(POSTPROCESS_FOR_MINGW) > incomplete.out
	$(DIFF) $(srcdir)/incomplete.exp incomplete.out
# prints out the help message
	-$(GPERF) -h | $(POSTPROCESS_FOR_MINGW) > test-6.out
	$(DIFF) $(srcdir)/test-6.exp test-6.out
	@echo "only if, do, for, case, goto, else, while, and return should be found "
	./aout -v < $(srcdir)/c.gperf | $(POSTPROCESS_FOR_MINGW) > test-7.out
	$(DIFF) $(srcdir)/test-7.exp test-7.out
check-large:
	$(GPERF) -m 10 < $(srcdir)/5000.gperf | $(POSTPROCESS_FOR_MINGW) > 5000.out
	$(DIFF) $(srcdir)/5000.exp 5000.out

# Measure the algorithms, and redo the performance graphs and the integer
# keys table of the manual.  Needs python3 with plotly and kaleido, and
# pdftops.
run-perf : force
	$(PYTHON) $(srcdir)/perf.py --gperf $(GPERF) --srcdir $(srcdir) \
	  --outdir $(top_srcdir)/doc

# check integer keys
check-intkeys:
	@echo "testing integer keys, all items should be found in the set"
	$(GPERF) < $(srcdir)/intkeys1.gperf | $(POSTPROCESS_FOR_MINGW) > intkeys1.c
	$(DIFF) $(srcdir)/intkeys1.exp intkeys1.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o intkeys1 intkeys1.c
	./intkeys1
	$(GPERF) -K code -C < $(srcdir)/intkeys2.gperf | $(POSTPROCESS_FOR_MINGW) > intkeys2.c
	$(DIFF) $(srcdir)/intkeys2.exp intkeys2.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o intkeys2 intkeys2.c
	./intkeys2
	@echo "testing invalid integer keys"
	printf '1\n0x1\n' > intkeys-err.gperf
	if $(GPERF) --intkeys intkeys-err.gperf > /dev/null 2> intkeys-err.out; then exit 1; fi
	grep "Duplicate keyword '0x1' on line 2" intkeys-err.out
	printf '1\none\n' > intkeys-err.gperf
	if $(GPERF) --intkeys intkeys-err.gperf > /dev/null 2> intkeys-err.out; then exit 1; fi
	grep "Keyword 'one' on line 2 is not" intkeys-err.out
	printf '1\n4294967296\n' > intkeys-err.gperf
	if $(GPERF) --intkeys intkeys-err.gperf > /dev/null 2> intkeys-err.out; then exit 1; fi
	grep "Keyword '4294967296' on line 2 is not" intkeys-err.out
	if $(GPERF) --intkeys -l < $(srcdir)/intkeys1.gperf > /dev/null 2> intkeys-err.out; then exit 1; fi
	grep 'Option --compare-lengths cannot be used with --intkeys' intkeys-err.out

# The following validates valid language syntax with different parameters.
# Works only with gcc and g++, and only on platforms where "gcc -ansi" is
# usable. (There are still platforms where gcc-2.8.0's fixincludes does not
# work well enough.)

VALIDATE = CC='$(CC)' CFLAGS='$(CFLAGS)' CXX='$(CXX)' CXXFLAGS='$(CXXFLAGS)' CPPFLAGS='$(CPPFLAGS)' GPERF='$(GPERF)' $(srcdir)/validate

check-lang-syntax : force
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -c
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -C
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -E
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -G
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -G -C
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -G -E
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -D
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k2   $(srcdir)/jstest1.gperf -D
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -D -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k2   $(srcdir)/jstest1.gperf -D -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -S 10
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -S 10 -c
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -S 10 -C
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -S 10 -E
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -S 10 -G
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -S 10 -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -S 10 -D
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k2   $(srcdir)/jstest1.gperf -S 10 -D
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -S 10 -D -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k2   $(srcdir)/jstest1.gperf -S 10 -D -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -S 1000
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -c
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -C
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -E
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -G
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -G -C
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -G -E
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -D
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k2   $(srcdir)/jstest1.gperf -P -D
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -D -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k2   $(srcdir)/jstest1.gperf -P -D -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -S 10
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -S 10 -c
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -S 10 -C
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -S 10 -E
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -S 10 -G
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -S 10 -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -S 10 -D
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k2   $(srcdir)/jstest1.gperf -P -S 10 -D
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -S 10 -D -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k2   $(srcdir)/jstest1.gperf -P -S 10 -D -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -S 1000
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -Q auxstrings
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -P -Q auxstrings -S 10
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -K key_name
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -H hash_function_name
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -W word_list_name
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf -l --length-table-name=length_table_name
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf --chm
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf --chm -r
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf --chm -r --allow-hash-fudging
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf --chm -r -s 3 --allow-hash-fudging
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf --chm3
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf --chm3 -r
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf --chm3 -r --allow-hash-fudging
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf --chm3 -r -s 3 --allow-hash-fudging
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf --bdz
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf --bdz -r
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf --bdz -r --allow-hash-fudging
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest1.gperf --bdz -r -s 3 --allow-hash-fudging
	sed -e 's,in_word_set,lookup_function_name,g' < $(srcdir)/jstest1.gperf > tmp-jstest1.gperf && \
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 tmp-jstest1.gperf -N lookup_function_name
	sed -e 's,Perfect_Hash,class_name,g' < $(srcdir)/jstest1.gperf > tmp-jstest1.gperf && \
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 tmp-jstest1.gperf -Z class_name
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -c
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -C
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -E
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -G
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -G -C
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -G -E
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -D
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k2   $(srcdir)/jstest2.gperf -t -D
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -D -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k2   $(srcdir)/jstest2.gperf -t -D -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -S 10
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -S 10 -c
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -S 10 -C
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -S 10 -E
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -S 10 -G
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -S 10 -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -S 10 -D
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k2   $(srcdir)/jstest2.gperf -t -S 10 -D
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -S 10 -D -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k2   $(srcdir)/jstest2.gperf -t -S 10 -D -l
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -S 1000
	sed -e 's,name,key_name,g' < $(srcdir)/jstest2.gperf > tmp-jstest2.gperf && \
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 tmp-jstest2.gperf -t -K key_name
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 $(srcdir)/jstest2.gperf -t -H hash_function_name
	sed -e 's,in_word_set,lookup_function_name,g' < $(srcdir)/jstest2.gperf > tmp-jstest2.gperf && \
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 tmp-jstest2.gperf -t -N lookup_function_name
	sed -e 's,Perfect_Hash,class_name,g' < $(srcdir)/jstest2.gperf > tmp-jstest2.gperf && \
	$(VALIDATE) KR-C,C,ANSI-C,C++ -k1,2 tmp-jstest2.gperf -t -Z class_name
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -c
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -C
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -E
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -G
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -G -C
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -G -E
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -l
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -D
	$(VALIDATE) C,ANSI-C,C++ -k2   $(srcdir)/jstest3.gperf -t -D
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -D -l
	$(VALIDATE) C,ANSI-C,C++ -k2   $(srcdir)/jstest3.gperf -t -D -l
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -S 10
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -S 10 -c
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -S 10 -C
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -S 10 -E
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -S 10 -G
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -S 10 -l
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -S 10 -D
	$(VALIDATE) C,ANSI-C,C++ -k2   $(srcdir)/jstest3.gperf -t -S 10 -D
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -S 10 -D -l
	$(VALIDATE) C,ANSI-C,C++ -k2   $(srcdir)/jstest3.gperf -t -S 10 -D -l
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -S 1000
	sed -e 's,name,key_name,g' < $(srcdir)/jstest3.gperf > tmp-jstest3.gperf && \
	$(VALIDATE) C,ANSI-C,C++ -k1,2 tmp-jstest3.gperf -t -K key_name
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest3.gperf -t -H hash_function_name
	sed -e 's,in_word_set,lookup_function_name,g' < $(srcdir)/jstest3.gperf > tmp-jstest3.gperf && \
	$(VALIDATE) C,ANSI-C,C++ -k1,2 tmp-jstest3.gperf -t -N lookup_function_name
	sed -e 's,Perfect_Hash,class_name,g' < $(srcdir)/jstest3.gperf > tmp-jstest3.gperf && \
	$(VALIDATE) C,ANSI-C,C++ -k1,2 tmp-jstest3.gperf -t -Z class_name
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -c
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -C
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -E
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -G
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -G -C
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -G -E
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -l
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -D
	$(VALIDATE) C,ANSI-C,C++ -k2   $(srcdir)/jstest4.gperf -t -P -D
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -D -l
	$(VALIDATE) C,ANSI-C,C++ -k2   $(srcdir)/jstest4.gperf -t -P -D -l
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -S 10
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -S 10 -c
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -S 10 -C
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -S 10 -E
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -S 10 -G
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -S 10 -l
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -S 10 -D
	$(VALIDATE) C,ANSI-C,C++ -k2   $(srcdir)/jstest4.gperf -t -P -S 10 -D
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -S 10 -D -l
	$(VALIDATE) C,ANSI-C,C++ -k2   $(srcdir)/jstest4.gperf -t -P -S 10 -D -l
	$(VALIDATE) C,ANSI-C,C++ -k1,2 $(srcdir)/jstest4.gperf -t -P -S 1000
	sed -e 's,stringpool,auxstrings,g' < $(srcdir)/jstest4.gperf > tmp-jstest4.gperf && \
	$(VALIDATE) C,ANSI-C,C++ -k1,2 tmp-jstest4.gperf -t -P -Q auxstrings
	sed -e 's,stringpool,auxstrings,g' < $(srcdir)/jstest4.gperf > tmp-jstest4.gperf && \
	$(VALIDATE) C,ANSI-C,C++ -k1,2 tmp-jstest4.gperf -t -P -Q auxstrings -S 10
	$(VALIDATE) KR-C,C,ANSI-C,C++ $(srcdir)/intkeys1.gperf
	$(VALIDATE) KR-C,C,ANSI-C,C++ $(srcdir)/intkeys1.gperf -C
	$(VALIDATE) KR-C,C,ANSI-C,C++ $(srcdir)/intkeys1.gperf -E
	$(VALIDATE) KR-C,C,ANSI-C,C++ $(srcdir)/intkeys1.gperf -G
	$(VALIDATE) KR-C,C,ANSI-C,C++ $(srcdir)/intkeys1.gperf -G -C
	$(VALIDATE) KR-C,C,ANSI-C,C++ $(srcdir)/intkeys1.gperf -G -E
	$(VALIDATE) KR-C,C,ANSI-C,C++ $(srcdir)/intkeys1.gperf -W word_list_name -H hash_function_name
	sed -e 's,in_word_set,lookup_function_name,g' < $(srcdir)/intkeys1.gperf > tmp-intkeys1.gperf && \
	$(VALIDATE) KR-C,C,ANSI-C,C++ tmp-intkeys1.gperf -N lookup_function_name
	sed -e 's,Perfect_Hash,class_name,g' < $(srcdir)/intkeys1.gperf > tmp-intkeys1.gperf && \
	$(VALIDATE) KR-C,C,ANSI-C,C++ tmp-intkeys1.gperf -Z class_name
	$(VALIDATE) C,ANSI-C,C++ $(srcdir)/intkeys2.gperf -K code
	$(VALIDATE) C,ANSI-C,C++ $(srcdir)/intkeys2.gperf -K code -C
	$(VALIDATE) C,ANSI-C,C++ $(srcdir)/intkeys2.gperf -K code -E
	$(VALIDATE) C,ANSI-C,C++ $(srcdir)/intkeys2.gperf -K code -G
	$(VALIDATE) C,ANSI-C,C++ $(srcdir)/intkeys2.gperf -K code -G -C
	$(VALIDATE) C,ANSI-C,C++ $(srcdir)/intkeys2.gperf -K code -G -E
	$(VALIDATE) C,ANSI-C,C++ $(srcdir)/intkeys2.gperf -K code -F ', 0'

CLEANFILES = \
  *.$(OBJEXT) core *inset.c output.* *.out \
  lout*$(EXEEXT) languages*.c c2.c c4.c cout*$(EXEEXT) \
  mphdup.txt mphdup.c mphdup$(EXEEXT) \
  mphdefault.txt mphdefault.c mphdefault.err mphdefault.gperf \
  mphdefault$(EXEEXT) \
  aout$(EXEEXT) lu2out$(EXEEXT) lu8out$(EXEEXT) \
  m3out$(EXEEXT) pout$(EXEEXT) preout$(EXEEXT) smtp.c smtp$(EXEEXT) \
  *.manifest tmp-* valitest* \
  intkeys1.c intkeys1$(EXEEXT) intkeys2.c intkeys2$(EXEEXT) intkeys-err.* \
  hashonly.c hashonly.cc hashonly$(EXEEXT) hashonly-cxx$(EXEEXT) \
  hashonly-err.out

clean-local :
	rm -rf *.dSYM

EXTRA_DIST = \
    test.c test1.c test-hash.c test-hash.cc \
  c.gperf c.exp \
  ada.gperf ada-res.exp adadefs.gperf ada-pred.exp \
  modula3.gperf modula.exp \
  pascal.gperf pascal.exp \
  lang-utf8.gperf lang-utf8.exp \
  lang-ucs2.gperf lang-ucs2.in lang-ucs2.exp test2.c \
  smtp.gperf \
  c-parse.gperf c-parse.exp \
  objc.gperf objc.exp \
  chill.gperf chill.exp \
  cplusplus.gperf cplusplus.exp \
  java.gperf java.exp \
  modula2.gperf modula2.exp \
  test-4.exp \
  gpc.gperf gpc.exp \
  permut2.gperf permut2.exp \
  permut3.gperf permut3.exp \
  permutc2.gperf permutc2.exp \
  charsets.gperf charsets.exp \
  languages.gperf languages.exp \
  incomplete.gperf incomplete.exp \
  test-6.exp \
  test-7.exp \
  generate-5000.sh 5000.gperf 5000.exp \
  validate \
  jstest1.gperf \
  jstest2.gperf \
  jstest3.gperf \
  jstest4.gperf \
  c++.gperf irc.gperf jscript.gperf makeinfo.gperf \
  intkeys1.gperf intkeys1.exp intkeys2.gperf intkeys2.exp \
  perf.py perf_test.c

.PHONY : check-local extracheck run-perf force
force :
