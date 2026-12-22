/**********************************************************************************************************************/
/**
 * @file            vxworks/vos_shared_mem.c
 *
 * @brief           Shared Memory functions
 *
 * @details         OS abstraction of Shared memory access and control
 *
 * @note            Project: TCNOpen TRDP prototype stack
 *
 * @author          Christoph Schneider, Bombardier Transportationt GmbH
 *
 * @remarks This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. 
 *          If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *          Copyright Alstom SA or its subsidiaries and others, 2013-2026. All rights reserved.
 */
 /*
 * $Id: vos_shared_mem.c 2528 2026-12-22 15:07:24Z b-scherer $
 *
 *      BS 2026-12-22: Ticket #495 Fix VxWorks POSIX shared-memory lifecycle and add optional shared-mapping management
 *      BS 2026-12-21: Ticket #494 Make POSIX shared memory optional for VxWorks
 *      MM 2023-10-09: Ticket #442 Adaption for VxWorks 23.03
 *      MM 2021-03-05: Ticket #360 Adaption for VxWorks7
 *      BL 2018-03-22: Ticket #192 Compiler warnings on Windows (minGW)
 */

#ifndef VXWORKS
#error \
    "You are trying to compile the VXWORKS implementation of vos_shared_mem.c - either define VXWORKS or exclude this file!"
#endif

/***********************************************************************************************************************
 * INCLUDES
 */

#include "vos_shared_mem.h"
#include "vos_types.h"

#ifndef VOS_VXWORKS_NO_SHM

#include "vos_mem.h"
#include "vos_utils.h"
#include "vos_private.h"

#include <vxWorks.h>
#include <stat.h>
#include <sys/mman.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>

/* VOS_VXWORKS_SHARED_MMAP is an opt-in workaround for shared kernel mappings.
 * It tracks only VOS mappings; VOS_VXWORKS_NO_SHM takes precedence. */
#endif



/***********************************************************************************************************************
 * DEFINITIONS
 */


/***********************************************************************************************************************
 *  LOCALS
 */


/***********************************************************************************************************************
 * GLOBAL FUNCTIONS
 */


/**********************************************************************************************************************/
/*    Shared memory
                                                                                                               */
/**********************************************************************************************************************/

#ifndef VOS_VXWORKS_NO_SHM
static pthread_once_t sharedMemOnce = PTHREAD_ONCE_INIT;
static pthread_mutex_t sharedMemMutex;
static int sharedMemMutexInitError = 0;
static int sharedMemFailed = 0;
static VOS_SHRD_T sharedMemHandles = NULL;

/* The flag remains accessible even when mutex ownership is unknown. */
static int sharedMemIsFailed(void)
{
    return __sync_val_compare_and_swap(&sharedMemFailed, 0, 0);
}

static void sharedMemMarkFailed(void)
{
    (void)__sync_lock_test_and_set(&sharedMemFailed, 1);
}

static void sharedMemInit(void)
{
    sharedMemMutexInitError = pthread_mutex_init(&sharedMemMutex, NULL);
}

static VOS_ERR_T sharedMemLock(void)
{
    int error;
    if (sharedMemIsFailed())
    {
        return VOS_MUTEX_ERR;
    }
    error = pthread_once(&sharedMemOnce, sharedMemInit);
    if (error == 0)
    {
        error = sharedMemMutexInitError;
    }
    if (error == 0)
    {
        error = pthread_mutex_lock(&sharedMemMutex);
    }
    if (error != 0)
    {
        sharedMemMarkFailed();
        vos_printLog(VOS_LOG_ERROR, "Shared Memory mutex lock failed: %d\n", error);
        return VOS_MUTEX_ERR;
    }
    if (sharedMemIsFailed())
    {
        error = pthread_mutex_unlock(&sharedMemMutex);
        if (error != 0)
        {
            vos_printLog(VOS_LOG_ERROR, "Shared Memory mutex unlock failed: %d\n", error);
        }
        return VOS_MUTEX_ERR;
    }
    return VOS_NO_ERR;
}

