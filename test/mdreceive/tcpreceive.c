/******************************************************************************/
/**
 * @file            tcpreceive.c
 *
 * @brief           Test cases for TRDP MD receive functionality
 *
 * @note            Project: TCNOpen TRDP prototype stack
 *
 * @author          Benjamin Scherer, Alstom Transportation Germany GmbH
 *
 * @remarks This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. 
 *          If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *          Copyright Alstom SA or its subsidiaries and others, 2013-2023. All rights reserved.
 *
 * $Id: tcpreceive.c 2501 2026-12-02 13:31:35Z b-scherer $
 *
 */

#include <stdio.h>
#include <string.h>

#include "trdp_if_light.h"
#include "vos_utils.h"
#include "mdreceive.h"

#define APP_VERSION         "1.0"
#define APP_USE             "TRDP MD-TCP receive test tool"

#define RESERVED_MEMORY     (1536u * 1024u)   /* 1,572,864 bytes */
#define PREALLOCATE         {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1}
#define IP_LOOPBACK         "127.0.0.1"
#define TEST_COMID          306677

typedef struct
{
    int seqCount;
    int payloadLength;
    int payloadFirstByte;
    int callback;
    int failed;
} MD_TEST_CONTEXT_T;

VOS_SOCK_T gSendSock = VOS_INVALID_SOCKET;
TRDP_APP_SESSION_T gAppHandle;
TRDP_SUB_T gListenerHandle;
MD_TEST_CONTEXT_T gTestContext = { 0 };

static void printLog(
    void        *pRefCon,
    VOS_LOG_T   category,
    const CHAR8 *pTime,       // timestamp string "yyyymmdd-hh:mm:ss.µs"
    const CHAR8 *pFile,
    UINT16      line,
    const CHAR8 *pMsgStr)
{
    static const char* cat[] = { "ERR", "WAR", "INF", "DBG", "USR" };

    // Skip debug messages
    if (category >= VOS_LOG_DBG)
        return;

    printf("%s%s %16s@%-4d: %s\n",
            pTime,
            cat[category],
            (strrchr(pFile, '/') == NULL) ? strrchr(pFile, '\\') + 1 : strrchr(pFile, '/') + 1,
            (int)line,
            pMsgStr);
}

int getAmountOfMemoryBlockUsed(int blockIndex)
{
    VOS_MEM_STATISTICS_T memStats;

    vos_memCount(&memStats);
    if (blockIndex < 0 || blockIndex >= VOS_MEM_NBLOCKSIZES)
    {
        return -1;
    }
    printf("Memory block %d (size = %u byte): used = %u\n", blockIndex, memStats.blockSize[blockIndex], memStats.usedBlockSize[blockIndex]);

    return memStats.usedBlockSize[blockIndex];
}

int teOpen(void)
{
    VOS_ERR_T vosErr = VOS_INIT_ERR;
    VOS_SOCK_OPT_T sendSockOpts = { 0 };
    sendSockOpts.nonBlocking = TRUE;
    sendSockOpts.reuseAddrPort = TRUE;

    if (gSendSock == VOS_INVALID_SOCKET)
    {
        vosErr = vos_sockOpenTCP(&gSendSock, NULL);
    }
    if (vosErr != VOS_NO_ERR)
    {
        return -1;
    }
    vosErr = vos_sockSetOptions(gSendSock, &sendSockOpts);
    if (vosErr != VOS_NO_ERR)
    {
        return -1;
    }
    vosErr = vos_sockConnect(gSendSock, vos_dottedIP(IP_LOOPBACK), TRDP_MD_UDP_PORT);
    if (vosErr != VOS_BLOCK_ERR)
    {
        return -1;
    }

    tlm_process(gAppHandle, NULL, NULL);

    return 0;
}

int teClose(void)
{
    if (gSendSock != VOS_INVALID_SOCKET)
    {
        vos_sockClose(gSendSock);
        gSendSock = VOS_INVALID_SOCKET;
    }

    vos_threadDelay(1000);
    tlm_process(gAppHandle, NULL, NULL);

    return 0;
}

