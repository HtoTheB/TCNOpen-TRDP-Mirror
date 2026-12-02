/******************************************************************************/
/**
 * @file            test_pdSendCallbackStaleResultCode.c
 *
 * @brief           Test case for issue "PD send callback stale result code"
 *
 * @note            Project: TCNOpen TRDP prototype stack
 *
 * @author          Benjamin Scherer, Alstom Transportation Germany GmbH
 *
 * @remarks This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. 
 *          If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *          Copyright Alstom SA or its subsidiaries and others, 2013-2023. All rights reserved.
 *
 * $Id: test_pdSendCallbackStaleResultCode.c 2506 2026-12-02 17:09:56Z b-scherer $
 *
 */

#include "trdp_if_light.h"
#include "vos_thread.h"
#include "vos_utils.h"
#include "vos_sock.h"

#define APP_VERSION         "1.0"
#define APP_USE             "Test - PD send callback stale result code"

#define RESERVED_MEMORY     240000
#define PREALLOCATE         {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0}
#define IP_LOOPBACK        "127.0.0.1"

#define GBUFFER_SIZE        128
CHAR8   gBuffer[GBUFFER_SIZE]  = "Hello World";
int     gFailures              = 0;
int     gTopoErrorObserved     = 0;

void dbgOut (
    void        *pRefCon,
    TRDP_LOG_T  category,
    const CHAR8 *pTime,
    const CHAR8 *pFile,
    UINT16      LineNumber,
    const CHAR8 *pMsgStr)
{
    // Skip debug messages
    if (category >= VOS_LOG_DBG)
        return;
    
    const char *catStr[] = {"**Error:", "Warning:", "   Info:", "  Debug:", "   User:"};
    printf("%s %s %s:%d %s",
           pTime,
           catStr[category],
           pFile,
           LineNumber,
           pMsgStr);
}

static void *senderThread (void * arg)
{
    TRDP_APP_SESSION_T  sessionhandle = (TRDP_APP_SESSION_T) arg;
    TRDP_ERR_T result = tlp_processSend(sessionhandle);
    if ((result != TRDP_NO_ERR) && (result != TRDP_BLOCK_ERR))
    {
        vos_printLog(VOS_LOG_WARNING, "tlp_processSend failed: %s\n", vos_getErrorString((VOS_ERR_T) result));
    }
    if (result == TRDP_TOPO_ERR)
    {
        gTopoErrorObserved = 1;
    }
    return NULL;
}

void myPDsendCallBack (
    void                    *pRefCon,
    TRDP_APP_SESSION_T      appHandle,
    const TRDP_PD_INFO_T    *pMsg,
    UINT8                   *pData,
    UINT32                  dataSize)
{
    vos_printLog(VOS_LOG_INFO, "> Publisher PD message (\"%s\") processed with error code %s (%d)\n", 
        pData,
        vos_getErrorString((VOS_ERR_T) pMsg->resultCode),
        pMsg->resultCode);
    
    if (pMsg->resultCode != TRDP_NO_ERR)
    {
        printf("FAIL: PD message processing failed\n");
        gFailures++;
    }
}

