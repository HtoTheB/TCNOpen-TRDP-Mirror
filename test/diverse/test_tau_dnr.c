/******************************************************************************/
/**
 * @file            test_tau_dnr.c
 *
 * @brief           TAU DNR tests
 *
 * @note            Project: TCNOpen TRDP prototype stack
 *
 * @author          B. Loehr
 *
 * @remarks This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
 *          If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *          Copyright Alstom SA or its subsidiaries and others, 2013-2026. All rights reserved.
 *
 * $Id: test_tau_dnr.c 2521 2026-12-16 17:01:05Z b-scherer $
 *
 *      BS 2026-12-14: Ticket #491 Fix DNS hostname validation and encoding in tau_dnr
 *      BL 2018-11-09: Testing TCN-DNS for LINT findings in tau_dnr.c
 *      BL 2017-07-25: Testing TCN-DNS for Ticket #125: tau_dnr: TCN DNS support missing
 */

/*******************************************************************************
 * INCLUDES
 */

#include "getopt.h"

#if (defined (WIN32) || defined (WIN64))
// include also stuff, needed for windows
//#include "stdafx.h"
#include <winsock2.h>
#elif POSIX
// stuff needed for posix
#include <unistd.h>
#include <sys/time.h>
#endif

// needed imports
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "trdp_if_light.h"
#include "tau_dnr.h"
#include "vos_sock.h"

/*******************************************************************************
 * DEFINES
 */

#define APP_VERSION         "1.0"
#define APP_USE             "This tool tests the TAU DNR functionality."

/* We use dynamic memory */
#define RESERVED_MEMORY  100000

#define DNS_SERVER          "10.0.0.1"

static FILE *pLogFile;
static char* testStringsTypical[] = {
    "devECSC.anyVeh.lCst.lClTrn.lTrn",
    "MCG.anyVeh.lCst.lClTrn.lTrn",
    "grpCCU.aVeh.lCst.aClTrn.lTrn",
    "grpHMI.aVeh.lCst.aClTrn.lTrn",
    NULL};

static char* testStringsSpecialOk[] = {
    "MCG.anyVeh.lCst.lClTrn.lTrn.",
    "abcdefghijklmnop.anyVeh.lCst.lClTrn.lTrn",
    "abcdefghijklmno.abcdefghijklmno.abcdefghijklmno.abcdefghijklmno.abcdefghijklmno",
    NULL};

static char* testStringsSpecialFail[] = {
    "",
    ".",
    ".aVeh.lCst.aClTrn.lTrn",
    "grpCCU.aVeh..aClTrn.lTrn",
    "abcdefghijklmno.abcdefghijklmno.abcdefghijklmno.abcdefghijklmno.abcdefghijklmnop",
    NULL};

/**********************************************************************************************************************/
/** callback routine for TRDP logging/error output
*
*  @param[in]      pRefCon         user supplied context pointer
*  @param[in]      category        Log category (Error, Warning, Info etc.)
*  @param[in]      pTime           pointer to NULL-terminated string of time stamp
*  @param[in]      pFile           pointer to NULL-terminated string of source module
*  @param[in]      LineNumber      line
*  @param[in]      pMsgStr         pointer to NULL-terminated string
*
*  @retval         none
*/
static void dbgOut (
   void        *pRefCon,
   TRDP_LOG_T  category,
   const CHAR8 *pTime,
   const CHAR8 *pFile,
   UINT16      line,
   const CHAR8 *pMsgStr)
{
    static const char* cat[] = { "ERR", "WAR", "INF", "DBG", "USR" };


//    if ((category != VOS_LOG_INFO) && (category != VOS_LOG_DBG))
    {
        printf("%s%s %16s@%-4d: %s\n",
            strrchr(pTime, '-') + 1,
            cat[category],
            (strrchr(pFile, '/') == NULL) ? strrchr(pFile, '\\') + 1 : strrchr(pFile, '/') + 1,
            (int)line,
            pMsgStr);
    }

    if (pLogFile != NULL)
    {
        fprintf(pLogFile, "%s%s %s@%-4d: %s", 
             strrchr(pTime, '-') + 1,
             cat[category], 
             pFile,
             (int)line,
             pMsgStr);

        fflush(pLogFile);
    }
}