static VOS_ERR_T sharedMemUnlock(void)
{
    int error = pthread_mutex_unlock(&sharedMemMutex);
    if (error != 0)
    {
        sharedMemMarkFailed();
        vos_printLog(VOS_LOG_ERROR, "Shared Memory mutex unlock failed: %d\n", error);
        return VOS_MUTEX_ERR;
    }
    return VOS_NO_ERR;
}

static VOS_ERR_T sharedMemError(const CHAR8 *operation, int error)
{
    vos_printLog(VOS_LOG_ERROR, "Shared Memory %s failed: %d\n", operation, error);
    return error == ENOMEM ? VOS_MEM_ERR : VOS_UNKNOWN_ERR;
}
#endif

/**********************************************************************************************************************/
/** Create a shared memory area or attach to existing one.
 *  The first call with the a specified key will create a shared memory area with the supplied size and will return
 *  a handle and a pointer to that area. If the area already exists, the area will be attached.
 *    This function is not available in each target implementation.
 *
 *  @param[in]      pKey               Unique identifier (file name)
 *  @param[out]     pHandle            Pointer to returned handle
 *  @param[out]     ppMemoryArea       Pointer to pointer to memory area
 *  @param[in,out]  pSize              Pointer to size of area to allocate, on return actual size after attach
 *  @retval         VOS_NO_ERR         no error
 *  @retval         VOS_MEM_ERR        no memory available
 *  @retval         VOS_PARAM_ERR      invalid parameter
 *  @retval         VOS_MUTEX_ERR      synchronization error; resources may remain allocated
 *  @retval         VOS_UNKNOWN_ERR    operating-system or invalid object error
 */

