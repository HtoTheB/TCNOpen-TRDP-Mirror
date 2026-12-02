/******************************************************************************/
/**
 * @file            pdreceive.c
 *
 * @brief           Test cases for TRDP PD receive functionality
 *
 * @note            Project: TCNOpen TRDP prototype stack
 *
 * @author          Benjamin Scherer, Alstom Transportation Germany GmbH
 *
 * @remarks This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. 
 *          If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *          Copyright Alstom SA or its subsidiaries and others, 2013-2023. All rights reserved.
 *
 * $Id: pdreceive.c 2500 2026-12-02 12:55:44Z b-scherer $
 *
 */

#include <stdio.h>
#include <string.h>

#include "trdp_if_light.h"
#include "vos_utils.h"

#define APP_VERSION         "1.0"
#define APP_USE             "TRDP PD receive test tool"

#define RESERVED_MEMORY     240000
#define PREALLOCATE         {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0}
#define IP_LOOPBACK        "127.0.0.1"
#define TEST_COMID          204455

#if (defined (WIN32) || defined (WIN64))
#pragma pack(push, 1)
#endif

typedef struct
{
    UINT32  sequenceCounter;                    /**< Unique counter (autom incremented)                     */
    UINT16  protocolVersion;                    /**< fix value for compatibility (set by the API)           */
    UINT16  msgType;                            /**< of datagram: PD Request (0x5072) or PD_MSG (0x5064)    */
    UINT32  comId;                              /**< set by user: unique id                                 */
    UINT32  etbTopoCnt;                         /**< set by user: ETB to use, '0' for consist local traffic */
    UINT32  opTrnTopoCnt;                       /**< set by user: direction/side critical, '0' if ignored   */
    UINT32  datasetLength;                      /**< length of the data to transmit 0...1432                */
    UINT32  reserved;                           /**< reserved for ServiceID/InstanceID support              */
    UINT32  replyComId;                         /**< used in PD request                                     */
    UINT32  replyIpAddress;                     /**< used for PD request                                    */
    UINT32  frameCheckSum;                      /**< CRC32 of header                                        */
} GNU_PACKED PD_HEADER_T;

#if (defined (WIN32) || defined (WIN64))
#pragma pack(pop)
#endif

VOS_SOCK_T gSendSock = VOS_INVALID_SOCKET;
TRDP_APP_SESSION_T gAppHandle;
TRDP_SUB_T gSubHandle;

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

int getAmountOfMissedPd(void)
{
    TRDP_STATISTICS_T statistics;

    tlc_getStatistics(gAppHandle, &statistics);

    return statistics.pd.numMissed; // Return the amount of missed PD packets
}

int teInit(void)
{
    VOS_SOCK_OPT_T sendSockOpts = { 0 };
    sendSockOpts.nonBlocking = TRUE;
    sendSockOpts.reuseAddrPort = TRUE;

    VOS_ERR_T vosErr = vos_sockOpenUDP(&gSendSock, NULL);
    if (vosErr != VOS_NO_ERR)
    {
        return -1;
    }
    vosErr = vos_sockSetOptions(gSendSock, &sendSockOpts);
    if (vosErr != VOS_NO_ERR)
    {
        return -1;
    }
    return 0;
}