int teSend(MD_HEADER_T* mdHeader, UINT8 payloadChar, UINT32 payloadLength)
{
    VOS_ERR_T vosErr = VOS_NO_ERR;
    UINT8 sndBuf[TRDP_MAX_MD_PACKET_SIZE] = { 0 };
    UINT32 bufSize = sizeof(MD_HEADER_T) + payloadLength;
    MD_HEADER_T* wireHeader = (MD_HEADER_T*)sndBuf;

    wireHeader->sequenceCounter = vos_htonl(mdHeader->sequenceCounter);
    mdHeader->sequenceCounter++;

    if (mdHeader->protocolVersion == 0)
    {
        wireHeader->protocolVersion = vos_htons(0x0100);
    }
    else
    {
        wireHeader->protocolVersion = vos_htons(mdHeader->protocolVersion);
    }

    if (mdHeader->msgType == 0)
    {
        wireHeader->msgType = vos_htons(TRDP_MSG_MN);
    }
    else
    {
        wireHeader->msgType = vos_htons(mdHeader->msgType);
    }

    if (mdHeader->comId == 0)
    {
        wireHeader->comId = vos_htonl(TEST_COMID);
    }
    else
    {
        wireHeader->comId = vos_htonl(mdHeader->comId);
    }

    wireHeader->etbTopoCnt = vos_htonl(mdHeader->etbTopoCnt);
    wireHeader->opTrnTopoCnt = vos_htonl(mdHeader->opTrnTopoCnt);

    if (mdHeader->datasetLength == 0)
    {
        wireHeader->datasetLength = vos_htonl(payloadLength);
    }
    else
    {
        wireHeader->datasetLength = vos_htonl(mdHeader->datasetLength);
    }

    wireHeader->replyStatus = vos_htonl(mdHeader->replyStatus);

    if (memcmp(mdHeader->sessionID, (UINT8[16u]){0}, sizeof(mdHeader->sessionID)) == 0)
    {
        vos_getUuid(wireHeader->sessionID);
    }
    else
    {
        memcpy(wireHeader->sessionID, mdHeader->sessionID, sizeof(wireHeader->sessionID));
    }

    if (mdHeader->replyTimeout == 0)
    {
        wireHeader->replyTimeout = vos_htonl(TRDP_MD_DEFAULT_REPLY_TIMEOUT);
    }
    else
    {
        wireHeader->replyTimeout = vos_htonl(mdHeader->replyTimeout);
    }

    strcpy((char*)wireHeader->sourceURI, (char*)mdHeader->sourceURI);
    strcpy((char*)wireHeader->destinationURI, (char*)mdHeader->destinationURI);

    if (mdHeader->frameCheckSum == 0)
    {
        wireHeader->frameCheckSum = vos_crc32(0xffffffffu, sndBuf, sizeof(MD_HEADER_T) - 4);
    }
    else
    {
        wireHeader->frameCheckSum = mdHeader->frameCheckSum;
    }

    memset(sndBuf + sizeof(*mdHeader), payloadChar, payloadLength);

    vosErr = vos_sockSendTCP(gSendSock, &sndBuf, &bufSize);
    if (vosErr != VOS_NO_ERR)
    {
        return -1;
    }

    tlm_process(gAppHandle, NULL, NULL);

    return 0;
}

void md_callback (void *ref, TRDP_APP_SESSION_T apph,
                  const TRDP_MD_INFO_T *msg, UINT8 *data, UINT32 size)
{
    gTestContext.callback = 1;
    gTestContext.failed = 0;

    printf("Processing incoming MD packet ...\n");
    if (msg->seqCount != gTestContext.seqCount)
    {
        printf("FAIL: MD sequence counter mismatch, expected: %d, got: %u\n", gTestContext.seqCount, msg->seqCount);
        gTestContext.failed += 1;
    }
    if (size != gTestContext.payloadLength)
    {
        printf("FAIL: MD payload length mismatch, expected: %d, got: %u\n", gTestContext.payloadLength, size);
        gTestContext.failed += 1;
    }
    if (gTestContext.payloadLength > 0 && gTestContext.payloadFirstByte >= 0)
    {
        if (data[0] != (UINT8)gTestContext.payloadFirstByte)
        {
            printf("FAIL: MD payload first byte mismatch, expected: %02X, got: %02X\n", gTestContext.payloadFirstByte, data[0]);
            gTestContext.failed += 1;
        }
    }
    printf("MD payload: ");
    for (UINT32 i = 0; i < size; i++)
    {
        printf("%02X ", data[i]);
    }
    printf("\n");
}

