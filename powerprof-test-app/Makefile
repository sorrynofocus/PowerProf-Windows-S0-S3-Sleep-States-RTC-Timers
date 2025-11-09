# Makefile for building PowerProf with MSBuild
# Install make: 
# 1. https://gnuwin32.sourceforge.net/packages/make.htm
# 2. Choose complete setup package installer.
# 3. Add C:\Program Files (x86)\GnuWin32\bin to PATH
# 4. Open dev tools prompt C:\Program Files\Microsoft Visual Studio\2022\Enterprise\Common7\Tools\VsDevCmd.bat
# ==========================================================
#
# Usage examples:
#   make release			# Build x64-Release (default)
#   make build				  # Build x64-Release (default)
#   make debug				# Build x64-Debug
#   make clean				  # Remove intermediate & output files for current CONFIG/PLATFORM. For a full clean do:
#   make clean CONFIG=Release PLATFORM=x64 && make clean CONFIG=Debug PLATFORM=x64
#   make -n delcache     #dry-run clean
#
# CircleCI: add a step such as
#   - run: make release
# 
# ----------------------------------------------------------
#SHELL := C:/Windows/System32/cmd.exe
#.SHELLFLAGS := /C
SHELL := C:/Program\ Files/Git/usr/bin/bash.exe

# ---- Configurable variables ---------------------------------------------
# Override on the command line if necessary, e.g. `make PLATFORM=Win32`.
PROJ=powerprof-test-app
SOLUTION  ?= $(PROJ).sln
VSDEV := C:\Program Files\Microsoft Visual Studio\2022\Enterprise\Common7\Tools\VsDevCmd.bat
MSBUILD   ?= C:\Program Files\Microsoft Visual Studio\2022\Enterprise\MSBuild\Current\Bin\amd64\MSBuild.exe
CONFIG    ?= Release
PLATFORM  ?= x64

# MSYS2_ARG_CONV_EXCL is a semicolon-separated list of patterns that the converter must ignore.
#MSYS2_ARG_CONV_EXCL="/m;/t;/p;--nr"
#export MSYS2_ARG_CONV_EXCL

# Convenience phony targets -----------------------------------------------
.PHONY: all help release debug clean delcache

all: release

help:
	@echo "Targets:"
	@echo "  make release    - Build x64-Release (default)"
	@echo "  make release    - Build x64-Release (default)"
	@echo "  make debug     - Build x64-Debug"
	@echo "  make clean       - MSBuild clean"
	@echo "  make delcache  - clean build and intermediate dirs."

release: CONFIG := Release
release: PLATFORM := x64
release: build

debug: CONFIG := Debug
debug: PLATFORM := x64
debug: build

# multi-proc (/m) and stop on first failure (/nr:false) 
# /p:GenerateFullPaths helps some CI log parsers.

build:
	MSYS2_ARG_CONV_EXCL="/m;/p;--nr" \
	"$(MSBUILD)" $(SOLUTION) /m \
		/p:Configuration=$(CONFIG) \
		/p:Platform=$(PLATFORM) \
		/p:GenerateFullPaths=true \
		/nr:false


clean: 	delcache
	MSYS2_ARG_CONV_EXCL="/m;/t;/p" \
	"$(MSBUILD)" $(SOLUTION) \
	/t:Clean \
	/p:Configuration=$(CONFIG) \
	/p:Platform=$(PLATFORM)


delcache:
	-@rm -rf ./"$(PLATFORM)" ./"$(PROJ)"
#	-@cmd /C "rd /s /q \"$(PLATFORM)\" 2>nul || exit 0"


