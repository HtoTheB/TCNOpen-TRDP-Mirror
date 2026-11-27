/**********************************************************************************************************************/
/**
 * @file            test_xmlLabelLength.c
 *
 * @brief           Regression test for the TRDP_LABEL_T length handling in the XML reader (ticket #474)
 *
 *                  TRDP_LABEL_T is 16 bytes including the terminating '\0'. Labels read from the XML configuration
 *                  that are longer than 15 characters must be truncated to 15 characters and always be terminated.
 *
 *                  Exit code: 0 = all checks passed, 1 = at least one check failed.
 *
 * @details         Tests (in-memory XML, no files needed), one XML document per case:
 *                  - empty, short, exactly 15 characters, and 16/20 characters (truncated to 15 plus NUL)
 *                  - host-name, leader-name and type via tau_readXmlInterfaceConfig
 *                  - interface name of a bus-interface element via tau_readXmlDeviceConfig
 *
 *                  Each label is checked separately for termination (NUL inside the field), stored length and
 *                  content. Only memchr() and memcmp() bounded by the field size are used, and label text is never
 *                  printed. The process configuration is wrapped together with a canary; the canary detects writes
 *                  beyond the enclosing structure. It cannot detect a one-byte overwrite from one internal field into
 *                  the next field when that field is written later (for example hostName into leaderName). The
 *                  interface element is allocated by the library, so it has no canary.
 *
 *                  RED check (manual): revert the seven label copies in tau_xml.c to TRDP_MAX_LABEL_LEN and run the test.
 *
 * @note            Project: TCNOpen TRDP prototype stack
 *
 * @remarks         This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
 *                  If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *                  Copyright Alstom SA or its subsidiaries and others, 2013-2026. All rights reserved.
 * 
 * $Id: test_xmlLabelLength.c 2458 2024-07-11 08:04:08Z b-scherer $
 * 
 */

/***********************************************************************************************************************
 * INCLUDES
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "trdp_types.h"
#include "tau_xml.h"
#include "iec61375-2-3.h"

/***********************************************************************************************************************
 * DEFINES
 */
/* Canary pattern and length, placed directly behind the process configuration structure */
#define CANARY_BYTE     0xA5u
#define CANARY_LEN      8u

/* Compile-time check: the field size used by the test must equal the TRDP_LABEL_T size */
typedef char labelSizeCheck[(sizeof(TRDP_LABEL_T) == TRDP_MAX_LABEL_LEN) ? 1 : -1];

typedef struct
{
    const char  *pName;         /* case name, printed in reports */
    const char  *pValue;        /* source value written to every label of the XML document */
    size_t      expectLen;      /* expected stored length, excluding the terminating NUL */
} LABEL_CASE_T;

/* Empty, short, exact length and over-length sources. Expected content is the first expectLen bytes of pValue. */
static const LABEL_CASE_T gCases[] =
{
    { "empty",               "",                      0 },
    { "short",               "ABC",                   3 },
    { "exact-15",            "ABCDEFGHIJKLMNO",       TRDP_MAX_LABEL_LEN - 1 },
    { "exact-16-truncated",  "ABCDEFGHIJKLMNOP",      TRDP_MAX_LABEL_LEN - 1 },
    { "long-20-truncated",   "ABCDEFGHIJKLMNOPQRST",  TRDP_MAX_LABEL_LEN - 1 }
};

/* Process configuration with a canary directly behind it */
typedef struct
{
    TRDP_PROCESS_CONFIG_T   cfg;
    UINT8                   canary[CANARY_LEN];
} GUARDED_PROCESS_CONFIG_T;

static int gFailures = 0;
static char gXmlBuffer[1024];

/***********************************************************************************************************************
 * LOCAL FUNCTIONS
 */

/**********************************************************************************************************************/
/** Build the XML document for one case. All four labels get the case value.
 *  @retval     length of the document, or 0 if it did not fit into the buffer
 */