/**********************************************************************************************************************/

static int test_tau_init(
    TRDP_APP_SESSION_T  *pAppHandle,
    TRDP_IP_ADDR_T  ownIP,
    TRDP_IP_ADDR_T  dnsServerIP,
    UINT16          dnsPort,
    const char*     filenameHost,
    BOOL8           useStandardDns)
{
    
    TRDP_ERR_T              err;
    TRDP_MEM_CONFIG_T       dynamicConfig   = {NULL, 0, {0}};
    TRDP_PROCESS_CONFIG_T   processConfig   = {"Me", "", "", 0, 0, TRDP_OPTION_BLOCK, 0u};
    TRDP_DNR_OPTS_T         dnsOptions = TRDP_DNR_OWN_THREAD;
    
    /*    Init the TRDP library */
    if (tlc_init(dbgOut, NULL, &dynamicConfig) != TRDP_NO_ERR)        /* Use application supplied memory    */
    {
        printf("*** Initialization error\n");
        return 1;
    }
    
    /*    Open a session  */
    if (tlc_openSession(pAppHandle, ownIP, 0,   /* use default IP addresses         */
                        NULL,               /* no Marshalling                   */
                        NULL, NULL,         /* system defaults for PD and MD    */
                        &processConfig) != TRDP_NO_ERR)
    {
        printf("*** openSession error\n");
        return 1;
    }

    if (useStandardDns)
    {
        dnsOptions = TRDP_DNR_STANDARD_DNS;
    }
    err = tau_initDnr(*pAppHandle, dnsServerIP, dnsPort, filenameHost, dnsOptions, FALSE);
    if (err != TRDP_NO_ERR)
    {
        printf("*** tau_initDnr error: %d\n", err);
        return 1;
    }
    return 0;
}

static int test_tau_resolveUris(
    TRDP_APP_SESSION_T  appHandle)
{
    TRDP_ERR_T err;
    int failures = 0;
    int i = 0;
    printf("Own address found: %s\n", vos_ipDotted(tau_getOwnAddr(appHandle)));
    
    /* Resolve some Uris */
    while (testStringsTypical[i] != NULL)
    {
        TRDP_IP_ADDR_T      ipAddr;
        err = tau_uri2Addr(appHandle, &ipAddr, testStringsTypical[i]);
        if (err != TRDP_NO_ERR)
        {
            printf("tau_uri2Addr: %s not known\n", testStringsTypical[i]);
            failures++;
        }
        else
        {
            printf("tau_uri2Addr returns %s for %s\n", vos_ipDotted(ipAddr), testStringsTypical[i]);
        }
        i++;
    }

    if (failures)
    {
        printf("*** tau_resolveUris test failed\n");
    }
    
    return failures; /* all tests finished */
}

static int test_tau_resolveSpecial(
    TRDP_APP_SESSION_T  appHandle)
{
    TRDP_ERR_T err;
    int failures = 0;
    int i = 0;
    
    /* Try to resolve some valid Uris */
    while (testStringsSpecialOk[i] != NULL)
    {
        TRDP_IP_ADDR_T      ipAddr;
        err = tau_uri2Addr(appHandle, &ipAddr, testStringsSpecialOk[i]);
        if (err != TRDP_NO_ERR)
        {
            printf("tau_uri2Addr: %s not known\n", testStringsSpecialOk[i]);
            failures++;
        }
        else
        {
            printf("tau_uri2Addr returns %s for %s\n", vos_ipDotted(ipAddr), testStringsSpecialOk[i]);
        }
        i++;
    }

    /* Try to resolve some invalid Uris */
    i = 0;
    while (testStringsSpecialFail[i] != NULL)
    {
        TRDP_IP_ADDR_T      ipAddr;
        err = tau_uri2Addr(appHandle, &ipAddr, testStringsSpecialFail[i]);
        if (err != TRDP_PARAM_ERR)
        {
            printf("tau_uri2Addr: %s is accepted to be resolved\n", testStringsSpecialFail[i]);
            failures++;
        }
        else
        {
            printf("tau_uri2Addr returns TRDP_PARAM_ERR for %s\n", testStringsSpecialFail[i]);
        }
        i++;
    }

    if (failures)
    {
        printf("*** tau_resolveSpecial test failed\n");
    }
    
    return failures; /* all tests finished */
}