int checkForCallback(int expCallback)
{
    int failed = 0;
    
    if (gTestContext.callback != expCallback)
    {
        if (expCallback)
            printf("FAIL: Callback was expected but not invoked\n");
        else
            printf("FAIL: Callback was not expected but invoked\n");
        failed = 1;
    }

    gTestContext.callback = 0;
    return failed;
}

int cut_addListener(void)
{
    TRDP_ERR_T trdpErr;

    trdpErr = tlm_addListener(
                gAppHandle,                         /* session handle */
                &gListenerHandle,                   /* listener handle */
                (void *) NULL,                      /* user reference */
                md_callback,                        /* callback function */
                TRUE,                               /* comId listener */
                TEST_COMID,                         /* comId */
                0,                                  /* ETB topo count */
                0,                                  /* OP topo count */
                VOS_INADDR_ANY,                     /* source IP address 1 */
                VOS_INADDR_ANY,                     /* source IP address 2 */
                VOS_INADDR_ANY,                     /* destination IP address (is source of listener) */
                (TRDP_FLAGS_T) (TRDP_FLAGS_CALLBACK | TRDP_FLAGS_TCP), /* flags */
                NULL,                               /* source URI */
                NULL);                              /* destination URI */
    
    if (trdpErr != TRDP_NO_ERR)
    {
        printf("tlm_addListener failed, err: %d\n", trdpErr);
        return 1;
    }

    return 0;
}

int cut_delListener(void)
{
    TRDP_ERR_T trdpErr;

    trdpErr = tlm_delListener(gAppHandle, gListenerHandle);
    if (trdpErr != TRDP_NO_ERR)
    {
        printf("tlm_delListener failed, err: %d\n", trdpErr);
        return 1;
    }

    return 0;
}

int testValidMessageOnNewConnection(void)
{
    int failures = 0;
    MD_HEADER_T mdHeader = { 0 };
    TRDP_ERR_T trdpErr;

    printf("Executing testValidMessageOnNewConnection\n");
    cut_addListener();
    teOpen();

    gTestContext.seqCount = 0;
    gTestContext.payloadLength = 32;
    gTestContext.payloadFirstByte = 0xBB;
    if (teSend(&mdHeader, 0xBB, 32) != 0)
    {
        printf("teSend returns error\n");
        return 1;
    }

    failures += gTestContext.failed;
    failures += checkForCallback(1);

    teClose();
    cut_delListener();
    return failures;
}

int testInvalidDatasetLengthOnNewConnection(void)
{
    int failures = 0;
    int beforeBlock14Used = 0;
    int afterBlock14Used = 0;
    MD_HEADER_T mdHeader = { 0 };
    TRDP_ERR_T trdpErr;

    printf("Executing testInvalidDatasetLengthOnNewConnection\n");
    cut_addListener();
    teOpen();

    beforeBlock14Used = getAmountOfMemoryBlockUsed(14);
    
    gTestContext.seqCount = 1;
    gTestContext.payloadLength = 32;
    gTestContext.payloadFirstByte = 0xAA;
    mdHeader.sequenceCounter = 1;
    mdHeader.datasetLength = TRDP_MAX_MD_PACKET_SIZE + 1;
    if (teSend(&mdHeader, 0xAA, 32) != 0)
    {
        printf("teSend returns error\n");
        return 1;
    }
    afterBlock14Used = getAmountOfMemoryBlockUsed(14);

    failures += gTestContext.failed;
    failures += checkForCallback(0);

    if (afterBlock14Used > beforeBlock14Used)
    {
        printf("FAIL: oversized MD datasetLength triggered large buffer allocation\n");
        failures++;
    }

    teClose();
    cut_delListener();
    return failures;
}

