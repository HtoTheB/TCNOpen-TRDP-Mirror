/**********************************************************************************************************************/
/**
 * @file            test_xmlSdtv4Cleanup.c
 *
 * @brief           Regression test for freeing SDTv4 telegram parameters (ticket #485)
 *
 * @details         Regression test for freeing SDTv4 telegram parameters. It builds XML documents in memory,
 *                  parses them using tau_readXmlInterfaceConfig, and checks that all allocated memory is properly
 *                  freed after calling tau_freeTelegrams. The test covers source, destination, and service instance
 *                  parameters.
 *
 * @note            Project: TCNOpen TRDP prototype stack
 *
 * @remarks         This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
 *                  If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *                  Copyright Alstom SA or its subsidiaries and others, 2013-2026. All rights reserved.
 * 
 * $Id: test_xmlSdtv4Cleanup.c 2458 2024-07-11 08:04:08Z b-scherer $
 * 
 */

#include <stdio.h>
#include <string.h>

#include "tau_xml.h"
#include "vos_mem.h"

static UINT8 gMemory[1024u * 1024u];

static int runCase(const char *name, const char *telegram, int source, int destination, int service)
{
    char xml[2048];
    TRDP_XML_DOC_HANDLE_T doc;
    TRDP_PROCESS_CONFIG_T process;
    TRDP_PD_CONFIG_T pd;
    TRDP_MD_CONFIG_T md;
    TRDP_EXCHG_PAR_T *exchange = NULL;
    UINT32 count = 0;
    VOS_MEM_STATISTICS_T before, after;
    TRDP_ERR_T err;
    int failed = 0;
    int length = snprintf(xml, sizeof(xml),
        "<device><bus-interface-list><bus-interface name=\"eth0\">"
        "<telegram com-id=\"1001\" data-set-id=\"1001\">%s</telegram>"
        "</bus-interface></bus-interface-list></device>", telegram);

    if (length < 0 || (size_t)length >= sizeof(xml))
    {
        printf("FAIL %s: XML too long\n", name);
        return 1;
    }

    err = tau_prepareXmlMem(xml, (size_t)length, &doc);
    if (err != TRDP_NO_ERR)
    {
        printf("FAIL %s: document preparation: %d\n", name, (int)err);
        return 1;
    }

    vos_memCount(&before);
    err = tau_readXmlInterfaceConfig(&doc, "eth0", &process, &pd, &md, &count, &exchange);
    if (err != TRDP_NO_ERR || count != 1 || exchange == NULL)
    {
        printf("FAIL %s: interface parsing: %d, count %u\n", name, (int)err, count);
        failed = 1;
    }
    else if ((source && (exchange[0].srcCnt != 1 || exchange[0].pSrc[0].pSdtv4Par == NULL)) ||
             (destination && (exchange[0].destCnt != 1 || exchange[0].pDest[0].pSdtv4Par == NULL)) ||
             (service && (exchange[0].sdtv4SrvInstParCnt != 2 || exchange[0].pSdtv4SrvInstPar == NULL)))
    {
        printf("FAIL %s: SDTv4 parameters not parsed\n", name);
        failed = 1;
    }

    if (exchange != NULL)
    {
        tau_freeTelegrams(count, exchange);
    }
    vos_memCount(&after);
    if (before.free != after.free || before.numAllocBlocks != after.numAllocBlocks ||
        before.numFreeErr != after.numFreeErr)
    {
        printf("FAIL %s: cleanup changed free memory from %u to %u, blocks from %u to %u\n",
               name, before.free, after.free, before.numAllocBlocks, after.numAllocBlocks);
        failed = 1;
    }
    tau_freeXmlDoc(&doc);
    return failed;
}

int main(void)
{
    int failures = 0;

    if (vos_memInit(gMemory, sizeof(gMemory), NULL) != VOS_NO_ERR)
    {
        printf("FAIL: memory initialization\n");
        return 1;
    }

    failures += runCase("source",
        "<source id=\"1\" uri1=\"10.0.0.1\"><sdtv4-parameter smi1=\"1\"/></source>", 1, 0, 0);
    failures += runCase("destination",
        "<destination id=\"1\" uri=\"10.0.0.2\"><sdtv4-parameter smi1=\"1\"/></destination>", 0, 1, 0);
    failures += runCase("service instances",
        "<sdtv4-srv-inst-parameter instance-id=\"1\"/>"
        "<sdtv4-srv-inst-parameter instance-id=\"2\"/>", 0, 0, 1);
    failures += runCase("without SDTv4",
        "<source id=\"1\" uri1=\"10.0.0.1\"><sdt-parameter smi1=\"1\"/></source>"
        "<destination id=\"1\" uri=\"10.0.0.2\"><sdt-parameter smi1=\"1\"/></destination>", 0, 0, 0);

    vos_memDelete(gMemory);
    if (failures != 0)
    {
        return 1;
    }
    printf("All SDTv4 cleanup checks passed\n");
    return 0;
}
