/******************************************************************************/
/**
 * @file            mdreceive.h
 *
 * @brief           Includes for TRDP MD receive functionality
 *
 * @note            Project: TCNOpen TRDP prototype stack
 *
 * @author          Benjamin Scherer, Alstom Transportation Germany GmbH
 *
 * @remarks This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. 
 *          If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *          Copyright Alstom SA or its subsidiaries and others, 2013-2023. All rights reserved.
 *
 * $Id: mdreceive.h 2501 2026-12-02 13:31:35Z b-scherer $
 *
 */

#include "vos_types.h"

#if (defined (WIN32) || defined (WIN64))
#pragma pack(push, 1)
#endif

typedef struct
{
    UINT32  sequenceCounter;                    /**< Unique counter (autom incremented)                     */
    UINT16  protocolVersion;                    /**< fix value for compatibility                            */
    UINT16  msgType;                            /**< of datagram: Mn, Mr, Mp, Mq, Mc or Me                  */
    UINT32  comId;                              /**< set by user: unique id                                 */
    UINT32  etbTopoCnt;                         /**< set by user: ETB to use, '0' for consist local traffic */
    UINT32  opTrnTopoCnt;                       /**< set by user: direction/side critical, '0' if ignored   */
    UINT32  datasetLength;                      /**< defined by user: length of data to transmit            */
    INT32   replyStatus;                        /**< 0 = OK                                                 */
    UINT8   sessionID[16u];                     /**< UUID as a byte stream                                  */
    UINT32  replyTimeout;                       /**< in us                                                  */
    UINT8   sourceURI[32u];                     /**< User part of URI                                       */
    UINT8   destinationURI[32u];                /**< User part of URI                                       */
    UINT32  frameCheckSum;                      /**< CRC32 of header                                        */
} GNU_PACKED MD_HEADER_T;

#if (defined (WIN32) || defined (WIN64))
#pragma pack(pop)
#endif