static size_t buildXml (
    char        *pBuf,
    size_t      bufSize,
    const char  *pValue)
{
    int n = snprintf(pBuf, bufSize,
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
        "<device xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" "
        "xsi:noNamespaceSchemaLocation=\"trdp-config.xsd\" "
        "host-name=\"%s\" leader-name=\"%s\" type=\"%s\">"
        "<device-configuration memory-size=\"65535\">"
        "<mem-block-list>"
        "<mem-block size=\"32\" preallocate=\"512\" />"
        "</mem-block-list>"
        "</device-configuration>"
        "<bus-interface-list>"
        "<bus-interface network-id=\"1\" name=\"%s\" host-ip=\"10.0.1.30\">"
        "<trdp-process blocking=\"no\" cycle-time=\"100000\" priority=\"80\" traffic-shaping=\"on\" />"
        "<pd-com-parameter marshall=\"on\" port=\"17224\" qos=\"5\" ttl=\"64\" timeout-value=\"1000000\" "
        "validity-behavior=\"zero\" />"
        "<md-com-parameter udp-port=\"17225\" tcp-port=\"17225\" confirm-timeout=\"1000000\" "
        "connect-timeout=\"60000000\" reply-timeout=\"5000000\" marshall=\"off\" protocol=\"UDP\" "
        "qos=\"3\" retries=\"2\" ttl=\"64\" />"
        "</bus-interface>"
        "</bus-interface-list>"
        "</device>",
        pValue, pValue, pValue, pValue);

    if (n < 0 || (size_t)n >= bufSize)
    {
        return 0;
    }
    return (size_t)n;
}

/**********************************************************************************************************************/
/** Check one stored label in three separate parts: termination, stored length and content.
 *  Only memchr() and memcmp() limited to the field size are used. The label text is never printed.
 */
static void checkLabel (
    const char  *pCase,
    const char  *pField,
    const char  *pLabel,
    size_t      fieldSize,
    const char  *pValue,
    size_t      expectLen)
{
    const char  *pNul;
    int         bad = 0;

    if (fieldSize != sizeof(TRDP_LABEL_T))
    {
        printf("FAIL %s %s: field size %u, expected %u\n", pCase, pField,
               (unsigned)fieldSize, (unsigned)sizeof(TRDP_LABEL_T));
        gFailures++;
        return;
    }

    /* 1. termination: a NUL must exist inside the field */
    pNul = (const char *)memchr(pLabel, '\0', fieldSize);
    if (pNul == NULL)
    {
        printf("FAIL %s %s: termination - no NUL inside the field\n", pCase, pField);
        gFailures++;
        return;
    }

    /* 2. stored length: distance from the field start to the first NUL */
    if ((size_t)(pNul - pLabel) != expectLen)
    {
        printf("FAIL %s %s: stored length %u, expected %u\n", pCase, pField,
               (unsigned)(pNul - pLabel), (unsigned)expectLen);
        bad = 1;
    }

    /* 3. content: the first expectLen bytes must equal the truncated source (expectLen < fieldSize) */
    if (memcmp(pLabel, pValue, expectLen) != 0)
    {
        printf("FAIL %s %s: content does not match the truncated source\n", pCase, pField);
        bad = 1;
    }

    if (bad)
    {
        gFailures++;
    }
    else
    {
        printf("PASS %s %s\n", pCase, pField);
    }
}

/**********************************************************************************************************************/
/** Check that the canary behind the enclosing structure is unchanged after a call.
 *  Reports the stage (which call ran) and the index of the first changed byte.
 */
static void checkCanary (
    const char  *pCase,
    const char  *pStage,
    const UINT8 *pCanary)
{
    size_t i;

    for (i = 0; i < CANARY_LEN; i++)
    {
        if (pCanary[i] != CANARY_BYTE)
        {
            printf("FAIL %s boundary after %s: canary byte %u changed\n", pCase, pStage, (unsigned)i);
            gFailures++;
            return;
        }
    }
}

/**********************************************************************************************************************/
/** Run all parser calls for one case and check every label and the canary.
 */