int teSend(PD_HEADER_T* pdHeader, UINT8 payloadChar, UINT32 payloadLength)
{
    VOS_ERR_T vosErr = VOS_NO_ERR;
    UINT8 sndBuf[TRDP_MAX_PD_PACKET_SIZE] = { 0 };
    UINT32 bufSize = sizeof(PD_HEADER_T) + payloadLength;
    PD_HEADER_T* wireHeader = (PD_HEADER_T*)sndBuf;

    wireHeader->sequenceCounter = vos_htonl(pdHeader->sequenceCounter);
    pdHeader->sequenceCounter++;

    if (pdHeader->protocolVersion == 0)
    {
        wireHeader->protocolVersion = vos_htons(0x0100);
    }
    else
    {
        wireHeader->protocolVersion = vos_htons(pdHeader->protocolVersion);
    }

    if (pdHeader->msgType == 0)
    {
        wireHeader->msgType = vos_htons(TRDP_MSG_PD);
    }
    else
    {
        wireHeader->msgType = vos_htons(pdHeader->msgType);
    }

    if (pdHeader->comId == 0)
    {
        wireHeader->comId = vos_htonl(TEST_COMID);
    }
    else
    {
        wireHeader->comId = vos_htonl(pdHeader->comId);
    }

    wireHeader->etbTopoCnt = vos_htonl(pdHeader->etbTopoCnt);
    wireHeader->opTrnTopoCnt = vos_htonl(pdHeader->opTrnTopoCnt);

    if (pdHeader->datasetLength == 0)
    {
        wireHeader->datasetLength = vos_htonl(payloadLength);
    }
    else
    {
        wireHeader->datasetLength = vos_htonl(pdHeader->datasetLength);
    }

    wireHeader->reserved = vos_htonl(pdHeader->reserved);
    wireHeader->replyComId = vos_htonl(pdHeader->replyComId);
    wireHeader->replyIpAddress = vos_htonl(pdHeader->replyIpAddress);

    if (pdHeader->frameCheckSum == 0)
    {
        wireHeader->frameCheckSum = vos_crc32(0xffffffffu, sndBuf, sizeof(PD_HEADER_T) - 4);
    }
    else
    {
        wireHeader->frameCheckSum = pdHeader->frameCheckSum;
    }

    memset(sndBuf + sizeof(*pdHeader), payloadChar, payloadLength);

    vosErr = vos_sockSendUDP(gSendSock, &sndBuf, &bufSize, vos_dottedIP(IP_LOOPBACK), TRDP_PD_UDP_PORT);
    if (vosErr != VOS_NO_ERR)
    {
        return -1;
    }
    return 0;
}

int cut_subscribe(void)
{
    TRDP_ERR_T trdpErr;

    trdpErr = tlp_subscribe(
                gAppHandle,          /* session handle   */
                &gSubHandle,          /* subscribe handle */
                NULL,               /* user ref         */
                NULL,               /* callback funktion */
                0u,                 /* serviceId        */
                TEST_COMID,         /* comid            */
                0,                  /* topo counter     */
                0,
                VOS_INADDR_ANY,     /* source address   */
                VOS_INADDR_ANY,
                0,                  /* destination address    */
                TRDP_FLAGS_NONE,    /* No flags set     */
                500000,           /* timeout [usec]   */
                TRDP_TO_KEEP_LAST_VALUE);   /* timeout behavior */
    
    if (trdpErr != TRDP_NO_ERR)
    {
        printf("tlp_subscribe failed, err: %d\n", trdpErr);
        return 1;
    }

    return 0;
}

int cut_unsubscribe(void)
{
    TRDP_ERR_T trdpErr;

    trdpErr = tlp_unsubscribe(gAppHandle, gSubHandle);
    if (trdpErr != TRDP_NO_ERR)
    {
        printf("tlp_unsubscribe failed, err: %d\n", trdpErr);
        return 1;
    }

    return 0;
}

int tPoint_recvPacket(int expErr, int expSeqCnt, int expPayloadLength, int expFirstByte)
{
    TRDP_ERR_T trdpErr;
    TRDP_PD_INFO_T pdInfo;
    UINT8 recvBuf[TRDP_MAX_PD_PACKET_SIZE] = { 0 };
    UINT32 recvSize = sizeof(recvBuf);
    int failed = 0;

    printf("Processing incoming PD packet ...\n");

    tlc_process(gAppHandle, NULL, NULL);

    trdpErr = tlp_get(gAppHandle, gSubHandle, &pdInfo, recvBuf, &recvSize);
    if (trdpErr != expErr)
    {
        printf("FAIL: test_recvPacket failed, expected error code: %d, got: %d\n", expErr, trdpErr);
        failed = 1;
    }
    if (trdpErr == TRDP_NO_ERR)
    {
        if (pdInfo.seqCount != expSeqCnt)
        {
            printf("FAIL: PD sequence counter mismatch, expected: %d, got: %u\n", expSeqCnt, pdInfo.seqCount);
            failed = 1;
        }
        if (recvSize != expPayloadLength)
        {
            printf("FAIL: PD payload length mismatch, expected: %d, got: %u\n", expPayloadLength, recvSize);
            failed = 1;
        }
        if (expPayloadLength > 0 && expFirstByte >= 0)
        {
            if (recvBuf[0] != (UINT8)expFirstByte)
            {
                printf("FAIL: PD first byte mismatch, expected: %02X, got: %02X\n", expFirstByte, recvBuf[0]);
                failed = 1;
            }
        }
        printf("PD payload: ");
        for (UINT32 i = 0; i < recvSize; i++)
        {
            printf("%02X ", recvBuf[i]);
        }
        printf("\n");
    }
    return failed;
}