int main (int argc, char * *argv)
{
    TRDP_APP_SESSION_T      appHandle;  /*    Our identifier to the library instance    */
    TRDP_PUB_T              pubHandleA;
    TRDP_PUB_T              pubHandleB;
    TRDP_ERR_T              err;
    TRDP_PD_CONFIG_T        pdConfiguration = {NULL, NULL, TRDP_PD_DEFAULT_SEND_PARAM, TRDP_FLAGS_CALLBACK,
                                               10000000, TRDP_TO_SET_TO_ZERO, 0};

    TRDP_MEM_CONFIG_T       dynamicConfig   = {NULL, RESERVED_MEMORY, {0}};
    TRDP_PROCESS_CONFIG_T   processConfig   = {"Me", "", "", TRDP_PROCESS_DEFAULT_CYCLE_TIME, 0u, TRDP_OPTION_BLOCK, 0u};
    int                     rv = 0;
    UINT32                  hugeCounter = 0;
    VOS_THREAD_T            sndThread;

    printf("%s: Version %s\t(%s - %s)\n%s\n", argv[0], APP_VERSION, __DATE__, __TIME__, APP_USE);

    if (tlc_init(dbgOut,                           /* actually printf    */
                 NULL,
                 &dynamicConfig                    /* Use application supplied memory    */
                 ) != TRDP_NO_ERR)
    {
        printf("Initialization error\n");
        return 1;
    }

    /*    Open a session for callback operation    (PD only) */
    if (tlc_openSession(&appHandle,
                        vos_dottedIP(IP_LOOPBACK), 0u,                  /* use default IP addresses           */
                        NULL,                       /* no Marshalling                     */
                        &pdConfiguration,
                        NULL,
                        &processConfig) != TRDP_NO_ERR)
    {
        vos_printLogStr(VOS_LOG_USR, "Initialization error\n");
        return 1;
    }

    vos_printLog(VOS_LOG_USR, "Sender task cycle:\t%uµs\n", processConfig.cycleTime);
    /* Send thread is a cyclic thread, runs until cancel */
    vos_threadCreate (&sndThread,
                        "PD Sender Task",
                        VOS_THREAD_POLICY_OTHER,
                        VOS_THREAD_PRIORITY_HIGHEST,
                        processConfig.cycleTime,        /* 10ms process cycle time */
                        0u,
                        (VOS_THREAD_FUNC_T) senderThread,
                        appHandle);

    err = tlp_publish(  appHandle,                  /*    our application identifier    */
                        &pubHandleB,                /*    our pulication identifier B    */
                        NULL, myPDsendCallBack,
                        0u,
                        2001,                       /*    ComID to send                 */
                        2u,                         /*    valid etbTopoCnt              */
                        0u,
                        0u,                         /*    default source IP             */
                        vos_dottedIP(IP_LOOPBACK), /*    where to send to              */
                        500000,                     /*    Cycle time in ms              */
                        0u,                         /*    not redundant                 */
                        TRDP_FLAGS_CALLBACK,        /*    Use callback for errors       */
                        NULL,                       /*    initial data                  */
                        0                           /*    data size                     */
                        );                          /*    no ladder                     */
    
    if (err != TRDP_NO_ERR)
    {
        vos_printLogStr(VOS_LOG_USR, "prep pd publish B error\n");
        tlc_terminate();
        return 1;
    }

    err = tlp_publish(  appHandle,                  /*    our application identifier    */
                        &pubHandleA,                /*    our pulication identifier A    */
                        NULL, myPDsendCallBack,
                        0u,
                        1001,                       /*    ComID to send                 */
                        1u,                         /*    invalid etbTopoCnt            */
                        0u,
                        0u,                         /*    default source IP             */
                        vos_dottedIP(IP_LOOPBACK), /*    where to send to              */
                        500000,                     /*    Cycle time in ms              */
                        0u,                         /*    not redundant                 */
                        TRDP_FLAGS_CALLBACK,        /*    Use callback for errors       */
                        NULL,                       /*    initial data                  */
                        0                           /*    data size                     */
                        );                          /*    no ladder                     */
    
    if (err != TRDP_NO_ERR)
    {
        vos_printLogStr(VOS_LOG_USR, "prep pd publish A error\n");
        tlc_terminate();
        return 1;
    }
    
    tlc_setETBTopoCount(appHandle, 2u);

    err = tlc_updateSession(appHandle);
    if (err != TRDP_NO_ERR)
    {
        vos_printLog(VOS_LOG_USR, "tlc_updateSession error (%s)\n", vos_getErrorString((VOS_ERR_T)err));
        tlc_terminate();
        return 1;
    }

    /*
        Enter the main processing loop.
     */
    for (int i = 0; i < 20; i++)
    {
        /* sleep a while, then produce some data ... */

        (void) vos_threadDelay(100000u);

        /* Update the information, that is sent */
        sprintf((char *)gBuffer, "Sent data on publisher A for %dth. time.", hugeCounter++);
        err = tlp_put(appHandle, pubHandleA, (const UINT8 *) gBuffer, GBUFFER_SIZE);
        if (err != TRDP_NO_ERR)
        {
            vos_printLogStr(VOS_LOG_USR, "put pd error\n");
            rv = 1;
            break;
        }

        sprintf((char *)gBuffer, "Sent data on publisher B for %dth. time.", hugeCounter++);
        err = tlp_put(appHandle, pubHandleB, (const UINT8 *) gBuffer, GBUFFER_SIZE);
        if (err != TRDP_NO_ERR)
        {
            vos_printLogStr(VOS_LOG_USR, "put pd error\n");
            rv = 1;
            break;
        }

    }   /*    Bottom of while-loop    */

    /*
     *    We always clean up behind us!
     */
    tlp_unpublish(appHandle, pubHandleA);
    tlp_unpublish(appHandle, pubHandleB);

    tlc_terminate();

    if (gTopoErrorObserved == 0)
    {
        printf("FAIL: tlp_processSend has not raised TRDP_TOPO_ERR at all\n");
        gFailures++;
    }

    printf("Total failures: %d\n", gFailures);

    return (gFailures == 0) ? 0 : 1;
}