static void runCase (
    const LABEL_CASE_T *pCase)
{
    TRDP_XML_DOC_HANDLE_T       docHandle;
    GUARDED_PROCESS_CONFIG_T    guarded;
    TRDP_PD_CONFIG_T            pdConfig;
    TRDP_MD_CONFIG_T            mdConfig;
    TRDP_MEM_CONFIG_T           memConfig;
    TRDP_DBG_CONFIG_T           dbgConfig;
    TRDP_EXCHG_PAR_T            *pExchgPar = NULL;
    TRDP_IF_CONFIG_T            *pIfConfig = NULL;
    UINT32                      numExchgPar = 0;
    UINT32                      numIfConfig = 0;
    size_t                      docLen;
    TRDP_ERR_T                  err;

    docLen = buildXml(gXmlBuffer, sizeof(gXmlBuffer), pCase->pValue);
    if (docLen == 0)
    {
        printf("FAIL %s: XML document does not fit into the buffer\n", pCase->pName);
        gFailures++;
        return;
    }

    /* Pre-fill with a non-zero pattern so that a label the parser did not write fails the termination check */
    memset(&guarded.cfg, 0x5A, sizeof(guarded.cfg));
    memset(guarded.canary, CANARY_BYTE, sizeof(guarded.canary));
    memset(&pdConfig, 0, sizeof(pdConfig));
    memset(&mdConfig, 0, sizeof(mdConfig));
    memset(&memConfig, 0, sizeof(memConfig));
    memset(&dbgConfig, 0, sizeof(dbgConfig));

    err = tau_prepareXmlMem(gXmlBuffer, docLen, &docHandle);
    if (err != TRDP_NO_ERR)
    {
        printf("FAIL %s tau_prepareXmlMem: error %d\n", pCase->pName, (int)err);
        gFailures++;
        return;
    }

    /* host-name, leader-name and type via the interface configuration */
    err = tau_readXmlInterfaceConfig(&docHandle, pCase->pValue, &guarded.cfg, &pdConfig, &mdConfig,
                                     &numExchgPar, &pExchgPar);
    checkCanary(pCase->pName, "tau_readXmlInterfaceConfig", guarded.canary);
    if (err != TRDP_NO_ERR)
    {
        printf("FAIL %s tau_readXmlInterfaceConfig: error %d\n", pCase->pName, (int)err);
        gFailures++;
    }
    else
    {
        checkLabel(pCase->pName, "host-name", guarded.cfg.hostName, sizeof(guarded.cfg.hostName),
                   pCase->pValue, pCase->expectLen);
        checkLabel(pCase->pName, "leader-name", guarded.cfg.leaderName, sizeof(guarded.cfg.leaderName),
                   pCase->pValue, pCase->expectLen);
        checkLabel(pCase->pName, "type", guarded.cfg.type, sizeof(guarded.cfg.type),
                   pCase->pValue, pCase->expectLen);
    }

    /* interface name via the device configuration. The element is library-allocated, so there is no canary here. */
    err = tau_readXmlDeviceConfig(&docHandle, &memConfig, &dbgConfig, &numIfConfig, &pIfConfig);
    if (err != TRDP_NO_ERR)
    {
        printf("FAIL %s tau_readXmlDeviceConfig: error %d\n", pCase->pName, (int)err);
        gFailures++;
    }
    else if (numIfConfig == 0 || pIfConfig == NULL)
    {
        printf("FAIL %s tau_readXmlDeviceConfig: no interface configured\n", pCase->pName);
        gFailures++;
    }
    else
    {
        checkLabel(pCase->pName, "ifName", pIfConfig[0].ifName, sizeof(pIfConfig[0].ifName),
                   pCase->pValue, pCase->expectLen);
    }

    if (pExchgPar)
    {
        tau_freeTelegrams(numExchgPar, pExchgPar);
    }
    if (pIfConfig)
    {
        free(pIfConfig);
    }
    tau_freeXmlDoc(&docHandle);
}

/***********************************************************************************************************************
 * MAIN
 */
int main (void)
{
    size_t c;

    for (c = 0; c < sizeof(gCases) / sizeof(gCases[0]); c++)
    {
        runCase(&gCases[c]);
    }

    if (gFailures)
    {
        printf("%d check(s) failed\n", gFailures);
        return 1;
    }

    printf("All label checks passed\n");
    return 0;
}