int testDatasetLengthValidation(void)
{
    int failures = 0;
    PD_HEADER_T pdHeader = { 0 };

    printf("Executing testDatasetLengthValidation\n");

    if (cut_subscribe() != 0)
    {
        return 1;
    }
    
    for (UINT32 i = 0; i < 2; i++)
    {
        if (teSend(&pdHeader, 0xAA, 32) != 0)
        {
            printf("teSend returns error\n");
            return 1;
        }

        failures += tPoint_recvPacket(TRDP_NO_ERR, i, 32, 0xAA);
    }

    pdHeader.datasetLength = 32;
    if (teSend(&pdHeader, 0xBB, 16) != 0)
    {
        printf("teSend returns error\n");
        return 1;
    }

    failures += tPoint_recvPacket(TRDP_NO_ERR, 1, 32, 0xAA);

    cut_unsubscribe();
    return failures;
}

/* Test case to verify ticket #475 */
int testSeqCounterUpdateOnDecrease(void)
{
    int failures = 0;
    int numMissedBefore = 0;
    int numMissedAfter = 0;
    PD_HEADER_T pdHeader = { 0 };

    printf("Executing testSeqCounterUpdateOnDecrease\n");

    if (cut_subscribe() != 0)
    {
        return 1;
    }

    numMissedBefore = getAmountOfMissedPd();
    
    pdHeader.sequenceCounter = 100;
    if (teSend(&pdHeader, 0x11, 32) != 0)
    {
        printf("teSend returns error\n");
        return 1;
    }

    failures += tPoint_recvPacket(TRDP_NO_ERR, 100, 32, 0x11);

    printf("Wait for subscription timeout\n");
    vos_threadDelay(2000000);

    pdHeader.sequenceCounter = 10;
    if (teSend(&pdHeader, 0x22, 32) != 0)
    {
        printf("teSend returns error\n");
        return 1;
    }

    failures += tPoint_recvPacket(TRDP_NO_ERR, 10, 32, 0x22);

    numMissedAfter = getAmountOfMissedPd();
    if (numMissedAfter != numMissedBefore)
    {
        printf("FAIL: missed packet counter changed after sequence decrease\n");
        failures++;
    }

    cut_unsubscribe();
    return failures;
}

int testSeqCounterWrongSequence(void)
{
    int failures = 0;
    int numMissedBefore = 0;
    int numMissedAfter = 0;
    PD_HEADER_T pdHeader = { 0 };

    printf("Executing testSeqCounterWrongSequence\n");

    if (cut_subscribe() != 0)
    {
        return 1;
    }

    numMissedBefore = getAmountOfMissedPd();
    
    pdHeader.sequenceCounter = 100;
    if (teSend(&pdHeader, 0x33, 32) != 0)
    {
        printf("teSend returns error\n");
        return 1;
    }

    failures += tPoint_recvPacket(TRDP_NO_ERR, 100, 32, 0x33);

    pdHeader.sequenceCounter = 10;
    if (teSend(&pdHeader, 0x44, 32) != 0)
    {
        printf("teSend returns error\n");
        return 1;
    }

    failures += tPoint_recvPacket(TRDP_NO_ERR, 100, 32, 0x33);
    numMissedAfter = getAmountOfMissedPd();
    if (numMissedAfter != numMissedBefore)
    {
        printf("FAIL: missed packet counter changed after wrong sequence\n");
        failures++;
    }

    cut_unsubscribe();
    return failures;
}

int testSeqCounterReset(void)
{
    int failures = 0;
    int numMissedBefore = 0;
    int numMissedAfter = 0;
    PD_HEADER_T pdHeader = { 0 };

    printf("Executing testSeqCounterReset\n");
    if (cut_subscribe() != 0)
    {
        return 1;
    }

    numMissedBefore = getAmountOfMissedPd();
    
    pdHeader.sequenceCounter = 100;
    if (teSend(&pdHeader, 0x55, 32) != 0)
    {
        printf("teSend returns error\n");
        return 1;
    }

    failures += tPoint_recvPacket(TRDP_NO_ERR, 100, 32, 0x55);

    pdHeader.sequenceCounter = 0;
    if (teSend(&pdHeader, 0x66, 32) != 0)
    {
        printf("teSend returns error\n");
        return 1;
    }

    failures += tPoint_recvPacket(TRDP_NO_ERR, 0, 32, 0x66);
    
    numMissedAfter = getAmountOfMissedPd();
    if (numMissedAfter != numMissedBefore)
    {
        printf("FAIL: missed packet counter changed after sequence reset\n");
        failures++;
    }

    cut_unsubscribe();
    return failures;
}