EXT_DECL VOS_ERR_T vos_sharedOpen (
    const CHAR8 *pKey,
    VOS_SHRD_T  *pHandle,
    UINT8       * *ppMemoryArea,
    UINT32      *pSize)
{
#ifdef VOS_VXWORKS_NO_SHM
    (void)pKey;

    if (pHandle != NULL)
    {
        *pHandle = NULL;
    }

    if (ppMemoryArea != NULL)
    {
        *ppMemoryArea = NULL;
    }

    if (pSize != NULL)
    {
        *pSize = 0u;
    }

    return VOS_UNKNOWN_ERR;
#else
    VOS_SHRD_T handle = NULL;
#ifdef VOS_VXWORKS_SHARED_MMAP
    VOS_SHRD_T current;
#endif
    struct stat info;
    size_t nameSize;
    void *area = MAP_FAILED;
    int fd = -1;
    BOOL8 created = FALSE;
    BOOL8 mapped = FALSE;
    VOS_ERR_T ret = VOS_UNKNOWN_ERR;

    if (pKey == NULL || pHandle == NULL || ppMemoryArea == NULL || pSize == NULL || *pSize == 0u)
    {
        vos_printLogStr(VOS_LOG_ERROR, "Shared Memory invalid parameter\n");
        return VOS_PARAM_ERR;
    }
    *pHandle = NULL;
    *ppMemoryArea = NULL;
    if (sharedMemIsFailed())
    {
        return VOS_MUTEX_ERR;
    }
    nameSize = strlen(pKey);
    if (nameSize >= (size_t)(UINT32)~0u || (UINT64)(off_t)*pSize != (UINT64)*pSize)
    {
        vos_printLogStr(VOS_LOG_ERROR, "Shared Memory invalid name or size\n");
        return VOS_PARAM_ERR;
    }
    nameSize++;

    handle = (VOS_SHRD_T) vos_memAlloc(sizeof(struct VOS_SHRD));
    if (handle == NULL)
    {
        vos_printLogStr(VOS_LOG_ERROR, "Shared Memory handle allocation failed\n");
        return VOS_MEM_ERR;
    }
    handle->sharedMemoryName = NULL;
    handle->sharedMemoryName = (CHAR8 *) vos_memAlloc((UINT32)nameSize);
    if (handle->sharedMemoryName == NULL)
    {
        vos_printLogStr(VOS_LOG_ERROR, "Shared Memory name allocation failed\n");
        ret = VOS_MEM_ERR;
        goto freeHandle;
    }
    memcpy(handle->sharedMemoryName, pKey, nameSize);

    ret = sharedMemLock();
    if (ret != VOS_NO_ERR)
    {
        goto freeHandle;
    }
    ret = VOS_UNKNOWN_ERR;
    fd = shm_open(pKey, O_CREAT | O_EXCL | O_RDWR, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH);
    if (fd >= 0)
    {
        created = TRUE;
        if (ftruncate(fd, (off_t)*pSize) == -1)
        {
            ret = sharedMemError("sizing", errno);
            goto fail;
        }
    }
    else if (errno == EEXIST)
    {
        fd = shm_open(pKey, O_RDWR, 0);
    }
    if (fd == -1)
    {
        ret = sharedMemError("open", errno);
        goto fail;
    }
    if (fstat(fd, &info) == -1)
    {
        ret = sharedMemError("stat", errno);
        goto fail;
    }
    if (info.st_size <= 0 || (UINT64)info.st_size > (UINT64)(UINT32)~0u)
    {
        vos_printLogStr(VOS_LOG_ERROR, "Shared Memory invalid or uninitialized size\n");
        goto fail;
    }
#ifdef VOS_VXWORKS_SHARED_MMAP
    for (current = sharedMemHandles; current != NULL; current = current->next)
    {
        if (current->device == info.st_dev && current->inode == info.st_ino)
        {
            if (current->size != (UINT32)info.st_size)
            {
                vos_printLogStr(VOS_LOG_ERROR, "Shared Memory mapping size conflict\n");
                goto fail;
            }
            area = current->area;
            break;
        }
    }
    if (current == NULL)
#endif
    {
        area = mmap(NULL, (size_t)info.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (area != MAP_FAILED)
        {
            mapped = TRUE;
        }
    }
    if (area == MAP_FAILED)
    {
        ret = sharedMemError("mapping", errno);
        goto fail;
    }
#ifdef VOS_VXWORKS_SHARED_MMAP
    if (mapped)
    {
        for (current = sharedMemHandles; current != NULL; current = current->next)
        {
            if (current->area == area)
            {
                /* The returned mapping may alias an existing one; do not unmap it. */
                vos_printLogStr(VOS_LOG_ERROR, "Shared Memory mapping address conflict\n");
                handle->fd = fd;
                handle->size = (UINT32)info.st_size;
                handle->area = (UINT8 *)area;
                handle->created = created;
                handle->device = info.st_dev;
                handle->inode = info.st_ino;
                handle->next = sharedMemHandles;
                sharedMemHandles = handle;
                sharedMemMarkFailed();
                if (sharedMemUnlock() != VOS_NO_ERR)
                {
                    return VOS_MUTEX_ERR;
                }
                return VOS_UNKNOWN_ERR;
            }
        }
    }
#endif
    if (area == NULL)
    {
        vos_printLogStr(VOS_LOG_ERROR, "Shared Memory mapping returned NULL\n");
        goto fail;
    }

    handle->fd = fd;
    handle->size = (UINT32)info.st_size;
    handle->area = (UINT8 *)area;
    handle->created = created;
#ifdef VOS_VXWORKS_SHARED_MMAP
    handle->device = info.st_dev;
    handle->inode = info.st_ino;
#endif
    handle->next = sharedMemHandles;
    sharedMemHandles = handle;
    if (sharedMemUnlock() != VOS_NO_ERR)
    {
        return VOS_MUTEX_ERR;
    }
    *pSize = handle->size;
    *ppMemoryArea = handle->area;
    *pHandle = handle;
    return VOS_NO_ERR;

fail:
    if (mapped && munmap(area, (size_t)info.st_size) == -1)
    {
        (void)sharedMemError("unmap", errno);
    }
    if (fd != -1 && close(fd) == -1)
    {
        (void)sharedMemError("file close", errno);
    }
    if (created && shm_unlink(pKey) == -1)
    {
        (void)sharedMemError("unlink", errno);
    }
    if (sharedMemUnlock() != VOS_NO_ERR)
    {
        ret = VOS_MUTEX_ERR;
    }
freeHandle:
    if (handle->sharedMemoryName != NULL)
    {
        vos_memFree(handle->sharedMemoryName);
    }
    vos_memFree(handle);
    return ret;
#endif
}

/**********************************************************************************************************************/
/** Close connection to the shared memory area.
 *  If the area was created by the calling process, the area will be closed (freed). If the area was attached,
 *  it will be detached.
 *  A valid handle and matching mapping are consumed once cleanup begins, even
 *  if an OS cleanup operation or the subsequent mutex unlock fails.
 *  If unlocking fails, detached bookkeeping remains allocated because mutex
 *  ownership is unknown.
 *    This function is not available in each target implementation.
 *
 *  @param[in]      handle             Returned handle
 *  @param[in]      pMemoryArea        Pointer to memory area
 *  @retval         VOS_NO_ERR         no error
 *  @retval         VOS_MEM_ERR        no memory available
 *  @retval         VOS_PARAM_ERR      invalid parameter
 *  @retval         VOS_MUTEX_ERR      synchronization error
 *  @retval         VOS_UNKNOWN_ERR    operating-system cleanup error or unavailable feature
 */
EXT_DECL VOS_ERR_T vos_sharedClose (
    VOS_SHRD_T  handle,
    const UINT8 *pMemoryArea)
{
#ifdef VOS_VXWORKS_NO_SHM
    (void)handle;
    (void)pMemoryArea;

    return VOS_UNKNOWN_ERR;
#else
    VOS_ERR_T ret = VOS_NO_ERR;
    VOS_ERR_T error;
    VOS_ERR_T unlockRet;
    int unmapError = -1;
    int closeError = -1;
    int unlinkError = -1;
#ifdef VOS_VXWORKS_SHARED_MMAP
    VOS_SHRD_T current;
#endif
    VOS_SHRD_T *link;

    if (handle == NULL || pMemoryArea == NULL)
    {
        vos_printLogStr(VOS_LOG_ERROR, "Shared Memory invalid close parameter\n");
        return VOS_PARAM_ERR;
    }
    ret = sharedMemLock();
    if (ret != VOS_NO_ERR)
    {
        return ret;
    }
    link = &sharedMemHandles;
    while (*link != NULL && *link != handle)
    {
        link = &(*link)->next;
    }
    if (*link == NULL || pMemoryArea != handle->area)
    {
        ret = sharedMemUnlock();
        vos_printLogStr(VOS_LOG_ERROR, "Shared Memory invalid close parameter\n");
        return ret == VOS_NO_ERR ? VOS_PARAM_ERR : ret;
    }
    *link = handle->next;
#ifdef VOS_VXWORKS_SHARED_MMAP
    for (current = sharedMemHandles; current != NULL; current = current->next)
    {
        if (current->device == handle->device && current->inode == handle->inode &&
            current->area == handle->area && current->size == handle->size)
        {
            break;
        }
    }
    if (current == NULL && munmap(handle->area, handle->size) == -1)
#else
    if (munmap(handle->area, handle->size) == -1)
#endif
    {
        unmapError = errno;
    }
    if (close(handle->fd) == -1)
    {
        closeError = errno;
    }
    /* An externally replaced name can refer to a different object by now. */
    if (handle->created && shm_unlink(handle->sharedMemoryName) == -1)
    {
        unlinkError = errno;
    }
    unlockRet = sharedMemUnlock();
    if (unmapError != -1)
    {
        ret = sharedMemError("unmap", unmapError);
    }
    if (closeError != -1)
    {
        error = sharedMemError("file close", closeError);
        if (ret == VOS_NO_ERR)
        {
            ret = error;
        }
    }
    if (unlinkError != -1)
    {
        error = sharedMemError("unlink", unlinkError);
        if (ret == VOS_NO_ERR)
        {
            ret = error;
        }
    }
    if (unlockRet != VOS_NO_ERR)
    {
        /* Mutex ownership is unknown; retain the detached bookkeeping. */
        ret = VOS_MUTEX_ERR;
    }
    else
    {
        vos_memFree(handle->sharedMemoryName);
        vos_memFree(handle);
    }
    return ret;
#endif
}
