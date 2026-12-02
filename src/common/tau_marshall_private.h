/**********************************************************************************************************************/
/**
 * @file            tau_marshall_private.h
 *
 * @brief           Internal marshalling and unmarshalling utilities for TRDP
 *
 * @details         TRDP internal type definitions
 *
 * @note            Project: TCNOpen TRDP prototype stack
 *
 * @author          Benjamin Scherer, Alstom Transportation Germany GmbH
 *
 * @remarks This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
 *          If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *          Copyright Alstom SA or its subsidiaries and others, 2013-2026. All rights reserved.
 */
/*
 * $Id: tau_marshall_private.h 2499 2026-12-02 12:37:29Z b-scherer $
 *
 *     BS 2026-10-12: Ticket #481 Initial version
 * 
 */

#ifndef TAU_MARSHALL_PRIVATE_H
#define TAU_MARSHALL_PRIVATE_H

#include <stddef.h>
#include <stdint.h>
#include "vos_types.h"

static INLINE BOOL8 tau_unmarshallHasDestinationSpace (
    size_t remainingBytes,
    UINT32 noOfItems,
    size_t elementWidth)
{
    return (BOOL8) (elementWidth != 0u
                   && noOfItems <= remainingBytes / elementWidth);
}

static INLINE BOOL8 tau_unmarshallAddressSpan (
    uintptr_t start,
    uintptr_t end,
    size_t *pSpan)
{
    if (start > end || end - start > (size_t)-1)
    {
        return FALSE;
    }
    *pSpan = (size_t)(end - start);
    return TRUE;
}

static INLINE BOOL8 tau_unmarshallReserveDestination (
    size_t capacity,
    size_t *pOffset,
    UINT32 count,
    size_t width)
{
    if (*pOffset > capacity
        || !tau_unmarshallHasDestinationSpace(capacity - *pOffset, count, width))
    {
        return FALSE;
    }
    *pOffset += (size_t)count * width;
    return TRUE;
}

static INLINE BOOL8 tau_unmarshallAlignDestination (
    uintptr_t base,
    size_t capacity,
    size_t *pOffset,
    size_t alignment)
{
    uintptr_t address;
    size_t remainder;
    size_t padding;

    if (alignment == 0u || *pOffset > capacity || *pOffset > UINTPTR_MAX - base)
    {
        return FALSE;
    }
    address = base + (uintptr_t)*pOffset;
    remainder = (size_t)(address % alignment);
    padding = (remainder == 0u) ? 0u : alignment - remainder;
    if (padding > capacity - *pOffset || padding > UINTPTR_MAX - address)
    {
        return FALSE;
    }
    *pOffset += padding;
    return TRUE;
}

#endif