/**********************************************************************************************************************/
/**
 * @file            vxworks/vos_private.h
 *
 * @brief           Private definitions for the OS abstraction layer
 *
 * @details
 *
 * @note            Project: TCNOpen TRDP prototype stack
 *
 * @author          Christoph Schneider, Bombardier Transportation GmbH
 *
 * @remarks This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. 
 *          If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *          Copyright Alstom SA or its subsidiaries and others, 2013-2026. All rights reserved.
 */
 /*
 * $Id: vos_private.h 2528 2026-12-22 15:07:24Z b-scherer $
 *
 *      BS 2026-12-22: Ticket #495 Fix VxWorks POSIX shared-memory lifecycle and add optional shared-mapping management
 *     AHW 2021-05-26: Ticket #322 Subscriber multicast message routing in multi-home device
 */

#ifndef VOS_PRIVATE_H
#define VOS_PRIVATE_H

/***********************************************************************************************************************
 * INCLUDES
 */

#include <semLib.h>
#if defined(VOS_VXWORKS_SHARED_MMAP) && !defined(VOS_VXWORKS_NO_SHM)
#include <sys/types.h>
#endif
#include "string.h"

#include "vos_types.h"
#include "vos_thread.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************************************************************
 * DEFINES
 */

    /* The VOS version can be predefined as CFLAG   */
#ifndef VOS_VERSION
#define VOS_VERSION            3u
#define VOS_RELEASE            0u /* 399: Socket abstraction added, vos_select(), highDesc is NOT anymore incremented in call */
#define VOS_UPDATE             0u
#define VOS_EVOLUTION          1u
#endif

struct VOS_MUTEX
{
    UINT32          magicNo;
    SEM_ID          mutexId;
};

struct VOS_SEMA
{
    SEM_ID          semaphore;
};

struct VOS_SHRD
{
    INT32   fd;                     /* File Descriptor */
    CHAR8   *sharedMemoryName;      /* shared Memory Name */
    UINT32  size;
    UINT8   *area;
    BOOL8   created;
#if defined(VOS_VXWORKS_SHARED_MMAP) && !defined(VOS_VXWORKS_NO_SHM)
    dev_t   device;
    ino_t   inode;
#endif
    struct VOS_SHRD *next;
};

VOS_ERR_T   vos_mutexLocalCreate (struct VOS_MUTEX *pMutex);
void        vos_mutexLocalDelete (struct VOS_MUTEX *pMutex);

#if (((_POSIX_C_SOURCE >= 200112L || _XOPEN_SOURCE >= 600) && !_GNU_SOURCE) || __APPLE__)
#   define STRING_ERR(pStrBuf)  (void)strerror_r(errno, pStrBuf, VOS_MAX_ERR_STR_SIZE);
#else
#   define STRING_ERR(pStrBuf)                                      \
    {                                                               \
        strncpy(buff, strerror(errno), VOS_MAX_ERR_STR_SIZE - 1);   \
        buff[VOS_MAX_ERR_STR_SIZE - 1] = '\0';                      \
    }
#endif

#ifdef __cplusplus
}
#endif

#endif /* VOS_PRIVATE_H */
