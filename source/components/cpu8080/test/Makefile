# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      Makefile
#       Purpose :   Builds the 8080 test harness, and runs the CP/M 8080 test programs on it
#                   (downloaded at a fixed version : run, never copied into the repository).
#       Date :      16th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       make                    all four : 8080PRE, TST8080, CPUTEST, 8080EXM
#       make quick              all but 8080EXM (which takes a minute or so)

#
#       The programs are from github.com/superzazu/8080 (cpu_tests/, MIT licence) : only the
#       .COM files are used. 8080EXM checks the flags of every instruction against CRCs
#       from a real 8080 ; the others check results, and report errors.
#
# *******************************************************************************************
# *******************************************************************************************

TESTS_VERSION = 274ffd700b81baabea99b0963bc1260b67132185
BUILD = build
TESTS = $(BUILD)/8080-$(TESTS_VERSION)/cpu_tests
LIB = ../..
CFLAGS = -O2 -Wall -Wno-unused-function -DRUNTIME -I../include -I$(LIB)/common/include

all: test

$(TESTS)/.download-complete:
	mkdir -p $(BUILD)
	rm -rf $(BUILD)/download
	git init -q $(BUILD)/download
	git -C $(BUILD)/download remote add origin https://github.com/superzazu/8080.git
	git -C $(BUILD)/download fetch -q --depth 1 origin $(TESTS_VERSION)
	git -C $(BUILD)/download -c advice.detachedHead=false checkout -q FETCH_HEAD
	rm -rf $(BUILD)/8080-$(TESTS_VERSION)
	mv $(BUILD)/download $(BUILD)/8080-$(TESTS_VERSION)
	touch $@

SOURCES = harness.c ../src/cpu_state.c ../src/cpu_table.c ../src/cpu_disassemble.c

$(BUILD)/harness: $(SOURCES) $(wildcard ../include/*.h)
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ $(SOURCES)

quick: $(BUILD)/harness $(TESTS)/.download-complete
	$(BUILD)/harness $(TESTS)/8080PRE.COM
	$(BUILD)/harness $(TESTS)/TST8080.COM
	$(BUILD)/harness $(TESTS)/CPUTEST.COM

test: quick
	$(BUILD)/harness $(TESTS)/8080EXM.COM

clean:
	rm -rf $(BUILD)

.PHONY: all test quick clean