int testSeqCounterIncreaseNormal(void)
{
    int failures = 0;
    int numMissedBefore = 0;
    int numMissedAfter = 0;
    PD_HEADER_T pdHeader = { 0 };

    printf("Executing testSeqCounterIncreaseNormal\n");
    if (cut_subscribe() != 0)
    {
        return 1;
    }

    numMissedBefore = getAmountOfMissedPd();
    
    pdHeader.sequenceCounter = 100;
    if (teSend(&pdHeader, 0x77, 32) != 0)
    {
        printf("teSend returns error\n");
        return 1;
    }

    failures += tPoint_recvPacket(TRDP_NO_ERR, 100, 32, 0x77);

    pdHeader.sequenceCounter = 101;
    if (teSend(&pdHeader, 0x88, 32) != 0)
    {
        printf("teSend returns error\n");
        return 1;
    }

    failures += tPoint_recvPacket(TRDP_NO_ERR, 101, 32, 0x88);
    
    numMissedAfter = getAmountOfMissedPd();
    if (numMissedAfter != numMissedBefore)
    {
        printf("FAIL: missed packet counter changed after sequence increase\n");
        failures++;
    }

    cut_unsubscribe();
    return failures;
}

int testSeqCounterIncreaseJump(void)
{
    int failures = 0;
    int numMissedBefore = 0;
    int numMissedAfter = 0;
    PD_HEADER_T pdHeader = { 0 };

    printf("Executing testSeqCounterIncreaseJump\n");
    if (cut_subscribe() != 0)
    {
        return 1;
    }

    numMissedBefore = getAmountOfMissedPd();
    
    pdHeader.sequenceCounter = 100;
    if (teSend(&pdHeader, 0x99, 32) != 0)
    {
        printf("teSend returns error\n");
        return 1;
    }

    failures += tPoint_recvPacket(TRDP_NO_ERR, 100, 32, 0x99);

    pdHeader.sequenceCounter = 200;
    if (teSend(&pdHeader, 0x11, 32) != 0)
    {
        printf("teSend returns error\n");
        return 1;
    }

    failures += tPoint_recvPacket(TRDP_NO_ERR, 200, 32, 0x11);
    
    numMissedAfter = getAmountOfMissedPd();
    if (numMissedAfter != numMissedBefore + 99)
    {
        printf("FAIL: wrong amount of missed packets (before: %d, after: %d)\n", numMissedBefore, numMissedAfter);
        failures++;
    }

    cut_unsubscribe();
    return failures;
}

int main(int argc, char* argv[])
{
    TRDP_ERR_T trdpErr;
    VOS_ERR_T vosErr = VOS_NO_ERR;
    int failures = 0;
    
    TRDP_MEM_CONFIG_T  memCfg = { NULL, RESERVED_MEMORY, PREALLOCATE };
    TRDP_PD_CONFIG_T        pdConfiguration = {NULL, NULL, TRDP_PD_DEFAULT_SEND_PARAM, TRDP_FLAGS_NONE,
                                               10000000, TRDP_TO_KEEP_LAST_VALUE, 0};
    TRDP_PROCESS_CONFIG_T   processConfig   = {"Me", "", "", 0, 0, TRDP_OPTION_NONE, 0u};
    
    printf("%s: Version %s\t(%s - %s)\n%s\n", argv[0], APP_VERSION, __DATE__, __TIME__, APP_USE);

    trdpErr = tlc_init(printLog, NULL, &memCfg);
    if (trdpErr != TRDP_NO_ERR)
    {
        printf("tlc_init returns error %d\n", (int)trdpErr);
        return 1;
    }

    if (teInit() != 0)
    {
        printf("teInit returns error\n");
        return 1;
    }

    trdpErr = tlc_openSession(&gAppHandle, vos_dottedIP(IP_LOOPBACK), 0, NULL, &pdConfiguration, NULL, &processConfig);
    if (trdpErr != TRDP_NO_ERR)
    {
        printf("tlc_openSession failed, err: %d\n", trdpErr);
        return 1;
    }
    
    failures += testDatasetLengthValidation();
    failures += testSeqCounterUpdateOnDecrease();
    failures += testSeqCounterWrongSequence();
    failures += testSeqCounterReset();
    failures += testSeqCounterIncreaseNormal();
    failures += testSeqCounterIncreaseJump();

    printf("Total failures: %d\n", failures);

    tlc_closeSession(&gAppHandle);
    tlc_terminate();

    return (failures == 0) ? 0 : 1;
}