/**********************************************************************************************************************/
/* Print a sensible usage message */
void usage(const char* appName)
{
    printf("%s: Version %s\t(%s - %s)\n", appName, APP_VERSION, __DATE__, __TIME__);
    printf("Usage of %s\n", appName);
    printf(APP_USE"\n"
        "Arguments are:\n"
        "-o <own IP address>         in dotted decimal\n"
        "-t <DNS server IP address>  in dotted decimal\n"
        "-h <host file>              host file containing DNS entries\n"
        "-l <file>                   log file name      (e.g. test.txt)\n"
        "-s                          use standard DNS protocol\n"
        "-p <port number>            port number to use\n"
        "-v                          print version and quit\n"
    );
}

/**********************************************************************************************************************/

int main(int argc, char *argv[])
{
    int ch = 0;
    int failures = 0;
    TRDP_APP_SESSION_T      appHandle; /*    Our identifier to the library instance    */

    char filenameHost[TRDP_MAX_FILE_NAME_LEN] = { 0 };

    /* initialize test options */
    TRDP_IP_ADDR_T ownIP = 0;
    TRDP_IP_ADDR_T dnsIP = vos_dottedIP(DNS_SERVER);
    BOOL8 useStandardDns = FALSE;
    UINT16 port = 0;

    pLogFile   = NULL;
    
    /* get the arguments/options */
    while ((ch = getopt(argc, argv,
        "t:o:l:h:p:s?v"
    )) != -1)
    {
       switch (ch)
       {
       case 'o':
       {    /*  read ip    */
           unsigned int ip[4];

           if (sscanf(optarg, "%u.%u.%u.%u",
               &ip[3], &ip[2], &ip[1], &ip[0]) < 4)
           {
               usage(argv[0]);
               return 1;
           }
           ownIP = (ip[3] << 24) | (ip[2] << 16) | (ip[1] << 8) | ip[0];
           break;
       }
       case 't':
       {    /*  read ip    */
           unsigned int ip[4];

           if (sscanf(optarg, "%u.%u.%u.%u",
               &ip[3], &ip[2], &ip[1], &ip[0]) < 4)
           {
               usage(argv[0]);
               return 1;
           }
           dnsIP = (ip[3] << 24) | (ip[2] << 16) | (ip[1] << 8) | ip[0];
           break;
       }
      case 'v':    /* version */
       {
           printf("%s: Version %s\t(%s - %s)\n",
               argv[0], APP_VERSION, __DATE__, __TIME__);
           return 0;
           break;
       }
       case 'l':
       {    /*  Log file   */
           pLogFile = fopen(optarg, "w");
           break;
       }
       case 'h':
       {    /*  Host file   */
           strncpy(filenameHost, optarg, sizeof(filenameHost) - 1);
           break;
       }
       case 'p':
       {    /*  Port number   */
           port = (UINT16)atoi(optarg);
           break;
       }
       case 's':
        {    /*  Use standard DNS protocol   */
           useStandardDns = TRUE;
           break;
       }
       case '?':
       default:
           usage(argv[0]);
           return 1;
       }
   }
    
    printf("Starting test_tau_init\n");
    if (test_tau_init(&appHandle, ownIP, dnsIP, port, filenameHost, useStandardDns))
    {
        printf("*** tau_init test failed\n");
        return 1;
    }

    failures += test_tau_resolveUris(appHandle);
    failures += test_tau_resolveSpecial(appHandle);
    
    tau_deInitDnr(appHandle);
    tlc_closeSession(appHandle);
    tlc_terminate();
    
    if (failures)
    {
        printf("\n\nTOTAL ERRORS = %i\n", failures);
    }
    else
    {
        printf("All tests successfully finished.\n");
    }
    return failures;
}
