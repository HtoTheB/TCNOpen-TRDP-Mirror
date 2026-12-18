/**********************************************************************************************************************/
/**
 * @file            posix/vos_shared_mem.c
 *
 * @brief           Shared Memory functions
 *
 * @details         OS abstraction of Shared memory access and control
 *
 * @note            Project: TCNOpen TRDP prototype stack
 *
 * @author          Kazumasa Aiba, TOSHIBA
 *
 * @remarks This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
 *          If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *          Copyright TOSHIBA, Japan, and others 2013.
 *          Copyright Alstom SA or its subsidiaries and others, 2013-2026. All rights reserved.
 */
 /*
 * $Id: vos_shared_mem.c 2523 2026-12-18 08:13:21Z b-scherer $
 *
 *      BS 2026-12-18: Ticket #493 Fix POSIX shared memory lifecycle and resource management
 *      SB 2021-08-09: Lint warnings
 *      BL 2019-06-11: Ticket #259: Shared memory name fixed
 *      BL 2018-06-20: Ticket #184: Building with VS 2015: WIN64 and Windows threads (SOCKET instead of INT32)
 *      BL 2018-05-03: Ticket #193 Unused parameter warnings
 *      BL 2016-07-06: Ticket #122 64Bit compatibility (+ compiler warnings)
 */

#ifndef POSIX
#error \
    "You are trying to compile the POSIX implementation of vos_shared_mem.c - either define POSIX or exclude this file!"
#endif

/***********************************************************************************************************************
 * INCLUDES
 */

#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include <errno.h>
#include <string.h>
#include <fcntl.h>

#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "vos_types.h"
#include "vos_mem.h"
#include "vos_utils.h"
#include "vos_private.h"
#include "vos_shared_mem.h"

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

static VOS_ERR_T sharedMemError(const CHAR8 *operation, int error)
{
    vos_printLog(VOS_LOG_ERROR, "Shared Memory %s failed: %d\n", operation, error);
    return error == ENOMEM ? VOS_MEM_ERR : VOS_UNKNOWN_ERR;
}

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
 *  @retval         VOS_UNKNOWN_ERR    operating-system or invalid object error
 */
EXT_DECL VOS_ERR_T vos_sharedOpen (
    const CHAR8 *pKey,
    VOS_SHRD_T  *pHandle,
    UINT8       **ppMemoryArea,
    UINT32      *pSize)
{
    VOS_SHRD_T handle = NULL;
    struct stat info;
    size_t nameSize;
    void *area = MAP_FAILED;
    int fd = -1;
    BOOL8 created = FALSE;
    VOS_ERR_T ret = VOS_UNKNOWN_ERR;

    if (pKey == NULL || pHandle == NULL || ppMemoryArea == NULL || pSize == NULL || *pSize == 0u)
    {
        vos_printLogStr(VOS_LOG_ERROR, "Shared Memory invalid parameter\n");
        return VOS_PARAM_ERR;
    }
    *pHandle = NULL;
    *ppMemoryArea = NULL;
    nameSize = strlen(pKey) + 1u;
    if (nameSize > UINT32_MAX || (uintmax_t)(off_t)*pSize != (uintmax_t)*pSize)
    {
        vos_printLogStr(VOS_LOG_ERROR, "Shared Memory invalid name or size\n");
        return VOS_PARAM_ERR;
    }

    handle = (VOS_SHRD_T) vos_memAlloc(sizeof(struct VOS_SHRD));
    if (handle == NULL)
    {
        vos_printLogStr(VOS_LOG_ERROR, "Shared Memory handle allocation failed\n");
        return VOS_MEM_ERR;
    }
    handle->sharedMemoryName = NULL;
    handle->sharedMemoryName = (CHAR8 *) vos_memAlloc((UINT32) nameSize);
    if (handle->sharedMemoryName == NULL)
    {
        vos_printLogStr(VOS_LOG_ERROR, "Shared Memory name allocation failed\n");
        ret = VOS_MEM_ERR;
        goto fail;
    }
    memcpy(handle->sharedMemoryName, pKey, nameSize);

    fd = shm_open(pKey, O_CREAT | O_EXCL | O_RDWR, 0666);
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
        fd = shm_open(pKey, O_RDWR, 0666);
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
    if (info.st_size <= 0 || (uintmax_t)info.st_size > UINT32_MAX)
    {
        vos_printLogStr(VOS_LOG_ERROR, "Shared Memory invalid or uninitialized size\n");
        goto fail;
    }
    area = mmap(NULL, (size_t)info.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (area == MAP_FAILED)
    {
        ret = sharedMemError("mapping", errno);
        goto fail;
    }
    if (area == NULL)
    {
        vos_printLogStr(VOS_LOG_ERROR, "Shared Memory mapping returned NULL\n");
        goto fail;
    }

    handle->fd = fd;
    handle->size = (UINT32) info.st_size;
    handle->area = (UINT8 *) area;
    handle->created = created;
    *pSize = handle->size;
    *ppMemoryArea = handle->area;
    *pHandle = handle;
    return VOS_NO_ERR;

fail:
    if (area != MAP_FAILED && munmap(area, (size_t)info.st_size) == -1)
    {
        (void) sharedMemError("unmap", errno);
    }
    if (fd != -1 && close(fd) == -1)
    {
        (void) sharedMemError("file close", errno);
    }
    if (created && shm_unlink(pKey) == -1)
    {
        (void) sharedMemError("unlink", errno);
    }
    if (handle->sharedMemoryName != NULL)
    {
        vos_memFree(handle->sharedMemoryName);
    }
    vos_memFree(handle);
    return ret;
}

/**********************************************************************************************************************/
/** Close connection to the shared memory area.
 *  If the area was created by the calling process, the area will be closed (freed). If the area was attached,
 *  it will be detached.
 *    This function is not available in each target implementation.
 *
 *  @param[in]      handle             Returned handle
 *  @param[in]      pMemoryArea        Pointer to memory area
 *  @retval         VOS_NO_ERR         no error
 *  @retval         VOS_MEM_ERR        no memory available
 *  @retval         VOS_PARAM_ERR      invalid parameter
 *  @retval         VOS_UNKNOWN_ERR    operating-system cleanup error
 */

EXT_DECL VOS_ERR_T vos_sharedClose (
    VOS_SHRD_T  handle,
    const UINT8 *pMemoryArea)
{
    VOS_ERR_T ret = VOS_NO_ERR;
    VOS_ERR_T error;

    if (handle == NULL || pMemoryArea == NULL || pMemoryArea != handle->area)
    {
        vos_printLogStr(VOS_LOG_ERROR, "Shared Memory invalid close parameter\n");
        return VOS_PARAM_ERR;
    }
    if (munmap(handle->area, handle->size) == -1)
    {
        ret = sharedMemError("unmap", errno);
    }
    if (close(handle->fd) == -1)
    {
        error = sharedMemError("file close", errno);
        if (ret == VOS_NO_ERR)
        {
            ret = error;
        }
    }
    if (handle->created && shm_unlink(handle->sharedMemoryName) == -1)
    {
        error = sharedMemError("unlink", errno);
        if (ret == VOS_NO_ERR)
        {
            ret = error;
        }
    }
    vos_memFree(handle->sharedMemoryName);
    vos_memFree(handle);
    return ret;
}
