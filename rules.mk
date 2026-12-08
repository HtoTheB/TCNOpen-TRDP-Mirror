#//
#// $Id: rules.mk 2513 2026-12-08 11:20:46Z b-scherer $
#//
#// DESCRIPTION    Basic Make Rules to create TRDP
#//
#// AUTHOR         Alstom Transportation Germany GmbH
#//
#// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0 
#// If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/
#// Copyright Alstom SA or its subsidiaries and others, 2014-2026. All rights reserved.
#//

#
# Include the make variables (CC, etc...)
#

ECHO    = echo

ifeq ($(OS),Windows_NT)
    PYTHON ?= python
    NULLDEV := NUL
else
    PYTHON ?= python3
    NULLDEV := /dev/null
endif

ifeq ($(TARGET_OS), VXWORKS)
    AS	= $(TCPATH)as$(TCPOSTFIX)
    LD	= $(TCPATH)ld$(TCPOSTFIX)
    CC	= $(TCPATH)cc$(TCPOSTFIX)
    CPP	= $(CC) -E
    AR	= $(TCPATH)ar$(TCPOSTFIX)
    NM	= $(TCPATH)nm$(TCPOSTFIX)
    STRIP	= @echo "No stripping in VxWorks"
    OBJCOPY = $(TCPATH)objcopy$(TCPOSTFIX)
    OBJDUMP = $(TCPATH)objdump$(TCPOSTFIX)
    RANLIB	= $(TCPATH)RANLIB$(TCPOSTFIX)
else
    ifeq ($(TARGET_OS), INTEGRITY)
        CC	= cc$(TCPOSTFIX)
    else
        # WINDOWS, LINUX and all other
        AS	= $(TCPATH)$(TCPREFIX)as
        LD	= $(TCPATH)$(TCPREFIX)ld
        CC	= $(TCPATH)$(TCPREFIX)gcc
        CPP	= $(CC) -E
        AR	= $(TCPATH)$(TCPREFIX)ar
        NM	= $(TCPATH)$(TCPREFIX)nm
        STRIP	= $(TCPATH)$(TCPREFIX)strip
        OBJCOPY = $(TCPATH)$(TCPREFIX)objcopy
        OBJDUMP = $(TCPATH)$(TCPREFIX)objdump
        RANLIB	= $(TCPATH)$(TCPREFIX)ranlib
        LN	= ln -s
    endif
endif

# Platform specific executable suffix
ifneq ($(filter WIN32 WIN64,$(TARGET_OS)),)
    EXEEXT = .exe
else
    EXEEXT =
endif