int testWrongBoundary(void)
{
    int failures = 0;
    MD_HEADER_T mdHeader = { 0 };
    TRDP_ERR_T trdpErr;

    printf("Executing testWrongBoundary\n");
    cut_addListener();
    teOpen();
    
    gTestContext.seqCount = 2;
    gTestContext.payloadLength = 32;
    gTestContext.payloadFirstByte = 0xCC;
    mdHeader.sequenceCounter = 2;
    mdHeader.datasetLength = TRDP_MAX_MD_DATA_SIZE + 1;
    if (teSend(&mdHeader, 0xCC, 32) != 0)
    {
        printf("teSend returns error\n");
        return 1;
    }

    failures += gTestContext.failed;
    failures += checkForCallback(0);

    teClose();
    cut_delListener();
    return failures;
}

int testSmallMessages(void)
{
    int failures = 0;
    MD_HEADER_T mdHeader = { 0 };
    TRDP_ERR_T trdpErr;

    int testdataDatasetLength[] = {0, 1, 2, 3, 4, 5, 63, 64, 115, 116, 117};
    int wirePayloadLength[] = {0, 4, 4, 4, 4, 8, 64, 64, 116, 116, 120};

    printf("Executing testSmallMessages\n");
    cut_addListener();
    teOpen();

    for (int i = 0; i < 11; i++)
    {
        gTestContext.seqCount = i;
        gTestContext.payloadLength = testdataDatasetLength[i];
        gTestContext.payloadFirstByte = 0xC0 + i;
        mdHeader.datasetLength = testdataDatasetLength[i];
        if (teSend(&mdHeader, 0xC0 + i, wirePayloadLength[i]) != 0)
        {
            printf("teSend returns error\n");
            return 1;
        }

        failures += gTestContext.failed;
        failures += checkForCallback(1);
    }

    teClose();
    cut_delListener();
    return failures;
}

int main(int argc, char* argv[])
{
    TRDP_ERR_T trdpErr;
    VOS_ERR_T vosErr = VOS_NO_ERR;
    int failures = 0;
    
    TRDP_MEM_CONFIG_T  memCfg = { NULL, RESERVED_MEMORY, PREALLOCATE };
    TRDP_MD_CONFIG_T        mdConfiguration = {md_callback, NULL, TRDP_MD_DEFAULT_SEND_PARAM, (TRDP_FLAGS_T) (TRDP_FLAGS_CALLBACK | TRDP_FLAGS_TCP),
                                                10000000, 10000000, 10000000, 10000000, 0, 0, 5};
    TRDP_PROCESS_CONFIG_T   processConfig   = {"Me", "", "", 0, 0, TRDP_OPTION_NONE, 0u};
    
    printf("%s: Version %s\t(%s - %s)\n%s\n", argv[0], APP_VERSION, __DATE__, __TIME__, APP_USE);

    trdpErr = tlc_init(printLog, NULL, &memCfg);
    if (trdpErr != TRDP_NO_ERR)
    {
        printf("tlc_init returns error %d\n", (int)trdpErr);
        return 1;
    }

    trdpErr = tlc_openSession(&gAppHandle, vos_dottedIP(IP_LOOPBACK), 0, NULL, NULL, &mdConfiguration, &processConfig);
    if (trdpErr != TRDP_NO_ERR)
    {
        printf("tlc_openSession failed, err: %d\n", trdpErr);
        return 1;
    }
    
    failures += testValidMessageOnNewConnection();
    failures += testInvalidDatasetLengthOnNewConnection();
    failures += testWrongBoundary();
    failures += testSmallMessages();

    tlc_closeSession(&gAppHandle);
    tlc_terminate();

    printf("Total failures: %d\n", failures);

    return (failures == 0) ? 0 : 1;
}
