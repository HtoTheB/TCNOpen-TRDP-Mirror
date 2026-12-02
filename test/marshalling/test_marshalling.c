/**********************************************************************************************************************/
/**
 * @file            test_marshalling.c
 *
 * @brief           Test application for TRDP marshalling
 *
 * @details         Send PD Pull request for statistics and display them by unmarshalling them
 *
 * @note            Project: TCNOpen TRDP prototype stack
 *
 * @author          Bernd Loehr, NewTec GmbH
 *
 * @remarks This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. 
 *          If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *          Copyright Alstom SA or its subsidiaries and others, 2013-2023. All rights reserved.
 *
 * $Id: test_marshalling.c 2499 2026-12-02 12:37:29Z b-scherer $
 *
 *      BS 2026-10-12: Ticket #481 Added test cases for verification
 *      IB 2021-08-09: Ticket #374 'init added for TRDP_EXTRA_LABEL_T name' in datasets using TRDP_DATASET_T
 *      SB 2019-05-24: Ticket #252 Bug in unmarshalling/marshalling of TIMEDATE48 and TIMEDATE64
 *      BL 2018-09-05: Ticket #211 XML handling: Dataset Name should be stored in TRDP_DATASET_ELEMENT_T
 *      BL 2018-04-27: Testing ticket #197
 *      BL 2017-06-30: Compiler warnings, local prototypes added
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <trdp_if_light.h>
#include "tau_marshall.h"
#include "vos_utils.h"
#include "../../src/common/tau_marshall_private.h"

#define APP_VERSION         "1.5"
#define APP_USE             "TRDP marshalling test tool"
#define RESERVED_MEMORY     240000
#define PREALLOCATE         {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0}

/*    Test data sets    */
TRDP_DATASET_T  gDataSet1990 =
{
    1990,       /*    dataset/com ID  */
    0,          /*    reserved        */
    2,          /*    No of elements, var size    */
	{'\0'},          /*    name */
    {           /*    TRDP_DATASET_ELEMENT_T[]    */
        {
            TRDP_UINT8,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_CHAR8,
            16,
            NULL, NULL, 0, 0, NULL
        }
    }
};

TRDP_DATASET_T  gDataSet1991 =
{
    1991,       /*    dataset/com ID  */
    0,          /*    reserved        */
    2,          /*    No of elements, var size    */
	{'\0'},          /*    name */
    {           /*    TRDP_DATASET_ELEMENT_T[]    */
        {
            TRDP_UINT8,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            1990,
            1,
            NULL, NULL, 0, 0, NULL
        }
    }
};

TRDP_DATASET_T  gDataSet1992 =
{
    1992,       /*    dataset/com ID  */
    0,          /*    reserved        */
    2,          /*    No of elements, var size    */
	{'\0'},          /*    name */
    {           /*    TRDP_DATASET_ELEMENT_T[]    */
        {
            TRDP_UINT8,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            1991,
            1,
            NULL, NULL, 0, 0, NULL
        }
    }
};

TRDP_DATASET_T  gDataSet1993 =
{
    1993,       /*    dataset/com ID  */
    0,          /*    reserved        */
    2,          /*    No of elements, var size    */
	{'\0'},          /*    name */
    {           /*    TRDP_DATASET_ELEMENT_T[]    */
        {
            TRDP_UINT8,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            1992,
            1,
            NULL, NULL, 0, 0, NULL
        }
    }
};

TRDP_DATASET_T  gDataSet1000 =
{
    1000,       /*    dataset/com ID  */
    0,          /*    reserved        */
    65,         /*    No of elements    */
	{'\0'},          /*    name */
    {           /*    TRDP_DATASET_ELEMENT_T[]    */
        {
            TRDP_BOOL8,         /*    data type         */
            1,                  /*    no of elements    */
            NULL, NULL, 0, 0, NULL
        },                      /* size = 1 */
        {
            TRDP_CHAR8,
            1,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 2 */
        {
            TRDP_UTF16,
            1,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 4 */
        {
            TRDP_INT8,
            1,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 5 */
        {
            TRDP_INT16,
            1,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 7 */
        {
            TRDP_INT32,
            1,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 11 */
        {
            TRDP_INT64,
            1,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 19 */
        {
            TRDP_UINT8,
            1,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 20 */
        {
            TRDP_UINT16,
            1,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 22 */
        {
            TRDP_UINT32,
            1,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 26 */
        {
            TRDP_UINT64,    /* 10    */
            1,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 34 */
        {
            TRDP_REAL32,
            1,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 38 */
        {
            TRDP_REAL64,
            1,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 46 */
        {
            TRDP_TIMEDATE32,
            1,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 50 */
        {
            TRDP_TIMEDATE48,
            1,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 56 */
        {
            TRDP_TIMEDATE64,        /* 15    */
            1,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 64 */
        {    /* 16    */
            TRDP_BOOL8,         /*    data type        */
            4,                  /*    no of elements    */
            NULL, NULL, 0, 0, NULL
        },                      /* size = 68 */
        {
            TRDP_CHAR8,
            16,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 84 */
        {
            TRDP_UTF16,
            16,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 116 */
        {
            TRDP_INT8,
            4,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 120 */
        {
            TRDP_INT16,    /* 20    */
            4,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 128 */
        {
            TRDP_INT32,
            4,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 144 */
        {
            TRDP_INT64,
            4,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 176 */
        {
            TRDP_UINT8,
            4,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 180 */
        {
            TRDP_UINT16,
            4,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 188 */
        {
            TRDP_UINT32,        /* 25    */
            4,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 204 */
        {
            TRDP_UINT64,
            4,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 236 */
        {
            TRDP_REAL32,
            4,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 252 */
        {
            TRDP_REAL64,
            4,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 284 */
        {
            TRDP_TIMEDATE32,
            4,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 300 */
        {
            TRDP_TIMEDATE48,    /* 30    */
            4,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 324 */
        {
            TRDP_TIMEDATE64,
            4,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 356 */
        {
            TRDP_UINT16,    /* 32    */
            1,
            NULL, NULL, 0, 0, NULL
        },                      /* size = 358 */
        {
            TRDP_BOOL8,   /*    data type        */
            0,               /*    no of elements    */
            NULL, NULL, 0, 0, NULL
        },                      /* size = 362 for current test! */
        {
            TRDP_UINT16,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_CHAR8,
            0,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT16,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UTF16,
            0,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT16,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_INT8,
            0,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT16,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_INT16,
            0,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT16,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_INT32,
            0,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT16,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_INT64,
            0,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT16,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT8,
            0,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT16,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT16,
            0,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT16,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT32,
            0,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT16,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT64,
            0,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT16,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_REAL32,
            0,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT16,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_REAL64,
            0,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT16,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_TIMEDATE32,
            0,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT16,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_TIMEDATE48,
            0,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT16,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_TIMEDATE64,
            0,
            NULL, NULL, 0, 0, NULL
        },
        {
            1993,
            1,
            NULL, NULL, 0, 0, NULL
        }
    }
};

TRDP_DATASET_T  gDataSet1001 =
{
    1001,       /*    dataset/com ID  */
    0,          /*    reserved        */
    3,          /*    No of elements, var size    */
	{'\0'},          /*    name */
    {           /*    TRDP_DATASET_ELEMENT_T[]    */
        {
            TRDP_TIMEDATE64,    /*    Array    */
            4,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT16,        /*    Size of variable dataset    */
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_UINT8,
            0,
            NULL, NULL, 0, 0, NULL
        }
    }
};

TRDP_DATASET_T  gDataSet2002 =
{
    2002,       /*    dataset/com ID  */
    0,          /*    reserved        */
    3,          /*    No of elements, var size    */
	{'\0'},          /*    name */
    {           /*    TRDP_DATASET_ELEMENT_T[]    */
        {
            TRDP_CHAR8,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_INT32,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_INT32,
            1,
            NULL, NULL, 0, 0, NULL
        }
    }
};

TRDP_DATASET_T  gDataSet2003 =
{
    2003,       /*    dataset/com ID  */
    0,          /*    reserved        */
    3,          /*    No of elements, var size    */
	{'\0'},          /*    name */
    {           /*    TRDP_DATASET_ELEMENT_T[]    */
        {
            TRDP_UINT32,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            TRDP_CHAR8, //TRDP_INT32,
            1,
            NULL, NULL, 0, 0, NULL
        },
        {
            2002,
            1,
            NULL, NULL, 0, 0, NULL
        }
    }
};

static TRDP_DATASET_T gBoundsFixedDataset =
{
    3001, 0, 1, {'\0'},
    {
        {TRDP_UINT32, 3, NULL, NULL, 0, 0, NULL}
    }
};

static TRDP_DATASET_T gBoundsVariableDataset =
{
    3002, 0, 2, {'\0'},
    {
        {TRDP_UINT32, 1, NULL, NULL, 0, 0, NULL},
        {TRDP_UINT32, TRDP_VAR_SIZE, NULL, NULL, 0, 0, NULL}
    }
};

static TRDP_DATASET_T gBoundsUint8Dataset =
{
    3003, 0, 1, {'\0'},
    {
        {TRDP_UINT8, 2, NULL, NULL, 0, 0, NULL}
    }
};

static TRDP_DATASET_T gBoundsUint16Dataset =
{
    3004, 0, 1, {'\0'},
    {
        {TRDP_UINT16, 2, NULL, NULL, 0, 0, NULL}
    }
};

static TRDP_DATASET_T gBoundsTimedate48Dataset =
{
    3005, 0, 1, {'\0'},
    {
        {TRDP_TIMEDATE48, 2, NULL, NULL, 0, 0, NULL}
    }
};

static TRDP_DATASET_T gBoundsUint64Dataset =
{
    3006, 0, 1, {'\0'},
    {
        {TRDP_UINT64, 2, NULL, NULL, 0, 0, NULL}
    }
};

static TRDP_DATASET_T gBoundsSizeFixedPoisonDataset =
{
    3007, 0, 3, {'\0'},
    {
        {TRDP_UINT8, 1, NULL, NULL, 0, 0, NULL},
        {TRDP_UINT32, 0, NULL, NULL, 0, 0, NULL},
        {TRDP_UINT8, TRDP_VAR_SIZE, NULL, NULL, 0, 0, NULL}
    }
};

static TRDP_DATASET_T gBoundsSizeVariablePoisonDataset =
{
    3008, 0, 3, {'\0'},
    {
        {TRDP_UINT8, 1, NULL, NULL, 0, 0, NULL},
        {TRDP_UINT32, TRDP_VAR_SIZE, NULL, NULL, 0, 0, NULL},
        {TRDP_UINT8, TRDP_VAR_SIZE, NULL, NULL, 0, 0, NULL}
    }
};

/*    Will be sorted by tau_initMarshall    */
TRDP_DATASET_T  *gDataSets[] =
{
    &gDataSet1001,
    &gDataSet1000,
    &gDataSet1990,
    &gDataSet1991,
    &gDataSet1992,
    &gDataSet1993,
    &gDataSet2002,
    &gDataSet2003,
    &gBoundsFixedDataset,
    &gBoundsVariableDataset,
    &gBoundsUint8Dataset,
    &gBoundsUint16Dataset,
    &gBoundsTimedate48Dataset,
    &gBoundsUint64Dataset,
    &gBoundsSizeFixedPoisonDataset,
    &gBoundsSizeVariablePoisonDataset
};

struct myDataSet1990
{
    UINT8   level;
    char    string[16];
};

struct myDataSet1991
{
    UINT8                   level;
    struct myDataSet1990    ds;
};

struct myDataSet1992
{
    UINT8                   level;
    struct myDataSet1991    ds;
};

struct myDataSet1993
{
    UINT8                   level;
    struct myDataSet1992    ds;
};

struct myDataSet1000
{
    UINT8                   bool8_1;
    char                    char8_1;
    INT16                   utf16_1;
    INT8                    int8_1;
    INT16                   int16_1;
    INT32                   int32_1;
    INT64                   int64_1;
    UINT8                   uint8_1;
    UINT16                  uint16_1;
    UINT32                  uint32_1;
    UINT64                  uint64_1;
    float                   float32_1;
    double                  float64_1;
    TIMEDATE32              timedate32_1;
    TIMEDATE48              timedate48_1;
    TIMEDATE64              timedate64_1;
    UINT8                   bool8_4[4];
    char                    char8_16[16];
    INT16                   utf16_4[16];
    INT8                    int8_4[4];
    INT16                   int16_4[4];
    INT32                   int32_4[4];
    INT64                   int64_4[4];
    UINT8                   uint8_4[4];
    UINT16                  uint16_4[4];
    UINT32                  uint32_4[4];
    UINT64                  uint64_4[4];
    float                   float32_4[4];
    double                  float64_4[4];
    TIMEDATE32              timedate32_4[4];
    TIMEDATE48              timedate48_4[4];
    TIMEDATE64              timedate64_4[4];
    UINT16                  size_bool8;
    UINT8                   bool8_0[4];
    UINT16                  size_char8;
    char                    char8_0[16];
    UINT16                  size_utf16;
    INT16                   utf16_0[16];
    UINT16                  size_int8;
    INT8                    int8_0[4];
    UINT16                  size_int16;
    INT16                   int16_0[4];
    UINT16                  size_int32;
    INT32                   int32_0[4];
    UINT16                  size_int64;
    INT64                   int64_0[4];
    UINT16                  size_uint8;
    UINT8                   uint8_0[4];
    UINT16                  size_uint16;
    UINT16                  uint16_0[4];
    UINT16                  size_uint32;
    UINT32                  uint32_0[4];
    UINT16                  size_uint64;
    UINT64                  uint64_0[4];
    UINT16                  size_float32;
    float                   float32_0[4];
    UINT16                  size_float64;
    double                  float64_0[4];
    UINT16                  size_timedate32;
    TIMEDATE32              timedate32_0[4];
    UINT16                  size_timedate48;
    TIMEDATE48              timedate48_0[4];
    UINT16                  size_timedate64;
    TIMEDATE64              timedate64_0[4];
    struct myDataSet1993    ds;
} gMyDataSet1000 =
{
    1,                               /* BOOL8 */
    'A',
    0x0030,
    0x12,
    0x1234,
    0x12345678,
    0x123456789ABCDEF0,
    0x12,
    0x1234,
    0x12345678,
    0x123456789ABCDEF0,
    0.12345f,
    0.12345678,
    0x12345678,
    {0x12345678, 0x9ABC},            /* 14    */
    {(INT32)0x12345678, (INT32)0x9ABCDEF0},
    {1, 0, 1, 0},                   /* BOOL8 array fixed size */
    "Hello old World",
    {0x0030, 0x0031, 0x0032, 0x0033, 0x0034, 0x0035, 0x0036, 0x0037, 0x0038, 0x0039, 0x0040, 0x0041, 0x0042, 0x0043,
     0x0044, 0},
    {0x12, 0x34, 0x56, 0x78},
    {(INT16)0x1234, (INT16)0x5678, (INT16)0x9ABC, (INT16)0xDEF0},    /* index == 20    */
    {0x12345671, 0x12345672, 0x12345673, 0x12345674},
    {0x123456789ABCDEF1, 0x123456789ABCDEF2, 0x123456789ABCDEF3, 0x123456789ABCDEF4},
    {0x01, 0x23, 0x45, 0x67},
    {0x1234, 0x5678, 0x9ABC, 0xDEF0},
    {0x12345671, 0x12345672, 0x12345673, 0x12345674},
    {0x123456789ABCDEF1, 0x123456789ABCDEF2, 0x123456789ABCDEF3, 0x123456789ABCDEF4},
    {0.12341f, 0.12342f, 0.12343f, 0.12344f},
    {0.12345671, 0.12345672, 0.12345673, 0.12345674},
    {0x12345671, 0x12345672, 0x12345673, 0x12345674},
    {{0x12345671, 0x89A1}, {0x12345672, 0x89A2}, {0x12345673, 0x89A3}, {0x12345674, 0x89A4}},
    {{(INT32)0x12345671, (INT32)0x89ABCDE1}, {(INT32)0x12345672, (INT32)0x89ABCDE2}, {(INT32)0x12345673, (INT32)0x89ABCDE3}, {(INT32)0x12345674, (INT32)0x89ABCDE4}},
    4,                                /* 32    */
    {1, 0, 1, 0},                    /* BOOL8 array var size */
    16,
    "Hello old World",
    16,
    {0x0030, 0x0031, 0x0032, 0x0033, 0x0034, 0x0035, 0x0036, 0x0037, 0x0038, 0x0039, 0x0040, 0x0041, 0x0042, 0x0043,
     0x0044, 0},
    4,
    {0x12, 0x34, 0x56, 0x78},
    4,
    {0x1234, 0x5678, (INT16)0x9ABC, (INT16)0xDEF0},
    4,
    {0x12345671, 0x12345672, 0x12345673, 0x12345674},    /* 43    */
    4,
    {0x123456789ABCDEF1, 0x123456789ABCDEF2, 0x123456789ABCDEF3, 0x123456789ABCDEF4},
    4,
    {0x12, 0x34, 0x56, 0x78},
    4,
    {0x1234, 0x5678, 0x9ABC, 0xDEF0},
    4,
    {0x12345671, 0x12345672, 0x12345673, 0x12345674},
    4,
    {0x123456789ABCDEF1, 0x123456789ABCDEF2, 0x123456789ABCDEF3, 0x123456789ABCDEF4},
    4,
    {0.12341f, 0.12342f, 0.12343f, 0.12344f},
    4,
    {0.12345671, 0.12345672, 0.12345673, 0.12345674},
    4,
    {0x12345671, 0x12345672, 0x12345673, 0x12345674},
    4,
    {{0x12345671, 0x89A1}, {0x12345672, 0x89A2}, {0x12345673, 0x89A3}, {0x12345674, 0x89A4}},
    4,
    {{(INT32)0x12345671, (INT32)0x89ABCDE1}, {(INT32)0x12345672, (INT32)0x89ABCDE2}, {(INT32)0x12345673, (INT32)0x89ABCDE3}, {(INT32)0x12345674, (INT32)0x4F54544F }},
    {1, {2, {3, {4, "Nested Datasets"}}}}
};

struct myDataSet1001
{
    TIMEDATE64  timedate64_4[4];
    UINT16      size;
    UINT8       array[4];
} gMyDataSet1001 =
{
    {{(INT32)0x12345671, (INT32)0x89ABCDE1}, {(INT32)0x12345672, (INT32)0x89ABCDE2}, {(INT32)0x12345673, (INT32)0x89ABCDE3}, {(INT32)0x12345674, (INT32)0x89ABCDE4}},
    4,
    {1, 0, 1, 0}                       /* UINT8 array var size */
};

/* Test ticket #197 */
struct DS2 {
    CHAR8 a1;
    INT32 b1;
    INT32 c1;
} gMyDataSet2002  =
{
    'a', 0x12345678, 0x23456789
};

struct myDataSet2003 {
    UINT32 a;
    //INT32 b;
    CHAR8 b;
    struct DS2 c;
} gMyDataSet2003  =
{
    0x12345678, -1, {0,0,0}
};

TRDP_COMID_DSID_MAP_T   gComIdMap[] =
{
    {1000, 1000},
    {1001, 1001},
    {2003, 2003},
    {3001, 3001},
    {3002, 3002},
    {3003, 3003},
    {3004, 3004},
    {3005, 3005},
    {3006, 3006},
    {3007, 3007},
    {3008, 3008}
};

UINT8   gDstDataBuffer[1500];
UINT32  *gpRefCon = NULL;

struct myDataSet1000    gMyDataSet1000Copy;
struct myDataSet1001    gMyDataSet1001Copy;
struct myDataSet2003    gMyDataSet2003Copy;

UINT8 gMarshalledData1000[] = { 1,
                            'A',
                            0x30,0x00, /* 0x0030 */
                            0x12,
                            0x34,0x12, /* 0x1234 */
                            0x78,0x56,0x34,0x12, /* 0x12345678 */
                            0xF0,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12, /* 0x123456789ABCDEF0 */
                            0x12,
                            0x34,0x12, /* 0x1234 */
                            0x78,0x56,0x34,0x12, /* 0x12345678 */
                            0xF0,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12, /* 0x123456789ABCDEF0 */
                            0x5B,0xD3,0xFC,0x3D, /* 0.12345f */
                            0x95,0xC8,0x91,0x10,0xDD,0x9A,0xBF,0x3F,  /* 0.12345678 */
                            0x78,0x56,0x34,0x12, /* 0x12345678 */
                            0x78,0x56,0x34,0x12, 0xBC,0x9A,  /* { 0x12345678, 0x9ABC } */          /* 14    */
                            0x78,0x56,0x34,0x12, 0xF0,0xDE,0xBC,0x9A, /* { (INT32)0x12345678, (INT32)0x9ABCDEF0 } */
                            0x01, 0x00, 0x01, 0x00,   /* { 1, 0, 1, 0 } */                   /* BOOL8 array fixed size */
                            'H','e','l','l','o',' ','o','l','d',' ','W','o','r','l','d',0x00,
                            0x30,0x00, 0x31,0x00, 0x32,0x00, 0x33,0x00, 0x34,0x00, 0x35,0x00, 0x36,0x00, 0x37,0x00, 0x38,0x00, 0x39,0x00, 0x40,0x00, 0x41,0x00, 0x42,0x00, 0x43,0x00, 0x44,0x00, 0x00,0x00,
                       /* { 0x0030,    0x0031,    0x0032,    0x0033,    0x0034,    0x0035,    0x0036,    0x0037,    0x0038,    0x0039,    0x0040,    0x0041,    0x0042,    0x0043,    0x0044,    0 } */
                            0x12, 0x34, 0x56, 0x78,  /* { 0x12, 0x34, 0x56, 0x78 } */
                            0x34,0x12, 0x78,0x56, 0xBC,0x9A, 0xF0,0xDE,   /* { (INT16)0x1234, (INT16)0x5678, (INT16)0x9ABC, (INT16)0xDEF0 } */    /* index == 20    */
                            0x71,0x56,0x34,0x12, 0x72,0x56,0x34,0x12, 0x73,0x56,0x34,0x12, 0x74,0x56,0x34,0x12,  /* { 0x12345671, 0x12345672, 0x12345673, 0x12345674 } */
                            0xF1,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12,  0xF2,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12,  0xF3,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12,  0xF4,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12,
                       /* { 0x123456789ABCDEF1,                       0x123456789ABCDEF2,                       0x123456789ABCDEF3,                       0x123456789ABCDEF4 } */
                            0x01, 0x23, 0x45, 0x67,   /*{ 0x01, 0x23, 0x45, 0x67 }*/
                            0x34,0x12, 0x78,0x56, 0xBC,0x9A, 0xF0,0xDE,  /* { 0x1234, 0x5678, 0x9ABC, 0xDEF0 } */
                            0x71,0x56,0x34,0x12, 0x72,0x56,0x34,0x12, 0x73,0x56,0x34,0x12, 0x74,0x56,0x34,0x12,  /* { 0x12345671, 0x12345672, 0x12345673, 0x12345674 } */
                            0xF1,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12, 0xF2,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12, 0xF3,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12, 0xF4,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12,  
                       /* { 0x123456789ABCDEF1,                      0x123456789ABCDEF2,                      0x123456789ABCDEF3,                      0x123456789ABCDEF4 } */
                            0x62,0xBE,0xFC,0x3D, 0xA0,0xC3,0xFC,0x3D, 0xDE,0xC8,0xFC,0x3D, 0x1C,0xCE,0xFC,0x3D,   /* { 0.12341f, 0.12342f, 0.12343f, 0.12344f } */
                            0x36,0xF8,0xEB,0xE3,0xDB,0x9A,0xBF,0x3F, 0xFB,0x15,0xDF,0x0E,0xDC,0x9A,0xBF,0x3F, 0xBF,0x33,0xD2,0x39,0xDC,0x9A,0xBF,0x3F, 0x83,0x51,0xC5,0x64,0xDC,0x9A,0xBF,0x3F,
                       /* { 0.12345671,                              0.12345672,                              0.12345673,                              0.12345674 } */
                            0x71,0x56,0x34,0x12, 0x72,0x56,0x34,0x12, 0x73,0x56,0x34,0x12, 0x74,0x56,0x34,0x12,  /* { 0x12345671, 0x12345672, 0x12345673, 0x12345674 } */
                            0x71,0x56,0x34,0x12, 0xA1,0x89,  0x72,0x56,0x34,0x12, 0xA2,0x89,  0x73,0x56,0x34,0x12, 0xA3,0x89,  0x74,0x56,0x34,0x12, 0xA4,0x89,                   
                     /* { { 0x12345671,          0x89A1 },{  0x12345672,          0x89A2 },{  0x12345673,          0x89A3 },{  0x12345674,          0x89A4 } } */
                            0x71,0x56,0x34,0x12, 0xE1,0xCD,0xAB,0x89,   0x72,0x56,0x34,0x12, 0xE2,0xCD,0xAB,0x89,  0x73,0x56,0x34,0x12, 0xE3,0xCD,0xAB,0x89,  0x74,0x56,0x34,0x12, 0xE4,0xCD,0xAB,0x89,
                     /* { { (INT32)0x12345671,   (INT32)0x89ABCDE1 },{ (INT32)0x12345672,    (INT32)0x89ABCDE2 },{ (INT32)0x12345673,   (INT32)0x89ABCDE3 },{ (INT32)0x12345674,   (INT32)0x89ABCDE4 } } */
                            0x00,0x04,                                /* 32    */
                            0x01, 0x00, 0x01, 0x00, /* { 1, 0, 1, 0 } */                   /* BOOL8 array var size */
                            0x00,0x10,
                            'H','e','l','l','o',' ','o','l','d',' ','W','o','r','l','d',0x00,
                            0x00,0x10,
                            0x30,0x00, 0x31,0x00, 0x32,0x00, 0x33,0x00, 0x34,0x00, 0x35,0x00, 0x36,0x00, 0x37,0x00, 0x38,0x00, 0x39,0x00, 0x40,0x00, 0x41,0x00, 0x42,0x00, 0x43,0x00, 0x44,0x00, 0x00,0x00,
                       /* { 0x0030,    0x0031,    0x0032,    0x0033,    0x0034,    0x0035,    0x0036,    0x0037,    0x0038,    0x0039,    0x0040,    0x0041,    0x0042,    0x0043,    0x0044,    0 } */
                            0x00,0x04,
                            0x12, 0x34, 0x56, 0x78,  /* { 0x12, 0x34, 0x56, 0x78 } */
                            0x00,0x04,
                            0x34,0x12, 0x78,0x56, 0xBC,0x9A, 0xF0,0xDE,   /* { (INT16)0x1234, (INT16)0x5678, (INT16)0x9ABC, (INT16)0xDEF0 } */
                            0x00,0x04,
                            0x71,0x56,0x34,0x12, 0x72,0x56,0x34,0x12, 0x73,0x56,0x34,0x12, 0x74,0x56,0x34,0x12,  /* { 0x12345671, 0x12345672, 0x12345673, 0x12345674 } */    /* 43    */
                            0x00,0x04,
                            0xF1,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12,  0xF2,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12,  0xF3,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12,  0xF4,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12,
                       /* { 0x123456789ABCDEF1,                       0x123456789ABCDEF2,                       0x123456789ABCDEF3,                       0x123456789ABCDEF4 } */
                            0x00,0x04,
                            0x12,0x34,0x56,0x78,/* { 0x12, 0x34, 0x56, 0x78 } */
                            0x00,0x04,
                            0x34,0x12, 0x78,0x56, 0xBC,0x9A, 0xF0,0xDE,  /* { 0x1234, 0x5678, 0x9ABC, 0xDEF0 } */
                            0x00,0x04,
                            0x71,0x56,0x34,0x12, 0x72,0x56,0x34,0x12, 0x73,0x56,0x34,0x12, 0x74,0x56,0x34,0x12,   /* { 0x12345671, 0x12345672, 0x12345673, 0x12345674 } */
                            0x00,0x04,
                            0xF1,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12,  0xF2,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12,  0xF3,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12,  0xF4,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12,
                       /* { 0x123456789ABCDEF1,                       0x123456789ABCDEF2,                       0x123456789ABCDEF3,                       0x123456789ABCDEF4 } */
                            0x00,0x04,
                            0x62,0xBE,0xFC,0x3D, 0xA0,0xC3,0xFC,0x3D, 0xDE,0xC8,0xFC,0x3D, 0x1C,0xCE,0xFC,0x3D,   /* { 0.12341f, 0.12342f, 0.12343f, 0.12344f } */
                            0x00,0x04,
                            0x36,0xF8,0xEB,0xE3,0xDB,0x9A,0xBF,0x3F, 0xFB,0x15,0xDF,0x0E,0xDC,0x9A,0xBF,0x3F, 0xBF,0x33,0xD2,0x39,0xDC,0x9A,0xBF,0x3F, 0x83,0x51,0xC5,0x64,0xDC,0x9A,0xBF,0x3F,
                            /* { 0.12345671,                              0.12345672,                              0.12345673,                              0.12345674 } */
                            0x00,0x04,
                            0x71,0x56,0x34,0x12, 0x72,0x56,0x34,0x12, 0x73,0x56,0x34,0x12, 0x74,0x56,0x34,0x12,  /* { 0x12345671, 0x12345672, 0x12345673, 0x12345674 } */
                            0x00,0x04,
                            0x71,0x56,0x34,0x12, 0xA1,0x89,  0x72,0x56,0x34,0x12, 0xA2,0x89,  0x73,0x56,0x34,0x12, 0xA3,0x89,  0x74,0x56,0x34,0x12, 0xA4,0x89,
                     /* { { 0x12345671,          0x89A1 },{  0x12345672,          0x89A2 },{  0x12345673,          0x89A3 },{  0x12345674,          0x89A4 } } */
                            0x00,0x04,
                            0x71,0x56,0x34,0x12, 0xE1,0xCD,0xAB,0x89,   0x72,0x56,0x34,0x12, 0xE2,0xCD,0xAB,0x89,  0x73,0x56,0x34,0x12, 0xE3,0xCD,0xAB,0x89,  0x74,0x56,0x34,0x12, 0xE4,0xCD,0xAB,0x89,
                    /* { { (INT32)0x12345671,   (INT32)0x89ABCDE1 },{ (INT32)0x12345672,    (INT32)0x89ABCDE2 },{ (INT32)0x12345673,   (INT32)0x89ABCDE3 },{ (INT32)0x12345674,   (INT32)0x89ABCDE4 } } */
                            1 ,2 ,3 ,4 , 'N','e','s','t','e','d',' ','D','a','t','a','s','e','t','s',0x00   /* { 1,{ 2,{ 3,{ 4, "Nested Datasets" } } } } */
                            };

/***********************************************************************************************************************
    Test marshalling and unmarshalling of test dataset
***********************************************************************************************************************/
static int test1()
{
    TRDP_ERR_T  err;
    UINT32      compSize    = 0;
    UINT32      bufSize     = 0;
    UINT32      bufSize2;
    BOOL8 comp_td48 = TRUE;
    BOOL8 comp_td64 = TRUE;
    UINT8 i;


    /*    Compute size of marshalled data */
    err = tau_calcDatasetSizeByComId(gpRefCon, 1000, (UINT8 *)&gMarshalledData1000, sizeof(gMarshalledData1000), &compSize, NULL);
    //err = tau_calcDatasetSizeByComId(gpRefCon, 1000, (UINT8 *) &gMyDataSet1000, sizeof(gMyDataSet1000), &compSize, NULL);

    if (err != TRDP_NO_ERR)
    {
        printf("tau_calcDatasetSizeByComId returns error %d\n", err);
        return 1;
    }

    printf("Precomputed size of marshalled dataset for ComId %d is %u...\n", 1000, compSize);

    if (compSize == sizeof(gMyDataSet1000))
    {
        printf("...seems OK!\n");
    }
    else
    {
        printf("...### Precomputed size is wrong (> %lu which is sizeof(ds) )!\n", (unsigned long) sizeof(gMyDataSet1000));
    }

    bufSize = compSize;
    memset(gDstDataBuffer, 0, bufSize);

    err = tau_marshall(gpRefCon, 1000, (UINT8 *) &gMyDataSet1000, sizeof(gMyDataSet1000), gDstDataBuffer, &bufSize, NULL);

    if (err != TRDP_NO_ERR)
    {
        printf("tau_marshall returns error %d\n", err);
        return 1;
    }

    printf("Marshalled size of dataset for ComId %d is %u\n", 1000, bufSize);

    if (compSize <= sizeof(gMyDataSet1000))
    {
        printf("...seems OK!\n");
    }
    else
    {
        printf("...### Marshalled size is different!\n");
    }

    bufSize2 = sizeof(gMyDataSet1000Copy);
    memset(&gMyDataSet1000Copy, 0, bufSize2);

    err = tau_unmarshall(gpRefCon, 1000, gDstDataBuffer, bufSize, (UINT8 *) &gMyDataSet1000Copy, &bufSize2, NULL);

    if (err != TRDP_NO_ERR)
    {
        printf("tau_unmarshall returns error %d\n", err);
        return 1;
    }

    /* to avoid potential errors because of different data in padding */

    for (i = 0; i < 4; i++)
    {
        comp_td48 &= gMyDataSet1000.timedate48_0[i].sec == gMyDataSet1000Copy.timedate48_0[i].sec;
        comp_td48 &= gMyDataSet1000.timedate48_0[i].ticks == gMyDataSet1000Copy.timedate48_0[i].ticks;
    }

    for (i = 0; i < 4; i++)
    {
        comp_td64 &= gMyDataSet1000.timedate64_0[i].tv_sec == gMyDataSet1000Copy.timedate64_0[i].tv_sec;
        comp_td64 &= gMyDataSet1000.timedate64_0[i].tv_usec == gMyDataSet1000Copy.timedate64_0[i].tv_usec;
    }
    
    if
        ((gMyDataSet1000.bool8_1 == gMyDataSet1000Copy.bool8_1) &&
        (gMyDataSet1000.char8_1 == gMyDataSet1000Copy.char8_1) &&
            (gMyDataSet1000.utf16_1 == gMyDataSet1000Copy.utf16_1) &&
            (gMyDataSet1000.int8_1 == gMyDataSet1000Copy.int8_1) &&
            (gMyDataSet1000.int16_1 == gMyDataSet1000Copy.int16_1) &&
            (gMyDataSet1000.int32_1 == gMyDataSet1000Copy.int32_1) &&
            (gMyDataSet1000.int64_1 == gMyDataSet1000Copy.int64_1) &&
            (gMyDataSet1000.uint8_1 == gMyDataSet1000Copy.uint8_1) &&
            (gMyDataSet1000.uint16_1 == gMyDataSet1000Copy.uint16_1) &&
            (gMyDataSet1000.uint32_1 == gMyDataSet1000Copy.uint32_1) &&
            (gMyDataSet1000.uint64_1 == gMyDataSet1000Copy.uint64_1) &&
            (gMyDataSet1000.float32_1 == gMyDataSet1000Copy.float32_1) &&
            (gMyDataSet1000.float64_1 == gMyDataSet1000Copy.float64_1) &&
            (gMyDataSet1000.timedate32_1 == gMyDataSet1000Copy.timedate32_1) &&
            (gMyDataSet1000.timedate48_1.sec == gMyDataSet1000Copy.timedate48_1.sec) &&
            (gMyDataSet1000.timedate48_1.ticks == gMyDataSet1000Copy.timedate48_1.ticks) &&
            (gMyDataSet1000.timedate64_1.tv_sec == gMyDataSet1000Copy.timedate64_1.tv_sec) &&
            (gMyDataSet1000.timedate64_1.tv_usec == gMyDataSet1000Copy.timedate64_1.tv_usec) &&
            (memcmp(&gMyDataSet1000.bool8_4, &gMyDataSet1000Copy.bool8_4, sizeof(gMyDataSet1000.bool8_4)) == 0) &&
            (memcmp(&gMyDataSet1000.char8_16, &gMyDataSet1000Copy.char8_16, sizeof(gMyDataSet1000.char8_16)) == 0) &&
            (memcmp(&gMyDataSet1000.utf16_4, &gMyDataSet1000Copy.utf16_4, sizeof(gMyDataSet1000.utf16_4)) == 0) &&
            (memcmp(&gMyDataSet1000.int8_4, &gMyDataSet1000Copy.int8_4, sizeof(gMyDataSet1000.int8_4)) == 0) &&
            (memcmp(&gMyDataSet1000.int16_4, &gMyDataSet1000Copy.int16_4, sizeof(gMyDataSet1000.int16_4)) == 0) &&
            (memcmp(&gMyDataSet1000.int32_4, &gMyDataSet1000Copy.int32_4, sizeof(gMyDataSet1000.int32_4)) == 0) &&
            (memcmp(&gMyDataSet1000.int64_4, &gMyDataSet1000Copy.int64_4, sizeof(gMyDataSet1000.int64_4)) == 0) &&
            (memcmp(&gMyDataSet1000.uint8_4, &gMyDataSet1000Copy.uint8_4, sizeof(gMyDataSet1000.uint8_4)) == 0) &&
            (memcmp(&gMyDataSet1000.uint16_4, &gMyDataSet1000Copy.uint16_4, sizeof(gMyDataSet1000.uint16_4)) == 0) &&
            (memcmp(&gMyDataSet1000.uint32_4, &gMyDataSet1000Copy.uint32_4, sizeof(gMyDataSet1000.uint32_4)) == 0) &&
            (memcmp(&gMyDataSet1000.uint64_4, &gMyDataSet1000Copy.uint64_4, sizeof(gMyDataSet1000.uint64_4)) == 0) &&
            (memcmp(&gMyDataSet1000.float32_4, &gMyDataSet1000Copy.float32_4, sizeof(gMyDataSet1000.float32_4)) == 0) &&
            (memcmp(&gMyDataSet1000.float64_4, &gMyDataSet1000Copy.float64_4, sizeof(gMyDataSet1000.float64_4)) == 0) &&
            (memcmp(&gMyDataSet1000.timedate32_4, &gMyDataSet1000Copy.timedate32_4, sizeof(gMyDataSet1000.timedate32_4)) == 0) &&
            (memcmp(&gMyDataSet1000.timedate48_4, &gMyDataSet1000Copy.timedate48_4, sizeof(gMyDataSet1000.timedate48_4)) == 0) &&
            (memcmp(&gMyDataSet1000.timedate64_4, &gMyDataSet1000Copy.timedate64_4, sizeof(gMyDataSet1000.timedate64_4)) == 0) &&
            (gMyDataSet1000.size_bool8 == gMyDataSet1000Copy.size_bool8) &&
            (memcmp(&gMyDataSet1000.bool8_0, &gMyDataSet1000Copy.bool8_0, sizeof(gMyDataSet1000.bool8_0)) == 0) &&
            (gMyDataSet1000.size_char8 == gMyDataSet1000Copy.size_char8) &&
            (memcmp(&gMyDataSet1000.char8_0, &gMyDataSet1000Copy.char8_0, sizeof(gMyDataSet1000.char8_0)) == 0) &&
            (gMyDataSet1000.size_utf16 == gMyDataSet1000Copy.size_utf16) &&
            (memcmp(&gMyDataSet1000.utf16_0, &gMyDataSet1000Copy.utf16_0, sizeof(gMyDataSet1000.utf16_0)) == 0) &&
            (gMyDataSet1000.size_int8 == gMyDataSet1000Copy.size_int8) &&
            (memcmp(&gMyDataSet1000.int8_0, &gMyDataSet1000Copy.int8_0, sizeof(gMyDataSet1000.int8_0)) == 0) &&
            (gMyDataSet1000.size_int16 == gMyDataSet1000Copy.size_int16) &&
            (memcmp(&gMyDataSet1000.int16_0, &gMyDataSet1000Copy.int16_0, sizeof(gMyDataSet1000.int16_0)) == 0) &&
            (gMyDataSet1000.size_int32 == gMyDataSet1000Copy.size_int32) &&
            (memcmp(&gMyDataSet1000.int32_0, &gMyDataSet1000Copy.int32_0, sizeof(gMyDataSet1000.int32_0)) == 0) &&
            (gMyDataSet1000.size_int64 == gMyDataSet1000Copy.size_int64) &&
            (memcmp(&gMyDataSet1000.int64_0, &gMyDataSet1000Copy.int64_0, sizeof(gMyDataSet1000.int64_0)) == 0) &&
            (gMyDataSet1000.size_uint8 == gMyDataSet1000Copy.size_uint8) &&
            (memcmp(&gMyDataSet1000.uint8_0, &gMyDataSet1000Copy.uint8_0, sizeof(gMyDataSet1000.uint8_0)) == 0) &&
            (gMyDataSet1000.size_uint16 == gMyDataSet1000Copy.size_uint16) &&
            (memcmp(&gMyDataSet1000.uint16_0, &gMyDataSet1000Copy.uint16_0, sizeof(gMyDataSet1000.uint16_0)) == 0) &&
            (gMyDataSet1000.size_uint32 == gMyDataSet1000Copy.size_uint32) &&
            (memcmp(&gMyDataSet1000.uint32_0, &gMyDataSet1000Copy.uint32_0, sizeof(gMyDataSet1000.uint32_0)) == 0) &&
            (gMyDataSet1000.size_uint64 == gMyDataSet1000Copy.size_uint64) &&
            (memcmp(&gMyDataSet1000.uint64_0, &gMyDataSet1000Copy.uint64_0, sizeof(gMyDataSet1000.uint64_0)) == 0) &&
            (gMyDataSet1000.size_float32 == gMyDataSet1000Copy.size_float32) &&
            (memcmp(&gMyDataSet1000.float32_0, &gMyDataSet1000Copy.float32_0, sizeof(gMyDataSet1000.float32_0)) == 0) &&
            (gMyDataSet1000.size_float64 == gMyDataSet1000Copy.size_float64) &&
            (memcmp(&gMyDataSet1000.float64_0, &gMyDataSet1000Copy.float64_0, sizeof(gMyDataSet1000.float64_0)) == 0) &&
            (gMyDataSet1000.size_timedate32 == gMyDataSet1000Copy.size_timedate32) &&
            (memcmp(&gMyDataSet1000.timedate32_0, &gMyDataSet1000Copy.timedate32_0, sizeof(gMyDataSet1000.timedate32_0)) == 0) &&
            (gMyDataSet1000.size_timedate48 == gMyDataSet1000Copy.size_timedate48) &&
            comp_td48 &&
            (gMyDataSet1000.size_timedate64 == gMyDataSet1000Copy.size_timedate64) &&
            comp_td64 &&
            (gMyDataSet1000.ds.level == gMyDataSet1000Copy.ds.level) &&
            (gMyDataSet1000.ds.ds.level == gMyDataSet1000Copy.ds.ds.level) &&
            (gMyDataSet1000.ds.ds.ds.level == gMyDataSet1000Copy.ds.ds.ds.level) &&
            (gMyDataSet1000.ds.ds.ds.ds.level == gMyDataSet1000Copy.ds.ds.ds.ds.level) && 
            ((memcmp(&gMyDataSet1000.ds.ds.ds.ds.string, &gMyDataSet1000Copy.ds.ds.ds.ds.string, sizeof(gMyDataSet1000.ds.ds.ds.ds.string))) == 0))

    {
        printf("Marshalling and Unmarshalling data matched!\n");
    }
    else
    {
        printf("Something's wrong in the state of Marshalling!\n");
        return 1;
    }

    return 0;
}

static int test2()
{
    TRDP_ERR_T  err;
    UINT32      compSize    = 0;
    UINT32      bufSize     = 0;
    UINT32      bufSize2;

    gMyDataSet2003.c = gMyDataSet2002;

    /*  size of dataset in memory */
    printf("sizeof(gMyDataSet2003): %lu\n", (unsigned long) sizeof(gMyDataSet2003));

    bufSize = sizeof(gDstDataBuffer);
    memset(gDstDataBuffer, 0, sizeof(gDstDataBuffer));

    err = tau_marshall(gpRefCon, 2003, (UINT8 *) &gMyDataSet2003, sizeof(gMyDataSet2003), gDstDataBuffer, &bufSize, NULL);

    if (err != TRDP_NO_ERR)
    {
        printf("tau_marshall returns error %d\n", err);
        return 1;
    }

    printf("Marshalled size of dataset for ComId %d is %u\n", 2003, bufSize);

    /*    Compute size of unmarshalled data */
    err = tau_calcDatasetSizeByComId(gpRefCon, 2003, (UINT8 *) &gMyDataSet2003, sizeof(gMyDataSet2003), &compSize, NULL);

    if (err != TRDP_NO_ERR)
    {
        printf("tau_calcDatasetSizeByComId returns error %d\n", err);
        return 1;
    }

    printf("Precomputed size of unmarshalled dataset for ComId %d is %u...\n", 2003, (unsigned int) compSize);

    if (compSize == sizeof(gMyDataSet2003))
    {
        printf("...seems OK!\n");
    }
    else
    {
        printf("...### Precomputed size is wrong (%u != %lu which is sizeof(ds) )!\n", (unsigned int)compSize, (unsigned long)sizeof(gMyDataSet2003));
    }

    bufSize2 = sizeof(gMyDataSet2003Copy);
    memset(&gMyDataSet2003Copy, 0, bufSize2);

    err = tau_unmarshall(gpRefCon, 2003, gDstDataBuffer, bufSize, (UINT8 *) &gMyDataSet2003Copy, &bufSize2, NULL);

    if (err != TRDP_NO_ERR)
    {
        printf("tau_unmarshall returns error %d\n", err);
        return 1;
    }

    if (bufSize2 != sizeof(gMyDataSet2003))
    {
        printf("...### Computed size is wrong (%u != %lu which is sizeof(ds) )!\n", (unsigned int)compSize, (unsigned long) sizeof(gMyDataSet2003));
        return 1;

    }

    if (memcmp(&gMyDataSet2003, &gMyDataSet2003Copy, sizeof(gMyDataSet2003)) != 0)
    {
        printf("Something's wrong in the state of Marshalling!\n");
        return 1;

    }
    else
    {
        printf("Marshalling and Unmarshalling data matched!\n");
    }

    return 0;
}

static int testUnmarshallBoundsCase(const char *name, UINT32 comId, UINT32 srcSize)
{
    static const UINT8 fixedWire[] =
    {
        0x11, 0x22, 0x33, 0x44,
        0x55, 0x66, 0x77, 0x88,
        0x99, 0xAA, 0xBB, 0xCC
    };
    static const UINT8 variableWire[] =
    {
        0x00, 0x00, 0x00, 0x03,
        0x11, 0x22, 0x33, 0x44,
        0x55, 0x66, 0x77, 0x88,
        0x99, 0xAA, 0xBB, 0xCC
    };
    static const UINT32 expectedValues[] = {0x11223344u, 0x55667788u, 0x99AABBCCu};
    const UINT32 sentinel = 0xDEADC0DEu;
    UINT8 source[16];
    UINT32 destination[6];
    UINT32 wordCount = (comId == 3001u) ? 3u : 4u;
    UINT32 requiredSize = wordCount * (UINT32)sizeof(UINT32);
    UINT32 outputSize = requiredSize;
    UINT32 index;
    UINT32 poisonedValue;
    UINT32 lastOffset = requiredSize - 4u;
    int failed = 0;
    TRDP_ERR_T err;

    memset(source, 0xA5, sizeof(source));
    memcpy(source, (comId == 3001u) ? fixedWire : variableWire, srcSize);
    for (index = 0u; index < sizeof(destination) / sizeof(destination[0]); ++index)
    {
        destination[index] = sentinel;
    }

    err = tau_unmarshall(gpRefCon, comId, source, srcSize,
                         (UINT8 *)&destination[1], &outputSize, NULL);

    if (srcSize < requiredSize)
    {
        if (err != TRDP_MARSHALLING_ERR)
        {
            printf("  %s: expected TRDP_MARSHALLING_ERR, got %d\n", name, (int)err);
            failed = 1;
        }
        if (destination[wordCount] != sentinel)
        {
            poisonedValue = ((UINT32)source[lastOffset] << 24u)
                            | ((UINT32)source[lastOffset + 1u] << 16u)
                            | ((UINT32)source[lastOffset + 2u] << 8u)
                            | (UINT32)source[lastOffset + 3u];
            printf("  %s: incomplete element overwritten: 0x%08lx%s\n", name,
                   (unsigned long)destination[wordCount],
                   (destination[wordCount] == poisonedValue)
                       ? " (decoded poison bytes beyond logical srcSize)" : "");
            failed = 1;
        }
    }
    else
    {
        if (err != TRDP_NO_ERR || outputSize != requiredSize)
        {
            printf("  %s: expected success and size %u, got error %d and size %u\n",
                   name, (unsigned int)requiredSize, (int)err, (unsigned int)outputSize);
            failed = 1;
        }
        if (comId == 3002u && destination[1] != 3u)
        {
            printf("  %s: decoded count differs from 3\n", name);
            failed = 1;
        }
        for (index = 0u; index < 3u; ++index)
        {
            if (destination[wordCount - 2u + index] != expectedValues[index])
            {
                printf("  %s: decoded array element %u differs\n", name, (unsigned int)index);
                failed = 1;
            }
        }
    }

    if (destination[0] != sentinel)
    {
        printf("  %s: leading destination canary changed\n", name);
        failed = 1;
    }
    for (index = wordCount + 1u; index < sizeof(destination) / sizeof(destination[0]); ++index)
    {
        if (destination[index] != sentinel)
        {
            printf("  %s: trailing destination canary changed\n", name);
            failed = 1;
        }
    }

    printf("TRDP-01 %s: %s (srcSize=%u, error=%d)\n", name,
           failed ? "FAIL" : "PASS", (unsigned int)srcSize, (int)err);
    return failed;
}

static int testUnmarshallWireWidth(const char *name, UINT32 comId, UINT32 wireWidth, UINT32 nativeWidth)
{
    struct
    {
        UINT64 leadingCanary;
        union
        {
            UINT8 uint8Values[2];
            UINT16 uint16Values[2];
            TIMEDATE48 timedate48Values[2];
            UINT64 uint64Values[2];
        } payload;
        UINT64 trailingCanary;
    } destination;
    UINT8 source[16];
    UINT8 untouched[sizeof(destination.payload)];
    UINT8 canary[sizeof(UINT64)];
    UINT32 srcSize = 2u * wireWidth - 1u;
    UINT32 outputSize = 2u * nativeWidth;
    UINT32 capacity = outputSize;
    int failed = 0;
    int poisonDecoded = 0;
    int canariesIntact;
    TRDP_ERR_T err;

    memset(source, 0xA5, sizeof(source));
    memset(source, 0x11, srcSize);
    memset(&destination, 0xCD, sizeof(destination));
    memset(untouched, 0xCD, sizeof(untouched));
    memset(canary, 0xCD, sizeof(canary));

    err = tau_unmarshall(gpRefCon, comId, source, srcSize,
                         (UINT8 *)&destination.payload, &outputSize, NULL);

    if (err != TRDP_MARSHALLING_ERR)
    {
        printf("  %s: expected TRDP_MARSHALLING_ERR, got %d\n", name, (int)err);
        failed = 1;
    }

    switch (comId)
    {
        case 3003u:
            poisonDecoded = (destination.payload.uint8Values[1] == 0xA5u);
            break;
        case 3004u:
            poisonDecoded = (destination.payload.uint16Values[1] == 0x11A5u);
            break;
        case 3005u:
            poisonDecoded = (destination.payload.timedate48Values[1].sec == 0x11111111u
                             && destination.payload.timedate48Values[1].ticks == 0x11A5u);
            break;
        case 3006u:
            poisonDecoded = (destination.payload.uint64Values[1]
                             == (((UINT64)0x11111111u << 32u) | (UINT64)0x111111A5u));
            break;
        default:
            failed = 1;
            break;
    }

    if (memcmp(((UINT8 *)&destination.payload) + nativeWidth,
               untouched + nativeWidth, nativeWidth) != 0)
    {
        printf("  %s: incomplete element overwritten%s\n", name,
               poisonDecoded ? " (decoded poison byte beyond logical srcSize)" : "");
        failed = 1;
    }

    canariesIntact = (memcmp(&destination.leadingCanary, canary, sizeof(canary)) == 0
                     && memcmp(&destination.trailingCanary, canary, sizeof(canary)) == 0
                     && memcmp(((UINT8 *)&destination.payload) + capacity,
                               untouched + capacity, sizeof(untouched) - capacity) == 0);
    if (!canariesIntact)
    {
        printf("  %s: destination canary changed\n", name);
        failed = 1;
    }

    printf("TRDP-01 %s: %s (srcSize=%u, error=%d, canaries=%s)\n", name,
           failed ? "FAIL" : "PASS", (unsigned int)srcSize, (int)err,
           canariesIntact ? "intact" : "changed");
    return failed;
}

static int testUnmarshallBounds(void)
{
    int failures = 0;

    failures += testUnmarshallBoundsCase("fixed UINT32 array: last element absent", 3001u, 8u);
    failures += testUnmarshallBoundsCase("fixed UINT32 array: one byte short", 3001u, 11u);
    failures += testUnmarshallBoundsCase("fixed UINT32 array: exact size", 3001u, 12u);
    failures += testUnmarshallBoundsCase("variable UINT32 array: only two of three elements", 3002u, 12u);
    failures += testUnmarshallBoundsCase("variable UINT32 array: one byte short", 3002u, 15u);
    failures += testUnmarshallBoundsCase("variable UINT32 array: exact size", 3002u, 16u);

    failures += testUnmarshallWireWidth("fixed UINT8 array: one byte short", 3003u, 1u, (UINT32)sizeof(UINT8));
    failures += testUnmarshallWireWidth("fixed UINT16 array: one byte short", 3004u, 2u, (UINT32)sizeof(UINT16));
    failures += testUnmarshallWireWidth("fixed TIMEDATE48 array: one byte short", 3005u, 6u, (UINT32)sizeof(TIMEDATE48));
    failures += testUnmarshallWireWidth("fixed UINT64 array: one byte short", 3006u, 8u, (UINT32)sizeof(UINT64));

    return failures;
}

static int testDestinationCapacityCase(size_t capacity, UINT32 count, size_t width)
{
    UINT64 required = (UINT64)count * (UINT64)width;
    BOOL8 expected = (BOOL8)(width != 0u && required <= (UINT64)capacity);
    BOOL8 actual = tau_unmarshallHasDestinationSpace(capacity, count, width);

    if (actual != expected)
    {
        printf("TRDP-02 capacity decision FAIL (capacity=%llu, count=%lu, width=%llu)\n",
               (unsigned long long)capacity, (unsigned long)count, (unsigned long long)width);
        return 1;
    }
    return 0;
}

static int testDestinationCapacity(void)
{
    static const UINT32 widths[] = {2u, 4u, 6u, 8u};
    static const size_t capacities[] = {0u, 8u, UINT32_MAX};
    size_t widthIndex;
    size_t countIndex;
    size_t capacityIndex;
    UINT32 cases = 0u;
    int failures = 0;

    for (widthIndex = 0u; widthIndex < sizeof(widths) / sizeof(widths[0]); ++widthIndex)
    {
        UINT32 width = widths[widthIndex];
        UINT32 last = UINT32_MAX / width;
        UINT32 counts[] = {0u, 1u, 2u, last - 1u, last, last + 1u, last + 2u, UINT32_MAX};

        for (countIndex = 0u; countIndex < sizeof(counts) / sizeof(counts[0]); ++countIndex)
        {
            UINT64 required = (UINT64)counts[countIndex] * (UINT64)width;

            for (capacityIndex = 0u; capacityIndex < sizeof(capacities) / sizeof(capacities[0]); ++capacityIndex)
            {
                failures += testDestinationCapacityCase(capacities[capacityIndex], counts[countIndex], width);
                ++cases;
            }
            if (required <= (UINT64)((size_t)-1))
            {
                size_t exact = (size_t)required;

                failures += testDestinationCapacityCase(exact, counts[countIndex], width);
                ++cases;
                if (exact != 0u)
                {
                    failures += testDestinationCapacityCase(exact - 1u, counts[countIndex], width);
                    ++cases;
                }
                if (exact < (size_t)-1)
                {
                    failures += testDestinationCapacityCase(exact + 1u, counts[countIndex], width);
                    ++cases;
                }
            }
        }
    }
    failures += testDestinationCapacityCase(0u, 0u, 0u);
    failures += testDestinationCapacityCase(8u, 0u, 0u);
    failures += testDestinationCapacityCase(0u, 1u, 0u);
    failures += testDestinationCapacityCase(8u, 1u, 0u);
    cases += 4u;
    printf("TRDP-02 shared capacity decision: %s (%u cases)\n",
           failures ? "FAIL" : "PASS", (unsigned int)cases);
    return failures;
}

static size_t testDestinationAlignedOffset(const UINT8 *base, size_t offset, size_t alignment)
{
    size_t remainder = (size_t)(((uintptr_t)base + offset) % alignment);
    return offset + ((remainder == 0u) ? 0u : alignment - remainder);
}

static TRDP_DATASET_T *testCreateDataset(UINT32 id, UINT16 elementCount)
{
    TRDP_DATASET_T *dataset = calloc(1u, sizeof(TRDP_DATASET_T)
                                         + (size_t)elementCount * sizeof(TRDP_DATASET_ELEMENT_T));
    if (dataset == NULL)
    {
        fprintf(stderr, "Unable to allocate test dataset %u\n", (unsigned int)id);
        return NULL;
    }
    dataset->id = id;
    dataset->numElement = elementCount;
    return dataset;
}

static int testDestinationIntegration(const char *name, UINT32 type, UINT32 wireWidth,
                                      UINT32 count, int shortCapacity)
{
    typedef struct { TIMEDATE48 member; } TEST_TIMEDATE48_ALIGNMENT_T;
    typedef struct { TIMEDATE64 member; } TEST_TIMEDATE64_ALIGNMENT_T;
    struct
    {
        UINT64 leadingCanary;
        union
        {
            UINT16 uint16Value;
            UINT32 uint32Value;
            UINT64 uint64Value;
            TIMEDATE48 timedate48Value;
            TIMEDATE64 timedate64Value;
            UINT8 bytes[4u * (sizeof(UINT64) + sizeof(TIMEDATE48) + sizeof(TIMEDATE64))];
        } payload;
        UINT64 trailingCanary;
    } destination;
    TRDP_DATASET_T *dataset = testCreateDataset(4001u, 1u);
    TRDP_DATASET_T *cachedDataset = dataset;
    UINT8 source[16];
    UINT8 expected[sizeof(destination.payload)];
    UINT8 canary[sizeof(UINT64)];
    UINT8 *payload = destination.payload.bytes;
    size_t alignment;
    size_t offset = 0u;
    UINT32 outputSize;
    UINT32 index;
    TRDP_ERR_T err;
    int failed;

    if (dataset == NULL)
    {
        return 1;
    }
    dataset->pElement[0].type = type;
    dataset->pElement[0].size = count;
    memset(&destination, 0xCD, sizeof(destination));
    memset(expected, 0xCD, sizeof(expected));
    memset(canary, 0xCD, sizeof(canary));
    for (index = 0u; index < count * wireWidth; ++index)
    {
        source[index] = (UINT8)((index % wireWidth + 1u) * 0x11u);
    }

    switch (type)
    {
        case TRDP_UINT16: alignment = ALIGNOF(UINT16); break;
        case TRDP_UINT32: alignment = ALIGNOF(UINT32); break;
        case TRDP_TIMEDATE48: alignment = ALIGNOF(TEST_TIMEDATE48_ALIGNMENT_T); break;
        case TRDP_TIMEDATE64: alignment = ALIGNOF(TEST_TIMEDATE64_ALIGNMENT_T); break;
        default: alignment = ALIGNOF(UINT64); break;
    }
    for (index = 0u; index < count; ++index)
    {
        UINT16 value16 = (type == TRDP_UINT16) ? 0x1122u : 0x5566u;
        UINT32 value32 = 0x11223344u;
        UINT64 value64 = ((UINT64)0x11223344u << 32u) | (UINT64)0x55667788u;

        offset = testDestinationAlignedOffset(payload, offset, alignment);
        switch (type)
        {
            case TRDP_UINT16:
                memcpy(expected + offset, &value16, sizeof(value16));
                offset += sizeof(value16);
                break;
            case TRDP_UINT32:
                memcpy(expected + offset, &value32, sizeof(value32));
                offset += sizeof(value32);
                break;
            case TRDP_TIMEDATE48:
                memcpy(expected + offset, &value32, sizeof(value32));
                offset = testDestinationAlignedOffset(payload, offset + sizeof(value32), ALIGNOF(UINT16));
                memcpy(expected + offset, &value16, sizeof(value16));
                offset = testDestinationAlignedOffset(payload, offset + sizeof(value16), alignment);
                break;
            case TRDP_TIMEDATE64:
                memcpy(expected + offset, &value32, sizeof(value32));
                offset = testDestinationAlignedOffset(payload, offset + sizeof(value32), ALIGNOF(UINT32));
                value32 = 0x55667788u;
                memcpy(expected + offset, &value32, sizeof(value32));
                offset += sizeof(value32);
                break;
            default:
                memcpy(expected + offset, &value64, sizeof(value64));
                offset += sizeof(value64);
                break;
        }
    }
    offset = testDestinationAlignedOffset(payload, offset, alignment);
    outputSize = (UINT32)offset;
    if (outputSize < count * wireWidth)
    {
        outputSize = count * wireWidth;
    }
    if (shortCapacity)
    {
        outputSize = count * wireWidth - 1u;
        memset(expected, 0xCD, sizeof(expected));
    }

    err = tau_unmarshall(gpRefCon, dataset->id, source, count * wireWidth,
                         payload, &outputSize, &cachedDataset);
    failed = (err != (shortCapacity ? TRDP_PARAM_ERR : TRDP_NO_ERR)
              || outputSize != (shortCapacity ? 0u : (UINT32)offset)
              || memcmp(payload, expected, sizeof(expected)) != 0
              || memcmp(&destination.leadingCanary, canary, sizeof(canary)) != 0
              || memcmp(&destination.trailingCanary, canary, sizeof(canary)) != 0);
    printf("TRDP-02 %s (%u elements, %s): %s (error=%d, output=%u)\n",
           name, (unsigned int)count, shortCapacity ? "nominal capacity short" : "native capacity sufficient",
           failed ? "FAIL" : "PASS", (int)err, (unsigned int)outputSize);
    free(dataset);
    return failed;
}

static int testUnmarshallDestinationCapacity(void)
{
    static const struct
    {
        const char *name;
        UINT32 type;
        UINT32 width;
    } paths[] =
    {
        {"UINT16 destination", TRDP_UINT16, 2u},
        {"UINT32 destination", TRDP_UINT32, 4u},
        {"TIMEDATE48 destination", TRDP_TIMEDATE48, 6u},
        {"TIMEDATE64 destination", TRDP_TIMEDATE64, 8u},
        {"scalar UINT64 destination", TRDP_UINT64, 8u}
    };
    size_t pathIndex;
    UINT32 count;
    int failures = testDestinationCapacity();

    for (pathIndex = 0u; pathIndex < sizeof(paths) / sizeof(paths[0]); ++pathIndex)
    {
        for (count = 1u; count <= 2u; ++count)
        {
            failures += testDestinationIntegration(paths[pathIndex].name, paths[pathIndex].type,
                                                   paths[pathIndex].width, count, 1);
            failures += testDestinationIntegration(paths[pathIndex].name, paths[pathIndex].type,
                                                   paths[pathIndex].width, count, 0);
        }
    }
    return failures;
}

static size_t testHardeningAlignment(UINT32 type)
{
    typedef struct { TIMEDATE48 member; } TEST_HARDENING_TIMEDATE48_T;
    typedef struct { TIMEDATE64 member; } TEST_HARDENING_TIMEDATE64_T;

    switch (type)
    {
        case TRDP_UINT16: return ALIGNOF(UINT16);
        case TRDP_UINT32: return ALIGNOF(UINT32);
        case TRDP_TIMEDATE48: return ALIGNOF(TEST_HARDENING_TIMEDATE48_T);
        case TRDP_TIMEDATE64: return ALIGNOF(TEST_HARDENING_TIMEDATE64_T);
        default: return ALIGNOF(UINT64);
    }
}

static size_t testHardeningEndpoint(const UINT8 *base, size_t start, UINT32 type,
                                   UINT32 count, int prefix, int suffix)
{
    size_t alignment = testHardeningAlignment(type);
    size_t offset = testDestinationAlignedOffset(base, start, alignment);
    UINT32 index;

    if (prefix)
    {
        ++offset;
    }
    for (index = 0u; index < count; ++index)
    {
        offset = testDestinationAlignedOffset(base, offset, alignment);
        switch (type)
        {
            case TRDP_UINT16:
                offset += sizeof(UINT16);
                break;
            case TRDP_UINT32:
                offset += sizeof(UINT32);
                break;
            case TRDP_TIMEDATE48:
                offset = testDestinationAlignedOffset(base, offset + sizeof(UINT32), ALIGNOF(UINT16));
                offset = testDestinationAlignedOffset(base, offset + sizeof(UINT16), alignment);
                break;
            case TRDP_TIMEDATE64:
                offset = testDestinationAlignedOffset(base, offset + sizeof(UINT32), ALIGNOF(UINT32));
                offset += sizeof(UINT32);
                break;
            default:
#ifdef B_ENDIAN
                offset += sizeof(UINT64);
#else
                offset += 8u;
#endif
                break;
        }
    }
    if (suffix)
    {
        ++offset;
    }
    return testDestinationAlignedOffset(base, offset, alignment);
}

typedef struct
{
    UINT32 scenarioFailures[3];
    UINT32 outsideWrites;
    UINT32 rejectedOverruns;
    UINT32 unexpectedFailures;
} TEST_HARDENING_REPORT_T;

static int testHardeningPath(const char *name, UINT32 type, UINT32 wireWidth,
                            UINT32 count, int prefix, int suffix, UINT32 *pCases,
                            TEST_HARDENING_REPORT_T *pReport)
{
    struct
    {
        UINT64 leadingCanary[2];
        union
        {
            UINT16 uint16Value;
            UINT32 uint32Value;
            UINT64 uint64Value;
            TIMEDATE48 timedate48Value;
            TIMEDATE64 timedate64Value;
            UINT8 bytes[8u * (sizeof(UINT64) + sizeof(TIMEDATE48) + sizeof(TIMEDATE64))];
        } payload;
        UINT64 trailingCanary[2];
    } destination;
    TRDP_DATASET_T *dataset = testCreateDataset(5001u, 3u);
    TRDP_DATASET_T *cachedDataset = dataset;
    UINT8 source[32];
    UINT8 canary[sizeof(destination.leadingCanary)];
    size_t alignment = testHardeningAlignment(type);
    size_t start;
    UINT32 wireSize = (UINT32)prefix + count * wireWidth + (UINT32)suffix;
    int failures = 0;

    if (dataset == NULL)
    {
        ++pReport->unexpectedFailures;
        return 1;
    }
    for (start = 0u; start < 3u; ++start)
    {
        dataset->pElement[start].type = TRDP_UINT8;
        dataset->pElement[start].size = 1u;
    }
    dataset->numElement = (UINT16)(1u + (UINT32)prefix + (UINT32)suffix);
    dataset->pElement[prefix ? 1u : 0u].type = type;
    dataset->pElement[prefix ? 1u : 0u].size = count;
    memset(source, 0x11, sizeof(source));
    memset(canary, 0xCD, sizeof(canary));

    for (start = 0u; start < alignment; ++start)
    {
        size_t endpoint = testHardeningEndpoint(destination.payload.bytes, start, type, count, prefix, suffix);
        size_t required = endpoint - start;
        size_t capacity;

        if (endpoint > sizeof(destination.payload) || wireSize > sizeof(source))
        {
            ++pReport->unexpectedFailures;
            printf("Unmarshall destination hardening %s: physical test buffer too small\n", name);
            free(dataset);
            return failures + 1;
        }
        for (capacity = 1u; capacity <= required; ++capacity)
        {
            UINT32 outputSize = (UINT32)capacity;
            TRDP_ERR_T expectedError = (capacity < required) ? TRDP_PARAM_ERR : TRDP_NO_ERR;
            TRDP_ERR_T err;
            size_t index;
            size_t firstOutsideWrite = sizeof(destination.payload);
            int canariesIntact;
            int failed;

            memset(&destination, 0xCD, sizeof(destination));
            err = tau_unmarshall(gpRefCon, dataset->id, source, wireSize,
                                 destination.payload.bytes + start, &outputSize, &cachedDataset);
            for (index = start + capacity; index < sizeof(destination.payload); ++index)
            {
                if (destination.payload.bytes[index] != 0xCDu)
                {
                    firstOutsideWrite = index;
                    break;
                }
            }
            canariesIntact = (memcmp(destination.leadingCanary, canary, sizeof(canary)) == 0
                              && memcmp(destination.trailingCanary, canary, sizeof(canary)) == 0);
            for (index = 0u; index < start; ++index)
            {
                if (destination.payload.bytes[index] != 0xCDu)
                {
                    canariesIntact = 0;
                }
            }
            failed = (err != expectedError || !canariesIntact
                      || firstOutsideWrite != sizeof(destination.payload)
                      || outputSize > capacity
                      || (capacity == required && outputSize != required));
            ++*pCases;
            if (failed)
            {
                ++failures;
                ++pReport->scenarioFailures[prefix ? 1u : (suffix ? 2u : 0u)];
                if (firstOutsideWrite != sizeof(destination.payload))
                {
                    ++pReport->outsideWrites;
                }
                if (err == TRDP_PARAM_ERR && outputSize > capacity)
                {
                    ++pReport->rejectedOverruns;
                }
                if (capacity < required && canariesIntact
                    && ((err == TRDP_NO_ERR && outputSize == required)
                        || (suffix && err == TRDP_PARAM_ERR
                            && outputSize == testHardeningEndpoint(destination.payload.bytes, start,
                                                                  type, count, prefix, 0) - start)))
                {
                    continue;
                }
                ++pReport->unexpectedFailures;
                printf("Unmarshall destination hardening %s UNEXPECTED FAIL (count=%u, prefix=%d, suffix=%d, start=%llu, "
                       "capacity=%llu, wire=%u, native=%llu, expected=%d, error=%d, output=%u, "
                       "outside=%s, canaries=%s)\n",
                       name, (unsigned int)count, prefix, suffix, (unsigned long long)start,
                       (unsigned long long)capacity, (unsigned int)wireSize, (unsigned long long)required,
                       (int)expectedError, (int)err, (unsigned int)outputSize,
                       firstOutsideWrite == sizeof(destination.payload) ? "untouched" : "MODIFIED",
                       canariesIntact ? "intact" : "MODIFIED");
            }
        }
    }
    free(dataset);
    return failures;
}

static int testUnmarshallDestinationHardening(void)
{
    static const struct
    {
        const char *name;
        UINT32 type;
        UINT32 width;
    } paths[] =
    {
        {"UINT16", TRDP_UINT16, 2u},
        {"UINT32", TRDP_UINT32, 4u},
        {"TIMEDATE48", TRDP_TIMEDATE48, 6u},
        {"TIMEDATE64", TRDP_TIMEDATE64, 8u},
        {"scalar UINT64", TRDP_UINT64, 8u}
    };
    size_t pathIndex;
    UINT32 count;
    UINT32 cases = 0u;
    int failures = 0;

    for (pathIndex = 0u; pathIndex < sizeof(paths) / sizeof(paths[0]); ++pathIndex)
    {
        TEST_HARDENING_REPORT_T report = {{0u, 0u, 0u}, 0u, 0u, 0u};

        for (count = 1u; count <= 2u; ++count)
        {
            failures += testHardeningPath(paths[pathIndex].name, paths[pathIndex].type,
                                         paths[pathIndex].width, count, 0, 0, &cases, &report);
            failures += testHardeningPath(paths[pathIndex].name, paths[pathIndex].type,
                                         paths[pathIndex].width, count, 1, 0, &cases, &report);
            failures += testHardeningPath(paths[pathIndex].name, paths[pathIndex].type,
                                         paths[pathIndex].width, count, 0, 1, &cases, &report);
        }
        printf("Unmarshall destination hardening %s: "
               "array native/entry alignment=%u, member alignment=%u, final padding/native storage=%u "
               "(logical writes=%u, rejected output overruns=%u, unexpected=%u)\n",
               paths[pathIndex].name, (unsigned int)report.scenarioFailures[0],
               (unsigned int)report.scenarioFailures[1], (unsigned int)report.scenarioFailures[2],
               (unsigned int)report.outsideWrites, (unsigned int)report.rejectedOverruns,
               (unsigned int)report.unexpectedFailures);
    }
    printf("Unmarshall destination hardening: %s (%u cases, %d failures)\n",
           failures ? "FAIL" : "PASS", (unsigned int)cases, failures);
    return failures;
}

static int testUnmarshallPreflightArithmetic(void)
{
    static const struct
    {
        uintptr_t start;
        uintptr_t end;
        BOOL8 valid;
        size_t span;
    } spans[] =
    {
        {0u, 0u, TRUE, 0u},
        {16u, 32u, TRUE, 16u},
        {32u, 16u, FALSE, 0u},
        {48u, 32u, FALSE, 0u},
        {UINTPTR_MAX, UINTPTR_MAX, TRUE, 0u},
        {UINTPTR_MAX - 1u, UINTPTR_MAX, TRUE, 1u},
        {UINTPTR_MAX, 0u, FALSE, 0u},
        {0u, UINTPTR_MAX, (BOOL8)(UINTPTR_MAX <= (size_t)-1), (size_t)UINTPTR_MAX}
    };
    static const struct
    {
        size_t capacity;
        size_t offset;
        UINT32 count;
        size_t width;
        BOOL8 valid;
        size_t result;
    } reservations[] =
    {
        {16u, 17u, 0u, 1u, FALSE, 17u},
        {16u, (size_t)-1, 1u, 1u, FALSE, (size_t)-1},
        {16u, 16u, 0u, 1u, TRUE, 16u},
        {16u, 16u, 1u, 1u, FALSE, 16u},
        {16u, 12u, 1u, 4u, TRUE, 16u},
        {16u, 12u, 2u, 4u, FALSE, 12u},
        {16u, 0u, 0u, 0u, FALSE, 0u},
        {(size_t)-1, (size_t)-1, 0u, 1u, TRUE, (size_t)-1},
        {(size_t)-1, (size_t)-1, 1u, 1u, FALSE, (size_t)-1},
        {(size_t)-1, (size_t)-2, 1u, 1u, TRUE, (size_t)-1},
        {16u, 0u, UINT32_MAX, 8u, FALSE, 0u}
    };
    static const struct
    {
        uintptr_t base;
        size_t capacity;
        size_t offset;
        size_t alignment;
        BOOL8 valid;
        size_t result;
    } alignments[] =
    {
        {0u, 0u, 0u, 0u, FALSE, 0u},
        {0u, 16u, 17u, 4u, FALSE, 17u},
        {0u, 16u, (size_t)-1, 4u, FALSE, (size_t)-1},
        {UINTPTR_MAX, 1u, 1u, 1u, FALSE, 1u},
        {UINTPTR_MAX - 3u, 3u, 3u, 1u, TRUE, 3u},
        {UINTPTR_MAX - 3u, 4u, 4u, 1u, FALSE, 4u},
        {UINTPTR_MAX, 1u, 0u, 2u, FALSE, 0u},
        {UINTPTR_MAX - 1u, 1u, 0u, 2u, TRUE, 0u},
        {1u, 2u, 0u, 4u, FALSE, 0u},
        {1u, 3u, 0u, 4u, TRUE, 3u},
        {0u, 4u, 4u, 4u, TRUE, 4u},
        {1u, 4u, 4u, 4u, FALSE, 4u},
        {0u, 8u, 1u, 3u, TRUE, 3u}
    };
    size_t caseIndex;
    UINT32 cases = 0u;
    int failures = 0;

    for (caseIndex = 0u; caseIndex < sizeof(spans) / sizeof(spans[0]); ++caseIndex)
    {
        size_t span = 123u;
        BOOL8 valid = tau_unmarshallAddressSpan(spans[caseIndex].start, spans[caseIndex].end, &span);

        ++cases;
        if (valid != spans[caseIndex].valid || span != (spans[caseIndex].valid ? spans[caseIndex].span : 123u))
        {
            ++failures;
            printf("Unmarshall preflight arithmetic: address span case %u FAIL\n", (unsigned int)caseIndex);
        }
    }
    for (caseIndex = 0u; caseIndex < sizeof(reservations) / sizeof(reservations[0]); ++caseIndex)
    {
        size_t offset = reservations[caseIndex].offset;
        BOOL8 valid = tau_unmarshallReserveDestination(reservations[caseIndex].capacity, &offset,
                                                       reservations[caseIndex].count, reservations[caseIndex].width);

        ++cases;
        if (valid != reservations[caseIndex].valid || offset != reservations[caseIndex].result)
        {
            ++failures;
            printf("Unmarshall preflight arithmetic: reservation case %u FAIL\n", (unsigned int)caseIndex);
        }
    }
    for (caseIndex = 0u; caseIndex < sizeof(alignments) / sizeof(alignments[0]); ++caseIndex)
    {
        size_t offset = alignments[caseIndex].offset;
        BOOL8 valid = tau_unmarshallAlignDestination(alignments[caseIndex].base, alignments[caseIndex].capacity,
                                                     &offset, alignments[caseIndex].alignment);

        ++cases;
        if (valid != alignments[caseIndex].valid || offset != alignments[caseIndex].result)
        {
            ++failures;
            printf("Unmarshall preflight arithmetic: alignment case %u FAIL\n", (unsigned int)caseIndex);
        }
    }
    printf("Unmarshall preflight arithmetic: %s (%u cases, %d failures)\n",
           failures ? "FAIL" : "PASS", (unsigned int)cases, failures);
    return failures;
}

static int testUnmarshallIncompleteSourceCase(const char *name, int nested, UINT32 sourceSize)
{
    static const UINT8 source[] =
    {
        0x11, 0x22, 0x33, 0x44,
        0x55, 0x66, 0x77, 0x88,
        0x01, 0x23, 0x45, 0x67
    };
    static const UINT32 decoded[] = {0x11223344u, 0x55667788u, 0x01234567u};
    const UINT32 sentinel = 0xDEADC0DEu;
    TRDP_DATASET_T *child = testCreateDataset(6002u, 1u);
    TRDP_DATASET_T *parent = testCreateDataset(6001u, 2u);
    TRDP_DATASET_T *cachedDataset = parent;
    UINT32 destination[5];
    UINT32 outputSize = 3u * (UINT32)sizeof(UINT32);
    UINT32 expectedCount = (sourceSize == sizeof(source)) ? 3u : ((sourceSize >= 4u) ? 1u : 0u);
    TRDP_ERR_T expectedError = (sourceSize == sizeof(source)) ? TRDP_NO_ERR : TRDP_MARSHALLING_ERR;
    TRDP_ERR_T err;
    UINT32 index;
    int failed;

    if (child == NULL || parent == NULL)
    {
        free(child);
        free(parent);
        return 1;
    }
    child->pElement[0].type = TRDP_UINT32;
    child->pElement[0].size = 2u;
    parent->pElement[0].type = TRDP_UINT32;
    parent->pElement[0].size = 1u;
    parent->pElement[1].type = TRDP_UINT32;
    parent->pElement[1].size = 2u;
    if (nested)
    {
        parent->pElement[1].type = child->id;
        parent->pElement[1].size = 1u;
        parent->pElement[1].pCachedDS = child;
    }
    for (index = 0u; index < sizeof(destination) / sizeof(destination[0]); ++index)
    {
        destination[index] = sentinel;
    }
    err = tau_unmarshall(gpRefCon, parent->id, (UINT8 *)source, sourceSize,
                         (UINT8 *)&destination[1], &outputSize, &cachedDataset);
    failed = (err != expectedError || outputSize != expectedCount * sizeof(UINT32)
              || destination[0] != sentinel || destination[4] != sentinel);
    for (index = 0u; index < 3u; ++index)
    {
        UINT32 expectedValue = (index < expectedCount) ? decoded[index] : sentinel;
        if (destination[index + 1u] != expectedValue)
        {
            failed = 1;
        }
    }
    printf("Unmarshall incomplete-source behavior %s: %s (error=%d, output=%u)\n",
           name, failed ? "FAIL" : "PASS", (int)err, (unsigned int)outputSize);
    free(child);
    free(parent);
    return failed;
}

static int testUnmarshallIncompleteSource(void)
{
    int failures = 0;

    failures += testUnmarshallIncompleteSourceCase("top-level first primitive incomplete", 0, 3u);
    failures += testUnmarshallIncompleteSourceCase("top-level later primitive incomplete", 0, 11u);
    failures += testUnmarshallIncompleteSourceCase("nested primitive incomplete", 1, 11u);
    failures += testUnmarshallIncompleteSourceCase("top-level exact source boundary", 0, 12u);
    failures += testUnmarshallIncompleteSourceCase("nested exact source boundary", 1, 12u);
    return failures;
}

static int testCalcDatasetSizeSourceBoundaryCase(const char *name,
                                                 UINT32 identifier,
                                                 int byComId,
                                                 UINT32 srcSize,
                                                 TRDP_ERR_T expectedError,
                                                 UINT32 expectedSize)
{
    static const UINT8 fixedWire[] =
    {
        0x11, 0x22, 0x33, 0x44,
        0x55, 0x66, 0x77, 0x88,
        0x99, 0xAA, 0xBB, 0xCC
    };
    static const UINT8 variableWire[] =
    {
        0x00, 0x00, 0x00, 0x03,
        0x11, 0x22, 0x33, 0x44,
        0x55, 0x66, 0x77, 0x88,
        0x99, 0xAA, 0xBB, 0xCC
    };
    UINT8 source[20];
    const UINT8 *pWire = (identifier == 3001u || identifier == 3007u)
                             ? fixedWire : variableWire;
    UINT32 outputSize = 0u;
    TRDP_ERR_T err;

    memset(source, 0xA5, sizeof(source));
    memcpy(source, pWire, (identifier == 3001u) ? sizeof(fixedWire) : sizeof(variableWire));

    if (byComId)
    {
        err = tau_calcDatasetSizeByComId(gpRefCon, identifier, source, srcSize, &outputSize, NULL);
    }
    else
    {
        err = tau_calcDatasetSize(gpRefCon, identifier, source, srcSize, &outputSize, NULL);
    }

    if (err != expectedError || (err == TRDP_NO_ERR && outputSize != expectedSize))
    {
        printf("  %s: expected error %d and size %u, got error %d and size %u\n",
               name, (int)expectedError, (unsigned int)expectedSize, (int)err,
               (unsigned int)outputSize);
        return 1;
    }
    return 0;
}

static int testCalcDatasetSizePoisonCase(const char *name, UINT32 identifier, int byComId)
{
    UINT8 zeroPoison[8];
    UINT8 variedPoison[8];
    UINT32 zeroSize = 0u;
    UINT32 variedSize = 0u;
    TRDP_ERR_T zeroErr;
    TRDP_ERR_T variedErr;

    memset(zeroPoison, 0, sizeof(zeroPoison));
    memset(variedPoison, 0, sizeof(variedPoison));
    variedPoison[4] = 0x01u;

    if (byComId)
    {
        zeroErr = tau_calcDatasetSizeByComId(gpRefCon, identifier, zeroPoison, 2u, &zeroSize, NULL);
        variedErr = tau_calcDatasetSizeByComId(gpRefCon, identifier, variedPoison, 2u, &variedSize, NULL);
    }
    else
    {
        zeroErr = tau_calcDatasetSize(gpRefCon, identifier, zeroPoison, 2u, &zeroSize, NULL);
        variedErr = tau_calcDatasetSize(gpRefCon, identifier, variedPoison, 2u, &variedSize, NULL);
    }

    if (zeroErr != variedErr || zeroSize != variedSize)
    {
        printf("  %s: bytes beyond srcSize changed result (error %d / size %u vs error %d / size %u)\n",
               name, (int)zeroErr, (unsigned int)zeroSize, (int)variedErr,
               (unsigned int)variedSize);
        return 1;
    }
    return 0;
}

static int testCalcDatasetSizeSourceBoundary(void)
{
    int failures = 0;

    failures += testCalcDatasetSizeSourceBoundaryCase("fixed UINT32 array: one byte short",
                                                       3001u, 0, 11u, TRDP_MARSHALLING_ERR, 0u);
    failures += testCalcDatasetSizeSourceBoundaryCase("variable UINT32 array: one byte short",
                                                       3002u, 1, 15u, TRDP_MARSHALLING_ERR, 0u);
    failures += testCalcDatasetSizeSourceBoundaryCase("fixed UINT32 array: exact source size",
                                                       3001u, 0, 12u, TRDP_NO_ERR, 12u);
    failures += testCalcDatasetSizeSourceBoundaryCase("variable UINT32 array: exact source size",
                                                       3002u, 1, 16u, TRDP_NO_ERR, 16u);
    failures += testCalcDatasetSizePoisonCase("fixed-size element reads past logical source",
                                               3007u, 0);
    failures += testCalcDatasetSizePoisonCase("variable-size element reads past logical source",
                                               3008u, 1);

    printf("  size_unmarshall source-boundary tests: %s (%d failures)\n",
           failures ? "FAIL" : "PASS", failures);
    return failures;
}

static FILE* pLogFile = NULL;

static void printLog(
    void* pRefCon,
    VOS_LOG_T   category,
    const CHAR8* pTime,       // timestamp string "yyyymmdd-hh:mm:ss.�s"
    const CHAR8* pFile,
    UINT16      line,
    const CHAR8* pMsgStr)
{
    static const char* cat[] = { "ERR", "WAR", "INF", "DBG", "USR" };

//    if ((category != VOS_LOG_INFO) && (category != VOS_LOG_DBG))
    {
        printf("%s%s %16s@%-4d: %s\n",
            pTime,
            cat[category],
            (strrchr(pFile, '/') == NULL) ? strrchr(pFile, '\\') + 1 : strrchr(pFile, '/') + 1,
            (int)line,
            pMsgStr);
    }

    if (pLogFile != NULL)
    {
        fprintf(pLogFile, "%s%s %s@%d: %s", pTime, cat[category], pFile, (int)line, pMsgStr);
        fflush(pLogFile);
    }
}

/******/
int main(int argc, char* argv[])
{
    TRDP_ERR_T  err;
    int failures;
    static TRDP_MEM_CONFIG_T  memcfg = { NULL, RESERVED_MEMORY, PREALLOCATE };

    printf("%s: Version %s\t(%s - %s)\n%s\n", argv[0], APP_VERSION, __DATE__, __TIME__, APP_USE);

    err = tlc_init(printLog, NULL, &memcfg);
    if (err != TRDP_NO_ERR)
    {
        printf("tlc_init returns error %d\n", (int)err);
        return 1;
    }

    err = tau_initMarshall((void *)&gpRefCon, sizeof(gComIdMap)/sizeof(TRDP_COMID_DSID_MAP_T), gComIdMap,
                           sizeof(gDataSets)/sizeof(gDataSets[0]), gDataSets);

    if (err == TRDP_NO_ERR)
    {
        failures = test1();
        failures += testUnmarshallBounds();
        failures += testUnmarshallDestinationCapacity();
        failures += testUnmarshallDestinationHardening();
        failures += testUnmarshallPreflightArithmetic();
        failures += testUnmarshallIncompleteSource();
        failures += testCalcDatasetSizeSourceBoundary();
        //return test2();
        return (failures != 0) ? 1 : 0;
    }
    return 1;
}
