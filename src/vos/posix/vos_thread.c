/**********************************************************************************************************************/
/**
 * @file            posix/vos_thread.c
 *
 * @brief           Multitasking functions
 *
 * @details         OS abstraction of thread-handling functions
 *
 * @note            Project: TCNOpen TRDP prototype stack
 *
 * @author          Bernd Loehr, NewTec GmbH
 *
 * @remarks This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
 *          If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *          Copyright Alstom SA or its subsidiaries and others, 2013-2023. All rights reserved.
 *
 * $Id: vos_thread.c 2515 2026-12-10 13:04:56Z b-scherer $
 *
 *      BS 2026-12-10: Ticket #489 Fix macOS timing emulation in POSIX VOS
 *      BS 2026-12-10: Ticket #488 Fix POSIX cyclic thread scheduling and time handling
 *     AHW 2024-03-22: Ticket #445 Fix and improve QNX support 
 *     AHW 2024-02-07: Ticket #447 Wrong errno handling in vos_threadDelay() function
 *      PL 2023-10-05: Ticket #439 Date Time dependency of publishing PD telegrams Multicast.
 *      PL 2023-04-19: Ticket #430 PC Lint Analysis and Fix
 *     CWE 2023-03-28: Ticket #342 Updating TSN / VLAN / RT-thread code
 *     CWE 2023-02-27: switch semaphore-wait to use CLOCK_MONOTONIC, available since glibc 2.30 through sem_clockwait()
 *     AHW 2023-02-21: Lint warnings
 *     AHW 2023-01-10: Ticket #405 Problem with GLIBC > 2.34
 *     CEW 2023-01-09: Ticket #408: thread-safe localtime - but be aware of static pTimeString
 *      CK 2023-01-03: Ticket #403: Mutexes now honour PTHREAD_PRIO_INHERIT protocol
 *      SB 2021-08-09: Lint warnings
 *      BL 2020-11-03: Ticket #345: Blocked indefinitely in the nanosleep() call
 *      BL 2020-07-29: Ticket #303: UUID creation... #warning if uuid not used
 *      BL 2020-07-27: Ticket #333: Insufficient memory allocation in posix vos_semaCreate
 *      BL 2019-12-06: Ticket #303: UUID creation does not always conform to standard
 *      BL 2019-08-19: LINT warnings
 *      BL 2019-08-12: Ticket #274 Cyclic thread parameters must not use stack
 *      BL 2019-08-02: SCHEDULE_DEADLINE option: interval * 1000 (-> nanosec)
 *      BL 2019-06-11: Possible NULL pointer access
 *      BL 2019-04-05: QNX monotonic time for semaphore; unused code removed
 *      BL 2019-03-21: RTE version++
 *      BL 2019-02-19: RTE version
 *      BL 2018-06-25: Ticket #202: vos_mutexTrylock return value
 *      BL 2018-05-03: Ticket #194: Platform independent format specifiers in vos_printLog
 *      BL 2018-04-18: Ticket #195: Invalid thread handle (SEGFAULT)
 *      BL 2017-05-22: Ticket #122: Addendum for 64Bit compatibility (VOS_TIME_T -> VOS_TIMEVAL_T)
 *      BL 2017-05-08: Compiler warnings, doxygen comment errors
 *      BL 2017-02-10: Ticket #142: Compiler warnings / MISRA-C 2012 issues
 *      BL 2017-02-08: Stacksize computation enhanced
 *      BL 2016-07-06: Ticket #122 64Bit compatibility (+ compiler warnings)
 */

#ifndef POSIX
#error \
    "You are trying to compile the POSIX implementation of vos_thread.c - either define POSIX or exclude this file!"
#endif

/***********************************************************************************************************************
 * INCLUDES
 */

#include <stdint.h>
#include <unistd.h>
#include <errno.h>
#include <sys/time.h>
#include <limits.h>
#include <pthread.h>
#include <semaphore.h>
#include <sched.h>

#ifdef HAS_UUID
#ifdef __QNXNTO__
#include <uuid.h>
#else
#include <uuid/uuid.h>
#endif
#else
#warning "Using internal uuid-generation does not conform to standard!"
#include "vos_sock.h"
#endif

#include "vos_types.h"
#include "vos_thread.h"
#include "vos_mem.h"
#include "vos_utils.h"
#include "vos_private.h"

/***********************************************************************************************************************
 * DEFINITIONS
 */

#if ! defined(PTHREAD_MUTEX_RECURSIVE) && ! defined(__USE_UNIX98)     /*lint workaround for __USE_UNIX98: PTHREAD_MUTEX_RECURSIVE see: posix\usr\include\pthread.h */
#define PTHREAD_MUTEX_RECURSIVE  PTHREAD_MUTEX_RECURSIVE_NP
#endif

#define         cDefaultStackSize   (4u * (PTHREAD_STACK_MIN))  /* #405 */
const UINT32    cMutextMagic        = 0x1234FEDCu;

int             vosThreadInitialised = FALSE;

#if defined(SCHED_DEADLINE) && defined(RT_THREADS)

/* glibc >= 2.41 declares struct sched_attr, SCHED_DEADLINE and sched_setattr()/sched_getattr() under _GNU_SOURCE.
   In that case the local fallback below must not be compiled. */
#if defined(__GLIBC__) && defined(__USE_GNU)
#if __GLIBC_PREREQ(2, 41)
#define VOS_SCHED_ATTR_FROM_LIBC
#endif
#endif

#ifndef VOS_SCHED_ATTR_FROM_LIBC

/* __NR_sched_setattr number */
#ifndef __NR_sched_setattr
#ifdef __x86_64__
#define __NR_sched_setattr  314
#endif

#ifdef __i386__
#define __NR_sched_setattr  351
#endif

#ifdef __arm__
#define __NR_sched_setattr  380
#endif

#ifdef __aarch64__
#define __NR_sched_setattr  274
#endif
#endif

/* __NR_sched_getattr number */
#ifndef __NR_sched_getattr
#ifdef __x86_64__
#define __NR_sched_getattr  315
#endif

#ifdef __i386__
#define __NR_sched_getattr  352
#endif

#ifdef __arm__
#define __NR_sched_getattr  381
#endif

#ifdef __aarch64__
#define __NR_sched_getattr  275
#endif
#endif

/* Linux scheduler definitions */
struct sched_attr
{
    uint32_t    size;           /* Size of this structure */
    uint32_t    sched_policy;   /* Policy (SCHED_*) */
    uint64_t    sched_flags;    /* Flags */
    int32_t     sched_nice;     /* Nice value (SCHED_OTHER, SCHED_BATCH) */
    uint32_t    sched_priority; /* Static priority (SCHED_FIFO, SCHED_RR) */
    /* Remaining fields are for SCHED_DEADLINE */
    uint64_t    sched_runtime;
    uint64_t    sched_deadline;
    uint64_t    sched_period;
};

int sched_setattr (pid_t                    pid,
                   const struct sched_attr  *attr,
                   unsigned int             flags)
{
    return syscall(__NR_sched_setattr, pid, attr, flags);
}

int sched_getattr (pid_t                pid,
                   struct sched_attr    *attr,
                   unsigned int         size,
                   unsigned int         flags)
{
    return syscall(__NR_sched_getattr, pid, attr, size, flags);
}

#endif /* !VOS_SCHED_ATTR_FROM_LIBC */
#endif

/***********************************************************************************************************************
 *  LOCALS
 */
#ifdef __APPLE__
static int  sSemCount = 1;

#define IV_1E9 1000000000

static int sem_timedwait (sem_t *sem, const struct timespec *abs_timeout)
{
    /* sem_timedwait() is not supported by DARWIN / Mac OS X!  */
    /* Polling replacement - only suitable for debugging/testing!!!
       abs_timeout is an absolute CLOCK_MONOTONIC time, as produced by vos_semaTake() on Apple.
       Polling interval is 10 ms, but a sleep never exceeds the remaining timeout.
       Requires macOS 10.12+ (clock_gettime() with CLOCK_MONOTONIC); no fallback for older versions. */
    struct timespec now;

    if (sem == NULL || abs_timeout == NULL || abs_timeout->tv_sec < 0 ||
        abs_timeout->tv_nsec < 0 || abs_timeout->tv_nsec >= IV_1E9)
    {
        errno = EINVAL;
        return -1;
    }

    for (;;)
    {
        time_t      secs;
        long long   remNs;
        useconds_t  sleepUs;

        if (sem_trywait(sem) == 0)
        {
            return 0;
        }
        if (errno != EAGAIN)
        {
            return -1;                  /* EINVAL, EBADF, ... */
        }
        if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
        {
            return -1;
        }
        if (now.tv_sec > abs_timeout->tv_sec ||
            (now.tv_sec == abs_timeout->tv_sec && now.tv_nsec >= abs_timeout->tv_nsec))
        {
            errno = ETIMEDOUT;
            return -1;
        }

        /* remaining time, capped to the 10 ms polling interval, rounded up to 1 us */
        secs    = abs_timeout->tv_sec - now.tv_sec;
        remNs   = (secs > 1) ? IV_1E9 : (long long) secs * IV_1E9 + (abs_timeout->tv_nsec - now.tv_nsec);
        sleepUs = (remNs >= 10000000LL) ? 10000u : (useconds_t) ((remNs + 999LL) / 1000LL);

        if (usleep(sleepUs) != 0)       /* cancellation point, errno (EINTR) preserved */
        {
            return -1;
        }
    }
}

#include <mach/mach_time.h>

#ifndef TIMER_ABSTIME
#  define TIMER_ABSTIME   0x01
#endif

/* Returns value * mul / div without intermediate overflow, saturated to UINT64_MAX (div != 0).
   mul and div come from mach_timebase_info() and are at most 2^32, so r * mul cannot overflow. */
static uint64_t darwin_scaleSat (uint64_t value, uint64_t mul, uint64_t div)
{
    uint64_t q = value / div;
    uint64_t r = value % div;
    uint64_t hi;
    uint64_t lo;

    if (q > UINT64_MAX / mul)
    {
        return UINT64_MAX;
    }
    hi = q * mul;
    lo = (r * mul) / div;
    return (hi > UINT64_MAX - lo) ? UINT64_MAX : hi + lo;
}

/* Validates the Mach timebase before it is used as a divisor. */
static int darwin_timebase (mach_timebase_info_data_t *pTb)
{
    return (mach_timebase_info(pTb) == KERN_SUCCESS) && (pTb->numer != 0u) && (pTb->denom != 0u);
}

/* Returns sec * 1e9 + nsec, saturated to UINT64_MAX. Requires sec >= 0 and 0 <= nsec < 1e9. */
static uint64_t darwin_tsToNs (time_t sec, long nsec)
{
    uint64_t s = (uint64_t) sec;

    if (s > (UINT64_MAX - (uint64_t) nsec) / IV_1E9)
    {
        return UINT64_MAX;
    }
    return s * IV_1E9 + (uint64_t) nsec;
}

/* MacOS and iOS have no implementation of clock_nanosleep(), for testing purposes we emulate this.
    Part of this code is taken from https://metacpan.org/source/ATOOMIC/Time-HiRes-1.9760/HiRes.xs
        (thanx to Douglas E. Wegscheid, Jarkko Hietaniemi, Andrew Main)
    Only CLOCK_MONOTONIC is supported. Deadlines are converted to mach_absolute_time() ticks at the
    point of the call, so the CLOCK_MONOTONIC and mach_absolute_time() origins are never mixed.
    mach_wait_until() is not a cancellation point: a pending cancel is acted on only after it returns,
    so the cancellation latency is up to the requested interval (up to ~1 s for 999999 us).
    Requires macOS 10.12+ (clock_gettime() with CLOCK_MONOTONIC); no fallback for older versions.
 */
static int clock_nanosleep (
    clockid_t clock_id, int flags,
    const struct timespec *rqtp,
    struct timespec *rmtp)
{
    mach_timebase_info_data_t tb;
    struct timespec now;
    uint64_t waitNs;
    uint64_t waitTicks;
    uint64_t nowTicks;
    uint64_t deadline;
    kern_return_t kr;

    if (clock_id != CLOCK_MONOTONIC || (flags & ~TIMER_ABSTIME) != 0 || rqtp == NULL ||
        rqtp->tv_sec < 0 || rqtp->tv_nsec < 0 || rqtp->tv_nsec >= IV_1E9 || !darwin_timebase(&tb))
    {
        return EINVAL;
    }

    if ((flags & TIMER_ABSTIME) != 0)
    {
        /* Remaining monotonic duration only; a deadline already in the past gives waitNs = 0. */
        if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
        {
            return errno;
        }
        if (rqtp->tv_sec < now.tv_sec || (rqtp->tv_sec == now.tv_sec && rqtp->tv_nsec <= now.tv_nsec))
        {
            waitNs = 0u;
        }
        else
        {
            time_t  sec  = rqtp->tv_sec - now.tv_sec;
            long    nsec = rqtp->tv_nsec - now.tv_nsec;

            if (nsec < 0)
            {
                sec--;
                nsec += IV_1E9;
            }
            waitNs = darwin_tsToNs(sec, nsec);
        }
    }
    else
    {
        waitNs = darwin_tsToNs(rqtp->tv_sec, rqtp->tv_nsec);
    }

    /* ns -> Mach ticks: ticks = ns * denom / numer */
    waitTicks = darwin_scaleSat(waitNs, tb.denom, tb.numer);
    nowTicks  = mach_absolute_time();
    deadline  = (waitTicks > UINT64_MAX - nowTicks) ? UINT64_MAX : nowTicks + waitTicks;

    kr = mach_wait_until(deadline);
    if (kr == KERN_SUCCESS)
    {
        return 0;
    }
    if (kr == KERN_ABORTED)
    {
        /* KERN_ABORTED is returned when the wait is aborted (thread_abort()), not for a POSIX signal:
           a signal does not end mach_wait_until(). The EINTR mapping only matches the POSIX retry contract.
           POSIX: rmtp is set only for an interrupted relative sleep; absolute sleeps leave it untouched. */
        if (rmtp != NULL && (flags & TIMER_ABSTIME) == 0)
        {
            uint64_t remNs;

            nowTicks = mach_absolute_time();
            /* Mach ticks -> ns: ns = ticks * numer / denom */
            remNs = darwin_scaleSat((deadline > nowTicks) ? deadline - nowTicks : 0u, tb.numer, tb.denom);
            rmtp->tv_sec  = (time_t) (remNs / IV_1E9);
            rmtp->tv_nsec = (long) (remNs % IV_1E9);
        }
        return EINTR;
    }
    return EINVAL;
}

#endif


/**********************************************************************************************************************/
/*  Threads
                                                                                                               */
/**********************************************************************************************************************/
/** Cyclic thread functions.
 *  Wrapper for cyclic threads. The thread function will be called cyclically with interval.
 *
 *  @param[in]      interval        Interval for cyclic threads in us (incl. runtime)
 *  @param[in]      pFunction       Pointer to the thread function
 *  @param[in]      pArguments      Pointer to the thread function parameters
 *  @retval         void
 */

#define NSECS_PER_USEC  1000u
#define USECS_PER_MSEC  1000u
#define MSECS_PER_SEC   1000u
#define NSECS_PER_SEC   1000000000uLL;

/* This define holds the max amount os seconds to get stored in 32bit holding micro seconds        */
/* It is the result when using the common time struct with tv_sec and tv_usec as on a 32 bit value */
/* so far 0..999999 gets used for the tv_usec field as per definition, then 0xFFF0BDC0 usec        */
/* are remaining to represent the seconds, which in turn give 0x10C5 seconds or in decimal 4293    */
#define MAXSEC_FOR_USECPRESENTATION  4293

#define VOS_NSEC_PER_SEC            1000000000ull
#define VOS_CYC_MIN_INTERVAL_NS     1000ull         /* 1 usec, documented VOS cyclic range */
#define VOS_CYC_MAX_INTERVAL_NS     999999000ull    /* 999999 usec */
#define VOS_CYC_MAX_INTERVAL_USEC   999999u

typedef struct
{
    const CHAR8         *pName;
    VOS_TIMEVAL_T       startTime;
    UINT32              interval;
    VOS_THREAD_FUNC_T   pFunction;
    void                *pArguments;
    VOS_THREAD_POLICY_T policy;
    BOOL8               hasStartTime;           /* NULL pStartTime means no constraint */
} VOS_THREAD_CYC_T;

#if defined(SCHED_DEADLINE) && defined(RT_THREADS)
/**********************************************************************************************************************/
/** Apply SCHED_DEADLINE to the calling cyclic thread: runtime = interval / 4, deadline = interval / 2, period = interval.
 *  Must be called from the new thread. The calling thread of vos_threadCreateSync() is not affected.
 *
 *  @param[in]      pName           Thread name (for logging)
 *  @param[in]      interval_ns     Cycle interval in nanoseconds
 *
 *  @retval         0               sched_setattr() succeeded
 *  @retval         non-zero        sched_setattr() failed
 */
static int vos_configureCyclicScheduling (
    const CHAR8     *pName,
    UINT64          interval_ns)
{
    struct sched_attr rt_attribs = { 0 };           /* Zero-init: all unused fields are 0 */
    int retCode;

    rt_attribs.size             = sizeof(struct sched_attr);
    rt_attribs.sched_policy     = SCHED_DEADLINE;
    rt_attribs.sched_runtime    = interval_ns / 4u;
    rt_attribs.sched_deadline   = interval_ns / 2u;
    rt_attribs.sched_period     = interval_ns;

    retCode = sched_setattr(0, &rt_attribs, 0);
    if (retCode != 0)
    {
        vos_printLog(VOS_LOG_ERROR,
                     "%s sched_setattr for SCHED_DEADLINE failed (Err: %d)\n",
                     pName,
                     (int)errno);
    }

    return retCode;
}
#endif

/* Timespec helpers (validated standalone, 293 checks). Used by both the TSN and the monotonic strategy. */
static UINT64 vos_tsMaxSec (void)
{
    return ((UINT64)1u << (sizeof(time_t) * CHAR_BIT - 1u)) - 1u;
}

static int vos_tsIsValid (
    const struct timespec   *pTs)
{
    return (pTs != NULL) &&
           ((time_t)-1 < (time_t)0) &&
           (sizeof(time_t) <= sizeof(UINT64)) &&
           (pTs->tv_sec >= 0) &&
           (pTs->tv_nsec >= 0) &&
           ((UINT64)pTs->tv_nsec < VOS_NSEC_PER_SEC);
}

static int vos_tsAddNs (
    struct timespec *pTs,
    UINT64          ns)
{
    UINT64 sumNsec;
    UINT64 sumSec;

    if (!vos_tsIsValid(pTs))
    {
        return -1;
    }
    sumNsec = (UINT64)pTs->tv_nsec + (ns % VOS_NSEC_PER_SEC);
    sumSec  = (ns / VOS_NSEC_PER_SEC) + (sumNsec / VOS_NSEC_PER_SEC);
    if (sumSec > vos_tsMaxSec() - (UINT64)pTs->tv_sec)
    {
        return -1;
    }
    pTs->tv_sec  += (time_t)sumSec;
    pTs->tv_nsec  = (long)(sumNsec % VOS_NSEC_PER_SEC);
    return 0;
}

/* Conservative: rejects any difference whose seconds part could overflow UINT64 when scaled to ns. */
static int vos_tsDiffNs (
    const struct timespec   *pA,
    const struct timespec   *pB,
    UINT64                  *pDiffNs)
{
    UINT64 secDiff;
    UINT64 diffNs;

    if (!vos_tsIsValid(pA) || !vos_tsIsValid(pB) || (pDiffNs == NULL) ||
        (pA->tv_sec < pB->tv_sec) || ((pA->tv_sec == pB->tv_sec) && (pA->tv_nsec < pB->tv_nsec)))
    {
        return -1;
    }
    secDiff = (UINT64)(pA->tv_sec - pB->tv_sec);
    if (secDiff > (((~(UINT64)0) - (VOS_NSEC_PER_SEC - 1u)) / VOS_NSEC_PER_SEC))
    {
        return -1;
    }
    diffNs = secDiff * VOS_NSEC_PER_SEC;
    if (pA->tv_nsec >= pB->tv_nsec)
    {
        diffNs += (UINT64)(pA->tv_nsec - pB->tv_nsec);
    }
    else
    {
        diffNs -= (UINT64)(pB->tv_nsec - pA->tv_nsec);
    }
    *pDiffNs = diffNs;
    return 0;
}

#ifdef TSN_SUPPORT
/* Distance to the next boundary of interval_ns since the Unix epoch. 0 when already on a boundary. */
static int vos_tsNsUntilBoundary (
    const struct timespec   *pTs,
    UINT64                  interval_ns,
    UINT64                  *pDistNs)
{
    UINT64 phase;

    if (!vos_tsIsValid(pTs) || (pDistNs == NULL) ||
        (interval_ns < VOS_CYC_MIN_INTERVAL_NS) || (interval_ns > VOS_CYC_MAX_INTERVAL_NS))
    {
        return -1;
    }
    phase = ((((UINT64)pTs->tv_sec % interval_ns) * (VOS_NSEC_PER_SEC % interval_ns)) % interval_ns
             + ((UINT64)pTs->tv_nsec % interval_ns)) % interval_ns;
    *pDistNs = (phase == 0u) ? 0u : (interval_ns - phase);
    return 0;
}
#endif

/* True if pA is strictly earlier than pB. */
static int vos_tsBefore (
    const struct timespec   *pA,
    const struct timespec   *pB)
{
    return (pA->tv_sec < pB->tv_sec) || ((pA->tv_sec == pB->tv_sec) && (pA->tv_nsec < pB->tv_nsec));
}

/* Reads a clock and logs the failing clock and errno. Returns -1 on failure. */
static int vos_cycReadClock (
    const CHAR8     *pName,
    clockid_t       clockId,
    struct timespec *pTs)
{
    if (clock_gettime(clockId, pTs) != 0)
    {
        vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: clock_gettime(%s) failed (Err:%d)\n", pName,
                     (clockId == CLOCK_REALTIME) ? "CLOCK_REALTIME" : "CLOCK_MONOTONIC", errno);
        return -1;
    }
    return 0;
}

/* Separates time ordering violations from arithmetic overflow or invalid timestamps. */
static int vos_cycCheckedDiffNs (
    const CHAR8             *pName,
    const CHAR8             *pWhat,
    const struct timespec   *pLater,
    const struct timespec   *pEarlier,
    UINT64                  *pDiffNs)
{
    if (vos_tsBefore(pLater, pEarlier))
    {
        vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: time ordering violated (%s)\n", pName, pWhat);
        return -1;
    }
    if (vos_tsDiffNs(pLater, pEarlier, pDiffNs) != 0)
    {
        vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: arithmetic overflow or invalid timestamp (%s)\n",
                     pName, pWhat);
        return -1;
    }
    return 0;
}

#ifdef TSN_SUPPORT
/* Monotonic midpoint of two reads, with the realtime sample taken between them. */
static int vos_cycSampleClocks (
    const CHAR8     *pName,
    struct timespec *pMonoMid,
    struct timespec *pReal)
{
    struct timespec mono0;
    struct timespec mono1;
    UINT64          half = 0u;

    if ((vos_cycReadClock(pName, CLOCK_MONOTONIC, &mono0) != 0) ||
        (vos_cycReadClock(pName, CLOCK_REALTIME, pReal) != 0) ||
        (vos_cycReadClock(pName, CLOCK_MONOTONIC, &mono1) != 0) ||
        (vos_cycCheckedDiffNs(pName, "monotonic sample pair", &mono1, &mono0, &half) != 0))
    {
        return -1;
    }
    *pMonoMid = mono0;
    if (vos_tsAddNs(pMonoMid, half / 2u) != 0)
    {
        vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: arithmetic overflow (monotonic midpoint)\n", pName);
        return -1;
    }
    return 0;
}
#endif

/* Computes the next absolute CLOCK_MONOTONIC activation.
 * Without TSN_SUPPORT: first activation is pStartTime if it is in the future, otherwise now + interval.
 *                      Later activations are grid points prev + k*interval, k minimal, strictly after now.
 * With TSN_SUPPORT:    first PTP boundary at or after the target (pStartTime or now), from a fresh clock
 *                      sample on every call. Missed cycles are skipped without catch-up.
 *
 *  @param[in]  pName        Thread name (for logging)
 *  @param[in]  pPrev        Previous activation, NULL for the first activation
 *  @param[in]  pStartTime   Lower bound for the first activation (CLOCK_MONOTONIC), NULL = none
 *  @param[in]  interval_ns  Cycle interval (1000..999999000 ns)
 *  @param[out] pActivation  Next absolute CLOCK_MONOTONIC activation
 *  @retval     0            success
 *  @retval     -1           clock failure, time ordering violation or arithmetic overflow (logged)
 */
static int vos_cycNextActivation (
    const CHAR8             *pName,
    const struct timespec   *pPrev,
    const struct timespec   *pStartTime,
    UINT64                  interval_ns,
    struct timespec         *pActivation)
{
#ifdef TSN_SUPPORT
    struct timespec monoMid;
    struct timespec real;
    struct timespec base;
    UINT64          gap  = 0u;
    UINT64          dist = 0u;

    if (vos_cycSampleClocks(pName, &monoMid, &real) != 0)
    {
        return -1;
    }
    if (pPrev == NULL)
    {
        base = (pStartTime != NULL) ? *pStartTime : monoMid;
    }
    else
    {
        base = *pPrev;
        if (vos_tsAddNs(&base, 1u) != 0)
        {
            vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: arithmetic overflow (previous activation)\n", pName);
            return -1;
        }
    }
    if (!vos_tsBefore(&monoMid, &base))
    {
        /* target is not strictly after now: take the first boundary after now, never catch up */
        base = monoMid;
        if (vos_tsAddNs(&base, 1u) != 0)
        {
            vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: arithmetic overflow (target)\n", pName);
            return -1;
        }
    }
    if (vos_cycCheckedDiffNs(pName, "PTP base", &base, &monoMid, &gap) != 0)
    {
        return -1;
    }
    if (vos_tsAddNs(&real, gap) != 0)                           /* realtime value that corresponds to base */
    {
        vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: arithmetic overflow (realtime phase)\n", pName);
        return -1;
    }
    if (vos_tsNsUntilBoundary(&real, interval_ns, &dist) != 0)
    {
        vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: invalid interval or realtime sample\n", pName);
        return -1;
    }
    *pActivation = base;
    if (vos_tsAddNs(pActivation, dist) != 0)
    {
        vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: arithmetic overflow (activation)\n", pName);
        return -1;
    }
    return 0;
#else
    struct timespec nowMono;
    UINT64          late = 0u;
    UINT64          k;

    if (vos_cycReadClock(pName, CLOCK_MONOTONIC, &nowMono) != 0)
    {
        return -1;
    }
    if (pPrev == NULL)
    {
        if ((pStartTime != NULL) && vos_tsBefore(&nowMono, pStartTime))
        {
            *pActivation = *pStartTime;
            return 0;
        }
        *pActivation = nowMono;
        if (vos_tsAddNs(pActivation, interval_ns) != 0)
        {
            vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: arithmetic overflow (initial activation)\n", pName);
            return -1;
        }
        return 0;
    }
    if (vos_cycCheckedDiffNs(pName, "monotonic deadline", &nowMono, pPrev, &late) != 0)
    {
        return -1;
    }
    k = (late / interval_ns) + 1u;                              /* first grid point strictly after now */
    if (k > (UINT64_MAX / interval_ns))
    {
        vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: arithmetic overflow (grid multiple)\n", pName);
        return -1;
    }
    *pActivation = *pPrev;
    if (vos_tsAddNs(pActivation, k * interval_ns) != 0)
    {
        vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: arithmetic overflow (activation)\n", pName);
        return -1;
    }
    return 0;
#endif
}


/**********************************************************************************************************************/
/** Execute a cyclic thread function.
 *  This function blocks by cyclically executing the provided user function. If supported by the OS,
 *  uses real-time threads and tries to sync to the supplied start time.
 *
 *  @param[in]      pParameters     Pointer to the thread function parameters
 *
 *  @retval         none
 */
static void vos_runCyclicThread (
    VOS_THREAD_CYC_T *pParameters)
{
    struct timespec     startTime;
    struct timespec     *pStart     = NULL;
    struct timespec     activation;
    struct timespec     prev;
    struct timespec     nowMono;
    struct timespec     startMono;
    struct timespec     endMono;
    UINT64              interval_ns;
    UINT64              latencyNs;
    UINT64              runNs;
    UINT64              spanNs;
    UINT32              interval    = pParameters->interval;
    VOS_THREAD_FUNC_T   pFunction   = pParameters->pFunction;
    void                *pArguments = pParameters->pArguments;
    CHAR8               name[16];
    int                 retCode;
#if defined(SCHED_DEADLINE) && defined(RT_THREADS)
    VOS_THREAD_POLICY_T policy      = pParameters->policy;      /* read before the parameters are freed */
#endif

    vos_strncpy(name, pParameters->pName, 16);      /* for logging */
    if (pParameters->hasStartTime)
    {
        /* Lower bound for the first activation only; later activations do not use it */
        startTime.tv_sec  = (time_t)pParameters->startTime.tv_sec;
        startTime.tv_nsec = (long)pParameters->startTime.tv_usec * NSECS_PER_USEC;
        if (!vos_tsIsValid(&startTime))
        {
            vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: invalid start time, thread not started\n", name);
            vos_memFree(pParameters);
            return;
        }
        pStart = &startTime;
    }

    vos_printLog(VOS_LOG_DBG, "thread parameters freed: %p\n", (void *) pParameters);
    vos_memFree(pParameters);
    interval_ns = (UINT64)interval * NSECS_PER_USEC;

#if defined(SCHED_DEADLINE) && defined(RT_THREADS)
    if (policy == VOS_THREAD_POLICY_DEADLINE)
    {
        if (vos_configureCyclicScheduling(name, interval_ns) != 0)
        {
            return;
        }
    }
#endif

    if (vos_cycNextActivation(name, NULL, pStart, interval_ns, &activation) != 0)
    {
        vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: deadline calculation failed, thread stopped\n", name);
        return;
    }

    for (;; )
    {
        /* The deadline may have passed since it was calculated: skip it, never run callbacks for missed boundaries */
        if (vos_cycReadClock(name, CLOCK_MONOTONIC, &nowMono) != 0)
        {
            return;
        }
        if (!vos_tsBefore(&nowMono, &activation))
        {
            vos_printLog(VOS_LOG_WARNING, "cyclic thread %s (interval %uusec): activation passed before sleep, "
                         "skipping to next cycle\n", name, (unsigned int)interval);
            prev = activation;
            if (vos_cycNextActivation(name, &prev, NULL, interval_ns, &activation) != 0)
            {
                vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: deadline calculation failed, thread stopped\n", name);
                return;
            }
            continue;
        }

        /* Absolute sleep. EINTR is retried. Any other error stops the thread and the callback is NOT executed. */
        do
        {
            pthread_testcancel();
            retCode = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &activation, NULL);
        } while (retCode == EINTR);

        if (retCode != 0)
        {
            vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: absolute sleep failed (Err:%d), thread stopped\n",
                         name, retCode);
            return;
        }

        if (vos_cycReadClock(name, CLOCK_MONOTONIC, &startMono) != 0)
        {
            return;
        }
        pFunction(pArguments);
        if (vos_cycReadClock(name, CLOCK_MONOTONIC, &endMono) != 0)
        {
            return;
        }

        /* latency: wake-up after activation; runtime: callback only; span: activation to callback end */
        if ((vos_cycCheckedDiffNs(name, "scheduling latency", &startMono, &activation, &latencyNs) != 0) ||
            (vos_cycCheckedDiffNs(name, "callback runtime", &endMono, &startMono, &runNs) != 0) ||
            (vos_cycCheckedDiffNs(name, "deadline span", &endMono, &activation, &spanNs) != 0))
        {
            vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: timing measurement failed, thread stopped\n", name);
            return;
        }
        if (spanNs > interval_ns)
        {
            vos_printLog(VOS_LOG_WARNING,
                         "cyclic thread %s (interval %uusec): deadline missed by %10.3fms "
                         "(callback %10.3fms, scheduling latency %10.3fms)\n",
                         name, (unsigned int)interval,
                         (double)(spanNs - interval_ns) / 1000000.0,
                         (double)runNs / 1000000.0,
                         (double)latencyNs / 1000000.0);
        }

        prev = activation;
        if (vos_cycNextActivation(name, &prev, NULL, interval_ns, &activation) != 0)
        {
            vos_printLog(VOS_LOG_ERROR, "cyclic thread %s: deadline calculation failed, thread stopped\n", name);
            return;
        }
    }
}

/***********************************************************************************************************************
 * GLOBAL FUNCTIONS
 */

/**********************************************************************************************************************/
/** Initialize the thread library.
 *  Must be called once before any other call
 *
 *  @retval         VOS_NO_ERR          no error
 *  @retval         VOS_INIT_ERR        threading not supported
 */

EXT_DECL VOS_ERR_T vos_threadInit (
    void)
{
    vosThreadInitialised = TRUE;

    return VOS_NO_ERR;
}

/**********************************************************************************************************************/
/** De-Initialize the thread library.
 *  Must be called after last thread/timer call
 *
 */

EXT_DECL void vos_threadTerm (void)
{
    vosThreadInitialised = FALSE;
}

/**********************************************************************************************************************/
/** Create a thread.
 *  Create a thread and return a thread handle for further requests. Not each parameter may be supported by all
 *  target systems!
 *
 *  @param[out]     pThread         Pointer to returned thread handle
 *  @param[in]      pName           Pointer to name of the thread (optional)
 *  @param[in]      policy          Scheduling policy: OTHER (priority 0), FIFO or RR (priority 1...max), DEADLINE (SCHED_DEADLINE, needs interval)
 *  @param[in]      priority        Scheduling priority: 0 for OTHER, 1...255 for FIFO/RR (255 is limited to the maximum supported priority), ignored for DEADLINE
 *  @param[in]      interval        Interval for cyclic threads in us (optional, range 0...999999, required non-zero for DEADLINE)
 *  @param[in]      pStartTime      Starting time for cyclic threads (optional for real time threads)
 *  @param[in]      stackSize       Minimum stacksize, default 0: 16kB
 *  @param[in]      pFunction       Pointer to the thread function
 *  @param[in]      pArguments      Pointer to the thread function parameters
 *  @retval         VOS_NO_ERR      no error
 *  @retval         VOS_INIT_ERR    module not initialised
 *  @retval         VOS_NOINIT_ERR  invalid handle
 *  @retval         VOS_PARAM_ERR   parameter out of range/invalid
 *  @retval         VOS_THREAD_ERR  thread creation error
 */

EXT_DECL VOS_ERR_T vos_threadCreateSync (
    VOS_THREAD_T            *pThread,
    const CHAR8             *pName,
    VOS_THREAD_POLICY_T     policy,
    VOS_THREAD_PRIORITY_T   priority,
    UINT32                  interval,
    VOS_TIMEVAL_T           *pStartTime,
    UINT32                  stackSize,
    VOS_THREAD_FUNC_T       pFunction,
    void                    *pArguments)
{
    pthread_t           hThread;
    pthread_attr_t      threadAttrib;
    struct sched_param  schedParam;  /* scheduling priority */
    VOS_ERR_T           err         = VOS_NO_ERR;
    int                 posixPolicy = SCHED_OTHER;
    int                 maxPriority;
    int                 retCode;

    if (!vosThreadInitialised)
    {
        return VOS_INIT_ERR;
    }

    if ((pThread == NULL) || (pName == NULL))
    {
        return VOS_PARAM_ERR;
    }

    if (interval > VOS_CYC_MAX_INTERVAL_USEC)
    {
        vos_printLog(VOS_LOG_ERROR, "%s interval %u usec exceeds the maximum of %u usec\n",
                     pName, (unsigned int)interval, (unsigned int)VOS_CYC_MAX_INTERVAL_USEC);
        return VOS_PARAM_ERR;
    }

    *pThread = NULL;

    /* Map the VOS policy to a POSIX policy and validate the priority before the attributes are initialised */
    switch (policy)
    {
        case VOS_THREAD_POLICY_OTHER:
            if (priority != 0u)
            {
                vos_printLog(VOS_LOG_ERROR, "%s SCHED_OTHER requires priority 0 (demanded %d)\n",
                             pName, (int)priority);
                return VOS_PARAM_ERR;
            }
            posixPolicy = SCHED_OTHER;
            break;

        case VOS_THREAD_POLICY_FIFO:
        case VOS_THREAD_POLICY_RR:
            if (priority == 0u)
            {
                vos_printLog(VOS_LOG_ERROR, "%s policy %d requires priority 1..max (demanded 0)\n",
                             pName, (int)policy);
                return VOS_PARAM_ERR;
            }
            posixPolicy = (policy == VOS_THREAD_POLICY_FIFO) ? SCHED_FIFO : SCHED_RR;
            break;

        case VOS_THREAD_POLICY_DEADLINE:
#if defined(SCHED_DEADLINE) && defined(RT_THREADS)
            if (interval == 0u)
            {
                vos_printLog(VOS_LOG_ERROR, "%s SCHED_DEADLINE requires a non-zero interval\n", pName);
                return VOS_PARAM_ERR;
            }
            /* Created as SCHED_OTHER, switched to SCHED_DEADLINE by the new thread. Priority is ignored. */
            posixPolicy = SCHED_OTHER;
            break;
#else
            vos_printLog(VOS_LOG_ERROR, "%s SCHED_DEADLINE is not supported in this build\n", pName);
            return VOS_THREAD_ERR;
#endif

        default:
            vos_printLog(VOS_LOG_ERROR, "%s unknown scheduling policy %d\n", pName, (int)policy);
            return VOS_PARAM_ERR;
    }

    /* Initialize thread attributes to default values */
    retCode = pthread_attr_init(&threadAttrib);
    if (retCode != 0)
    {
        vos_printLog(VOS_LOG_ERROR,
                     "%s pthread_attr_init() failed (Err:%d)\n",
                     pName,
                     (int)retCode );
        return VOS_THREAD_ERR;
    }

    /* Set the stack size */
    if (stackSize > PTHREAD_STACK_MIN)
    {
        if (stackSize % (UINT32)getpagesize() > 0u)
        {
            stackSize = ((stackSize / (UINT32)getpagesize()) + 1u) * (UINT32)getpagesize();
        }
        retCode = pthread_attr_setstacksize(&threadAttrib, (size_t) stackSize);
    }
    else
    {
        retCode = pthread_attr_setstacksize(&threadAttrib, (size_t) cDefaultStackSize);
    }

    if (retCode != 0)
    {
        vos_printLog(
            VOS_LOG_ERROR,
            "%s pthread_attr_setstacksize() failed (Err:%d)\n",
            pName,
            (int)retCode );
        err = VOS_THREAD_ERR;
        goto cleanup;
    }

    /* Detached thread */
    retCode = pthread_attr_setdetachstate(&threadAttrib,
                                          PTHREAD_CREATE_DETACHED);
    if (retCode != 0)
    {
        vos_printLog(
            VOS_LOG_ERROR,
            "%s pthread_attr_setdetachstate() failed (Err:%d)\n",
            pName,
            (int)retCode );
        err = VOS_THREAD_ERR;
        goto cleanup;
    }

    /* Set the POSIX policy of the thread (never the calling thread) */
    retCode = pthread_attr_setschedpolicy(&threadAttrib, posixPolicy);
    if (retCode != 0)
    {
        vos_printLog(
            VOS_LOG_ERROR,
            "%s pthread_attr_setschedpolicy(%d) failed (Err:%d)\n",
            pName,
            posixPolicy,
            (int)retCode );
        err = VOS_THREAD_ERR;
        goto cleanup;
    }

    /* Limit and set the scheduling priority of the thread (DEADLINE ignores the priority) */
    maxPriority = sched_get_priority_max(posixPolicy);
    if (maxPriority < 0)
    {
        vos_printLog(VOS_LOG_ERROR, "%s sched_get_priority_max(%d) failed (Err:%d)\n",
                     pName, posixPolicy, (int)errno);
        err = VOS_THREAD_ERR;
        goto cleanup;
    }
    if (policy == VOS_THREAD_POLICY_DEADLINE)
    {
        schedParam.sched_priority = 0;
    }
    else
    {
        if ((int)priority > maxPriority)
        {
            if (priority != 255)
            {
                vos_printLog(VOS_LOG_WARNING, "priority reduced to %d (from demanded %d)\n",
                             maxPriority, (int) priority);
            }
            priority = (VOS_THREAD_PRIORITY_T) maxPriority;
        }
        schedParam.sched_priority = (int) priority;
    }
    retCode = pthread_attr_setschedparam(&threadAttrib, &schedParam);
    if (retCode != 0)
    {
        vos_printLog(
            VOS_LOG_ERROR,
            "%s pthread_attr_setschedparam/priority(%d) failed (Err:%d)\n",
            pName,
            schedParam.sched_priority,
            (int)retCode );
        err = VOS_THREAD_ERR;
        goto cleanup;
    }

    /* Set inheritsched attribute of the thread */
    retCode = pthread_attr_setinheritsched(&threadAttrib,
                                           PTHREAD_EXPLICIT_SCHED);
    if (retCode != 0)
    {
        vos_printLog(
            VOS_LOG_ERROR,
            "%s pthread_attr_setinheritsched() failed (Err:%d)\n",
            pName,
            (int)retCode );
        err = VOS_THREAD_ERR;
        goto cleanup;
    }
    if (interval > 0u)
    {
        /* malloc freed in vos_runCyclicThread */
        VOS_THREAD_CYC_T *p_params = (VOS_THREAD_CYC_T *) vos_memAlloc(sizeof(VOS_THREAD_CYC_T));

        if (p_params == NULL)
        {
            err = VOS_MEM_ERR;
            goto cleanup;
        }
        else
        {
            p_params->pName = pName;
            p_params->startTime.tv_sec  = 0;
            p_params->startTime.tv_usec = 0;
            p_params->interval      = interval;
            p_params->pFunction     = pFunction;
            p_params->pArguments    = pArguments;
            p_params->policy        = policy;
            p_params->hasStartTime  = (pStartTime != NULL);
            vos_printLog(VOS_LOG_DBG, "thread parameters alloc: %p\n", (void *) p_params);

            if (pStartTime != NULL)
            {
                p_params->startTime = *pStartTime;
            }

            /* Create a cyclic thread, ownership of p_params passes to the new thread on success */
            retCode = pthread_create(&hThread, &threadAttrib, (void *(*)(void *))vos_runCyclicThread, p_params);
            if (retCode != 0)
            {
                vos_memFree(p_params);
            }
            else
            {
                (void) vos_threadDelay(10000u);
            }
        }
    }
    else
    {
        /* Create the thread */
        retCode = pthread_create(&hThread, &threadAttrib, (void *(*)(void *))pFunction, pArguments);
    }
    if (retCode != 0)
    {
        vos_printLog(VOS_LOG_ERROR,
                     "%s pthread_create() failed (Err:%d)\n",
                     pName,
                     (int)retCode );
        err = VOS_THREAD_ERR;
        goto cleanup;
    }

    *pThread = (VOS_THREAD_T) hThread;

cleanup:
    /* Destroy thread attributes. Once the thread exists its status must not change, so only log a failure. */
    retCode = pthread_attr_destroy(&threadAttrib);
    if (retCode != 0)
    {
        vos_printLog(
            VOS_LOG_ERROR,
            "%s pthread_attr_destroy() failed (Err:%d)\n",
            pName,
            (int)retCode );
    }
    return err;
}

/**********************************************************************************************************************/
/** Create a thread.
 *  Create a thread and return a thread handle for further requests. Not each parameter may be supported by all
 *  target systems!
 *
 *  @param[out]     pThread         Pointer to returned thread handle
 *  @param[in]      pName           Pointer to name of the thread (optional)
 *  @param[in]      policy          Scheduling policy: OTHER (priority 0), FIFO or RR (priority 1...max), DEADLINE (SCHED_DEADLINE, needs interval)
 *  @param[in]      priority        Scheduling priority: 0 for OTHER, 1...255 for FIFO/RR (255 is limited to the maximum supported priority), ignored for DEADLINE
 *  @param[in]      interval        Interval for cyclic threads in us (optional, range 0...999999, required non-zero for DEADLINE)
 *  @param[in]      stackSize       Minimum stacksize, default 0: 16kB
 *  @param[in]      pFunction       Pointer to the thread function
 *  @param[in]      pArguments      Pointer to the thread function parameters
 *  @retval         VOS_NO_ERR      no error
 *  @retval         VOS_INIT_ERR    module not initialised
 *  @retval         VOS_NOINIT_ERR  invalid handle
 *  @retval         VOS_PARAM_ERR   parameter out of range/invalid
 *  @retval         VOS_THREAD_ERR  thread creation error
 */

EXT_DECL VOS_ERR_T vos_threadCreate (
    VOS_THREAD_T            *pThread,
    const CHAR8             *pName,
    VOS_THREAD_POLICY_T     policy,
    VOS_THREAD_PRIORITY_T   priority,
    UINT32                  interval,
    UINT32                  stackSize,
    VOS_THREAD_FUNC_T       pFunction,
    void                    *pArguments)
{
    return vos_threadCreateSync(pThread, pName, policy, priority, interval,
                                NULL, stackSize, pFunction, pArguments);
}

/**********************************************************************************************************************/
/** Terminate a thread.
 *  This call will terminate the thread with the given threadId and release all resources. Depending on the
 *  underlying architectures, it may just block until the thread ran out.
 *
 *  @param[in]      thread          Thread handle
 *  @retval         VOS_NO_ERR      no error
 *  @retval         VOS_THREAD_ERR  cancel failed
 */

EXT_DECL VOS_ERR_T vos_threadTerminate (
    VOS_THREAD_T thread)
{
    /* We can ignore any returned error here, because:
        1. we cannot handle any error in this stage
        2. the only error returned is error code 3 (ESRCH) - no such thread
            which means the thread already terminated!
     */
    if (thread != NULL) /* On CentOS 8 (Linux), calling with 0x0 will lead to SIGSEGV */
    {
        (void) pthread_cancel((pthread_t)thread);
    }
    return VOS_NO_ERR;
}


/**********************************************************************************************************************/
/** Is the thread still active?
 *  This call will return VOS_NO_ERR if the thread is still active, VOS_PARAM_ERR in case it ran out.
 *
 *  @param[in]      thread          Thread handle
 *  @retval         VOS_NO_ERR      no error
 *  @retval         VOS_PARAM_ERR   parameter out of range/invalid
 */

EXT_DECL VOS_ERR_T vos_threadIsActive (
    VOS_THREAD_T thread)
{
    int retValue;
    int policy;
    struct sched_param param;

    if (thread == NULL)    /* Calling pthread_getschedparam with a zero threadID can crash a system */
    {
        return VOS_PARAM_ERR;
    }
    retValue = pthread_getschedparam((pthread_t)thread, &policy, &param);

    return (retValue == 0 ? VOS_NO_ERR : VOS_PARAM_ERR);
}

/**********************************************************************************************************************/
/** Return thread handle of calling task
 *
 *  @param[out]     pThread         pointer to thread handle
 *  @retval         VOS_NO_ERR      no error
 *  @retval         VOS_PARAM_ERR   parameter out of range/invalid
 */

EXT_DECL VOS_ERR_T vos_threadSelf (
    VOS_THREAD_T *pThread)
{
    if (pThread == NULL)
    {
        return VOS_PARAM_ERR;
    }

    *pThread = (VOS_THREAD_T) pthread_self();

    return VOS_NO_ERR;
}

/**********************************************************************************************************************/
/*  Timers                                                                                                            */
/**********************************************************************************************************************/

/**********************************************************************************************************************/
/** Delay the execution of the current thread by the given delay in us.
 *
 *
 *  @param[in]      delay           Delay in us
 *  @retval         VOS_NO_ERR      no error
 *  @retval         VOS_PARAM_ERR   parameter out of range/invalid
 */

EXT_DECL VOS_ERR_T vos_threadDelay (
    UINT32 delay)
{

#ifdef __APPLE__
    if (delay == 0u)
    {
        pthread_testcancel();

        /*    yield cpu to other processes   */
        if (sched_yield() != 0)
        {
            return VOS_PARAM_ERR;
        }
        return VOS_NO_ERR;
    }
    (void) usleep(delay);
#else
    struct timespec wanted_delay;
    struct timespec current_time;
    struct timespec target_time;
    int ret;


    if (delay == 0u)
    {
        pthread_testcancel();

        /*    yield cpu to other processes   */
        if (sched_yield() != 0)
        {
            return VOS_PARAM_ERR;
        }
        return VOS_NO_ERR;
    }

    wanted_delay.tv_sec     = delay / 1000000u;
    wanted_delay.tv_nsec    = (delay % 1000000) * 1000;

    /* Using absolute time to avoid program block with nanosleep */
    (void)clock_gettime(CLOCK_MONOTONIC, &current_time);
    target_time.tv_sec    = current_time.tv_sec + wanted_delay.tv_sec;
    target_time.tv_nsec   = current_time.tv_nsec + wanted_delay.tv_nsec;

    if (target_time.tv_nsec >= 1000000000)
    {
        ++target_time.tv_sec;
        target_time.tv_nsec -= 1000000000;
    }

    do
    {
        pthread_testcancel();
        /* In contrast to nanosleep, clock_nanosleep does not set errno
           but encodes error conditions in the return value.              */
        ret = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &target_time, NULL);
    }
    while (ret == EINTR);

    if (ret != 0)
    {
        return VOS_PARAM_ERR;
    }
#endif
    return VOS_NO_ERR;
}


/**********************************************************************************************************************/
/** Return the current monotonic time in sec and µs
 ** Be aware, that MONOTONIC time is returned, if available!
 ** Fallback is REALTIME, with additional consideration of time zones and daylight saving time
 *
 *
 *  @param[out]     pTime           Pointer to time value
 */

EXT_DECL void vos_getTime (
    VOS_TIMEVAL_T *pTime)
{
    struct timeval myTime;

    if (pTime == NULL)
    {
        vos_printLogStr(VOS_LOG_ERROR, "ERROR NULL pointer\n");
    }
    else
    {
#ifndef CLOCK_MONOTONIC

        /*  On systems without monotonic clock support,
            changing the system clock during operation
            might interrupt process data packet transmissions!    */

        (void)gettimeofday(&myTime, NULL);      /* uses CLOCK_REALTIME as fallback */

#else

        struct timespec currentTime;

        (void)clock_gettime(CLOCK_MONOTONIC, &currentTime);

        myTime.tv_sec   = currentTime.tv_sec;
        myTime.tv_usec  = (int) currentTime.tv_nsec / 1000;

#endif

        pTime->tv_sec   = myTime.tv_sec;
        pTime->tv_usec  = myTime.tv_usec;
    }
}

/**********************************************************************************************************************/
/** Return the current real time in sec and us
 *
 *
 *  @param[out]     pTime           Pointer to time value
 */

EXT_DECL void vos_getRealTime (
    VOS_TIMEVAL_T *pTime)
{
    clockid_t clkid = CLOCK_REALTIME;

    if (pTime == NULL)
    {
        vos_printLogStr(VOS_LOG_ERROR, "ERROR NULL pointer\n");
    }
    else
    {
        struct timespec currentTime;

        (void) clock_gettime(clkid, &currentTime);

        pTime->tv_sec   = currentTime.tv_sec;
        pTime->tv_usec  = (unsigned) currentTime.tv_nsec / 1000LLu;

    }
}

/**********************************************************************************************************************/
/** Return the current real time in sec and ns
 *
 *
 *  @param[out]     pTime           Pointer to time value
 */

EXT_DECL void vos_getNanoTime (
    UINT64 *pTime)
{
    if (pTime == NULL)
    {
        vos_printLogStr(VOS_LOG_ERROR, "ERROR NULL pointer\n");
    }
    else
    {
        struct timespec currentTime;

        (void) clock_gettime(CLOCK_REALTIME, &currentTime);

        *pTime = currentTime.tv_sec * 1000000000uLL + currentTime.tv_nsec;   /*lint 571 avoid suspicious cast */
    }
}

/**********************************************************************************************************************/
/** Get a time-stamp string.
 *  Get a time-stamp string for debugging in the form "yyyymmdd-hh:mm:ss.µs"
 *  Depending on the used OS / hardware the time might not be a real-time stamp but relative from start of system.
 *
 *  @retval         timestamp      "yyyymmdd-hh:mm:ss.µs"
 */

EXT_DECL const CHAR8 *vos_getTimeStamp (void)
{
    static char     pTimeString[32] = {0};
    struct timeval  curTime;
    struct tm       curTimeTM;

    (void)gettimeofday(&curTime, NULL);

    /* thread-safe localtime - but be aware of static pTimeString */
    if (localtime_r(&curTime.tv_sec, &curTimeTM) != NULL)
    {
        (void)sprintf(pTimeString, "%04d%02d%02d-%02d:%02d:%02d.%06ld ",
                      curTimeTM.tm_year + 1900,
                      curTimeTM.tm_mon + 1,
                      curTimeTM.tm_mday,
                      curTimeTM.tm_hour,
                      curTimeTM.tm_min,
                      curTimeTM.tm_sec,
                      (long) curTime.tv_usec);
    }
    return pTimeString;
}


/**********************************************************************************************************************/
/** Clear the time stamp
 *
 *
 *  @param[out]     pTime           Pointer to time value
 */

EXT_DECL void vos_clearTime (
    VOS_TIMEVAL_T *pTime)
{
    if (pTime == NULL)
    {
        vos_printLogStr(VOS_LOG_ERROR, "ERROR NULL pointer\n");
    }
    else
    {
        timerclear(pTime);
    }
}

/**********************************************************************************************************************/
/** Add the second to the first time stamp, return sum in first
 *
 *
 *  @param[in,out]      pTime           Pointer to time value
 *  @param[in]          pAdd            Pointer to time value
 */

EXT_DECL void vos_addTime (
    VOS_TIMEVAL_T       *pTime,
    const VOS_TIMEVAL_T *pAdd)
{
    if ((pTime == NULL) || (pAdd == NULL))
    {
        vos_printLogStr(VOS_LOG_ERROR, "ERROR NULL pointer\n");
    }
    else
    {
        VOS_TIMEVAL_T ltime;

        timeradd(pTime, pAdd, &ltime);
        *pTime = ltime;
    }
}

/**********************************************************************************************************************/
/** Subtract the second from the first time stamp, return diff in first
 *
 *
 *  @param[in,out]      pTime           Pointer to time value
 *  @param[in]          pSub            Pointer to time value
 */

EXT_DECL void vos_subTime (
    VOS_TIMEVAL_T       *pTime,
    const VOS_TIMEVAL_T *pSub)
{
    if ((pTime == NULL) || (pSub == NULL))
    {
        vos_printLogStr(VOS_LOG_ERROR, "ERROR NULL pointer\n");
    }
    else
    {
        VOS_TIMEVAL_T ltime;

        timersub(pTime, pSub, &ltime);
        *pTime = ltime;
    }
}

/**********************************************************************************************************************/
/** Divide the first time value by the second, return quotient in first
 *
 *
 *  @param[in,out]      pTime           Pointer to time value
 *  @param[in]          divisor         Divisor
 */

EXT_DECL void vos_divTime (
    VOS_TIMEVAL_T   *pTime,
    UINT32          divisor)
{
    if ((pTime == NULL) || (divisor == 0u))
    {
        vos_printLogStr(VOS_LOG_ERROR, "ERROR NULL pointer/parameter\n");
    }
    else
    {
        UINT32 temp;

        temp = (UINT32) pTime->tv_sec % divisor;
        pTime->tv_sec /= divisor; /*lint !e573 Signed/unsigned mix OK */
        if (temp > 0u)
        {
            pTime->tv_usec += (suseconds_t) (temp * 1000000u);
        }
        pTime->tv_usec /= (suseconds_t)divisor;
    }
}

/**********************************************************************************************************************/
/** Multiply the first time by the second, return product in first
 *
 *
 *  @param[in,out]      pTime           Pointer to time value
 *  @param[in]          mul             Factor
 */

EXT_DECL void vos_mulTime (
    VOS_TIMEVAL_T   *pTime,
    UINT32          mul)
{
    if (pTime == NULL)
    {
        vos_printLogStr(VOS_LOG_ERROR, "ERROR NULL pointer/parameter\n");
    }
    else
    {
        pTime->tv_sec   *= mul;
        pTime->tv_usec  *= mul;
        while (pTime->tv_usec >= 1000000)
        {
            pTime->tv_sec++;
            pTime->tv_usec -= 1000000;
        }
    }
}

/**********************************************************************************************************************/
/** Compare the second to the first time stamp
 *
 *
 *  @param[in,out]      pTime           Pointer to time value
 *  @param[in]          pCmp            Pointer to time value to compare
 *  @retval             0               pTime == pCmp
 *  @retval             -1              pTime < pCmp
 *  @retval             1               pTime > pCmp
 */

EXT_DECL INT32 vos_cmpTime (
    const VOS_TIMEVAL_T *pTime,
    const VOS_TIMEVAL_T *pCmp)
{
    if ((pTime == NULL) || (pCmp == NULL))
    {
        return 0;
    }
    if (timercmp(pTime, pCmp, >))
    {
        return 1;
    }
    if (timercmp(pTime, pCmp, <))
    {
        return -1;
    }
    return 0;
}

/**********************************************************************************************************************/
/** Get a universal unique identifier according to RFC 4122 time based version.
 *
 *
 *  @param[out]     pUuID           Pointer to a universal unique identifier
 */

EXT_DECL void vos_getUuid (
    VOS_UUID_T pUuID)
{
#ifdef HAS_UUID
    uuid_generate_time(pUuID);
#else
    /*  Manually creating a UUID from time stamp and MAC address  */
    static UINT16   count = 1u;
    VOS_TIMEVAL_T   current;
    VOS_ERR_T       ret;

    vos_getTime(&current);

    pUuID[0]    = current.tv_usec & 0xFFu;
    pUuID[1]    = (current.tv_usec & 0xFF00u) >> 8u;
    pUuID[2]    = (current.tv_usec & 0xFF0000u) >> 16u;
    pUuID[3]    = (current.tv_usec & 0xFF000000u) >> 24u;
    pUuID[4]    = current.tv_sec & 0xFFu;
    pUuID[5]    = (current.tv_sec & 0xFF00u) >> 8u;
    pUuID[6]    = (current.tv_sec & 0xFF0000u) >> 16u;
    pUuID[7]    = ((current.tv_sec & 0x0F000000u) >> 24u) | 0x4u; /*  pseudo-random version   */

    /* We are using the Unix epoch here instead of UUID epoch (gregorian), until this is fixed
        we issue a warning */
    vos_printLogStr(VOS_LOG_WARNING, "UUID generation is based on Unix epoch, instead of UUID epoch. #define HAS_UUID!\n");

    /* we always increment these values, this definitely makes the UUID unique */
    pUuID[8]    = (UINT8) (count & 0xFFu);
    pUuID[9]    = (UINT8) (count >> 8u);
    count++;

    /*  Copy the mac address into the rest of the array */
    ret = vos_sockGetMAC(&pUuID[10]);
    if (ret != VOS_NO_ERR)
    {
        vos_printLog(VOS_LOG_ERROR, "vos_sockGetMAC() failed (Err:%d)\n", (int)ret);
    }
#endif
}


/**********************************************************************************************************************/
/*  Mutex & Semaphores                                                                                                */
/**********************************************************************************************************************/

/**********************************************************************************************************************/
/** Create a recursive mutex.
 *  Return a mutex handle. The mutex will be available at creation.
 *
 *  @param[out]     pMutex          Pointer to mutex handle
 *  @retval         VOS_NO_ERR      no error
 *  @retval         VOS_INIT_ERR    module not initialised
 *  @retval         VOS_PARAM_ERR   pMutex == NULL
 *  @retval         VOS_MUTEX_ERR   no mutex available
 */

EXT_DECL VOS_ERR_T vos_mutexCreate (
    VOS_MUTEX_T *pMutex)
{
    int err = 0;
    pthread_mutexattr_t attr;

    if (pMutex == NULL)
    {
        return VOS_PARAM_ERR;
    }

    *pMutex = (VOS_MUTEX_T) vos_memAlloc(sizeof (struct VOS_MUTEX));

    if (*pMutex == NULL)
    {
        return VOS_MEM_ERR;
    }

    err = pthread_mutexattr_init(&attr);
    if (err == 0)
    {
        err = pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
        if (err == 0)
        {
            err = pthread_mutexattr_setprotocol(&attr, PTHREAD_PRIO_INHERIT);
            if (err == 0)
            {
                err = pthread_mutex_init((pthread_mutex_t *)&(*pMutex)->mutexId, &attr);
            }
        }
        pthread_mutexattr_destroy(&attr); /*lint !e534 ignore return value */
    }

    if (err == 0)
    {
        (*pMutex)->magicNo = cMutextMagic;
    }
    else
    {
        vos_printLog(VOS_LOG_ERROR, "Can not create Mutex(pthread err=%d)\n", (int)err);
        vos_memFree(*pMutex);
        *pMutex = NULL;
        return VOS_MUTEX_ERR;
    }

    return VOS_NO_ERR;
}

/**********************************************************************************************************************/
/** Create a recursive mutex.
 *  Fill in a mutex handle. The mutex storage must be already allocated.
 *
 *  @param[out]     pMutex          Pointer to mutex handle
 *  @retval         VOS_NO_ERR      no error
 *  @retval         VOS_INIT_ERR    module not initialised
 *  @retval         VOS_PARAM_ERR   pMutex == NULL
 *  @retval         VOS_MUTEX_ERR   no mutex available
 */

EXT_DECL VOS_ERR_T vos_mutexLocalCreate (
    struct VOS_MUTEX *pMutex)
{
    int err = 0;
    pthread_mutexattr_t attr;

    if (pMutex == NULL)
    {
        return VOS_PARAM_ERR;
    }

    err = pthread_mutexattr_init(&attr);
    if (err == 0)
    {
        err = pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
        if (err == 0)
        {
            err = pthread_mutexattr_setprotocol(&attr, PTHREAD_PRIO_INHERIT);
            if (err == 0)
            {
                err = pthread_mutex_init((pthread_mutex_t *)&pMutex->mutexId, &attr);
            }
        }
        pthread_mutexattr_destroy(&attr); /*lint !e534 ignore return value */
    }

    if (err == 0)
    {
        pMutex->magicNo = cMutextMagic;
    }
    else
    {
        vos_printLog(VOS_LOG_ERROR, "Can not create Mutex(pthread err=%d)\n", (int)err);
        return VOS_MUTEX_ERR;
    }

    return VOS_NO_ERR;
}


/**********************************************************************************************************************/
/** Delete a mutex.
 *  Release the resources taken by the mutex.
 *
 *  @param[in]      pMutex          mutex handle
 */

EXT_DECL void vos_mutexDelete (
    VOS_MUTEX_T pMutex)
{
    if ((pMutex == NULL) || (pMutex->magicNo != cMutextMagic))
    {
        vos_printLogStr(VOS_LOG_ERROR, "vos_mutexDelete() ERROR invalid parameter");
    }
    else
    {
        int err;

        err = pthread_mutex_destroy((pthread_mutex_t *)&pMutex->mutexId);
        if (err == 0)
        {
            pMutex->magicNo = 0;
            vos_memFree(pMutex);
        }
        else
        {
            vos_printLog(VOS_LOG_ERROR, "Can not destroy Mutex (pthread err=%d)\n", (int)err);
        }
    }
}


/**********************************************************************************************************************/
/** Delete a mutex.
 *  Release the resources taken by the mutex.
 *
 *  @param[in]      pMutex          Pointer to mutex struct
 */

EXT_DECL void vos_mutexLocalDelete (
    struct VOS_MUTEX *pMutex)
{
    if ((pMutex == NULL) || (pMutex->magicNo != cMutextMagic))
    {
        vos_printLogStr(VOS_LOG_ERROR, "vos_mutexLocalDelete() ERROR invalid parameter");
    }
    else
    {
        int err;

        err = pthread_mutex_destroy((pthread_mutex_t *)&pMutex->mutexId);
        if (err == 0)
        {
            pMutex->magicNo = 0;
        }
        else
        {
            vos_printLog(VOS_LOG_ERROR, "Can not destroy Mutex (pthread err=%d)\n", (int)err);
        }
    }
}


/**********************************************************************************************************************/
/** Take a mutex.
 *  Wait for the mutex to become available (lock).
 *
 *  @param[in]      pMutex          mutex handle
 *  @retval         VOS_NO_ERR      no error
 *  @retval         VOS_PARAM_ERR   pMutex == NULL or wrong type
 *  @retval         VOS_MUTEX_ERR   no such mutex
 */

EXT_DECL VOS_ERR_T vos_mutexLock (
    VOS_MUTEX_T pMutex)
{
    int err;

    if ((pMutex == NULL) || (pMutex->magicNo != cMutextMagic))
    {
        return VOS_PARAM_ERR;
    }

    err = pthread_mutex_lock((pthread_mutex_t *)&pMutex->mutexId);
    if (err != 0)
    {
        vos_printLog(VOS_LOG_ERROR, "Unable to lock Mutex (pthread err=%d)\n", (int)err);
        return VOS_MUTEX_ERR;   /*lint !e454 was not locked! */
    }

    return VOS_NO_ERR;   /*lint !e454 was locked */
} /*lint !e454 was locked */


/**********************************************************************************************************************/
/** Try to take a mutex.
 *  If mutex is can't be taken VOS_MUTEX_ERR is returned.
 *
 *  @param[in]      pMutex          mutex handle
 *  @retval         VOS_NO_ERR      no error
 *  @retval         VOS_PARAM_ERR   pMutex == NULL or wrong type
 *  @retval         VOS_MUTEX_ERR   mutex not locked
 */

EXT_DECL VOS_ERR_T vos_mutexTryLock (
    VOS_MUTEX_T pMutex)
{
    int err;

    if ((pMutex == NULL) || (pMutex->magicNo != cMutextMagic))
    {
        return VOS_PARAM_ERR;
    }

    err = pthread_mutex_trylock((pthread_mutex_t *)&pMutex->mutexId);
    if (err == EBUSY)
    {
        return VOS_INUSE_ERR;
    }
    if (err == EINVAL)
    {
        vos_printLog(VOS_LOG_ERROR, "Unable to trylock Mutex (pthread err=%d)\n", (int)err);
        return VOS_MUTEX_ERR;
    }

    return VOS_NO_ERR;
}


/**********************************************************************************************************************/
/** Release a mutex.
 *  Unlock the mutex.
 *
 *  @param[in]      pMutex          mutex handle
 */

EXT_DECL VOS_ERR_T vos_mutexUnlock (
    VOS_MUTEX_T pMutex)
{

    if (pMutex == NULL || pMutex->magicNo != cMutextMagic)
    {
        vos_printLogStr(VOS_LOG_ERROR, "vos_mutexUnlock() ERROR invalid parameter");
        return VOS_PARAM_ERR;
    }
    else
    {
        int err;

        err = pthread_mutex_unlock((pthread_mutex_t *)&pMutex->mutexId);   /*lint !e455 was not unlocked */
        if (err != 0)
        {
            vos_printLog(VOS_LOG_ERROR, "Unable to unlock Mutex (pthread err=%d)\n", (int)err);
            return VOS_MUTEX_ERR;   /*lint !e455 was not unlocked */
        }
    }

    return VOS_NO_ERR;   /*lint !e455 was not unlocked */
}



/**********************************************************************************************************************/
/** Create a semaphore.
 *  Return a semaphore handle. Depending on the initial state the semaphore will be available on creation or not.
 *
 *  @param[out]     ppSema          Pointer to semaphore pointer
 *  @param[in]      initialState    The initial state of the sempahore
 *  @retval         VOS_NO_ERR      no error
 *  @retval         VOS_INIT_ERR    module not initialised
 *  @retval         VOS_PARAM_ERR   parameter out of range/invalid
 *  @retval         VOS_SEMA_ERR    no semaphore available
 */

EXT_DECL VOS_ERR_T vos_semaCreate (
    VOS_SEMA_T          *ppSema,
    VOS_SEMA_STATE_T    initialState)
{
    VOS_ERR_T   retVal  = VOS_SEMA_ERR;
    int         rc      = 0;

    /* Check parameters */
    if (ppSema == NULL)
    {
        vos_printLogStr(VOS_LOG_ERROR, "vos_SemaCreate() ERROR invalid parameter pSema == NULL\n");
        retVal = VOS_PARAM_ERR;
    }
    else if ((initialState != VOS_SEMA_EMPTY) && (initialState != VOS_SEMA_FULL))
    {
        vos_printLogStr(VOS_LOG_ERROR, "vos_SemaCreate() ERROR invalid parameter initialState\n");
        retVal = VOS_PARAM_ERR;
    }
    else
    {   /* Parameters are OK */

        *ppSema = (VOS_SEMA_T) vos_memAlloc(sizeof (struct VOS_SEMA));

        if (*ppSema == NULL)
        {
            return VOS_MEM_ERR;
        }

#ifdef __APPLE__

        /* In MacOS/Darwin/iOS we have named semaphores, only */
        char        tempPath[64];
        (*ppSema)->number = ++sSemCount;
        sprintf(tempPath, "/tmp/trdp%d.sema", (*ppSema)->number);
        (*ppSema)->pSem = sem_open(tempPath, O_CREAT, 0644u, (UINT8)initialState);
        if ((*ppSema)->pSem == SEM_FAILED)
        {
            rc = -1;
        }
        (*ppSema)->sem = (sem_t) (*ppSema)->pSem;
#else

        rc = sem_init(&(*ppSema)->sem, 0, (UINT8)initialState);
#endif
        if (0 != rc)
        {
            /*Semaphore init failed*/
            vos_printLog(VOS_LOG_ERROR, "vos_semaCreate() ERROR (%d) Semaphore could not be initialized\n", errno);
            retVal = VOS_SEMA_ERR;
        }
        else
        {
            /*Semaphore init successful*/
            retVal = VOS_NO_ERR;
        }
    }
    return retVal;
}


/**********************************************************************************************************************/
/** Delete a semaphore.
 *  This will eventually release any processes waiting for the semaphore.
 *
 *  @param[in]      sema            semaphore handle
 */

EXT_DECL void vos_semaDelete (VOS_SEMA_T sema)
{
    int rc = 0;

    /* Check parameter */
    if (sema == NULL)
    {
        vos_printLogStr(VOS_LOG_ERROR, "vos_semaDelete() ERROR invalid parameter\n");
    }
    else
    {
#ifdef __APPLE__
        rc = sem_close(sema->pSem);
        if (0 != rc)
        {
            /* Error closing Semaphore */
            vos_printLogStr(VOS_LOG_ERROR, "vos_semaDelete() ERROR sem_close failed\n");
        }
        else
        {
            char    tempPath[64];
            sprintf(tempPath, "/tmp/trdp%d.sema", sema->number);
            /* Semaphore deleted successfully, free allocated memory */
            sem_unlink(tempPath);
        }
#else
        int sval = 0;
        /* Check if this is a valid semaphore handle*/
        rc = sem_getvalue(&sema->sem, &sval);
        if (0 == rc)
        {
            rc = sem_destroy(&sema->sem);
            if (0 != rc)
            {
                /* Error destroying Semaphore */
                vos_printLogStr(VOS_LOG_ERROR, "vos_semaDelete() ERROR CloseHandle failed\n");
            }
        }
#endif
        /* Semaphore deleted successfully, free allocated memory */
        vos_memFree(sema);
    }
    return;
}


/**********************************************************************************************************************/
/** Take a semaphore.
 *  Try to get (decrease) a semaphore.
 *
 *  @param[in]      sema            semaphore handle
 *  @param[in]      timeout         Max. time in us to wait, 0 means no wait
 *  @retval         VOS_NO_ERR      no error
 *  @retval         VOS_INIT_ERR    module not initialised
 *  @retval         VOS_NOINIT_ERR  invalid handle
 *  @retval         VOS_PARAM_ERR   parameter out of range/invalid
 *  @retval         VOS_SEMA_ERR    could not get semaphore in time
 */

EXT_DECL VOS_ERR_T vos_semaTake (
    VOS_SEMA_T  sema,
    UINT32      timeout)
{
    int             rc              = 0;
    VOS_ERR_T       retVal          = VOS_SEMA_ERR;
    struct timespec waitTimeSpec    = {0u, 0};

    /* Check parameter */
    if (sema == NULL)
    {
        vos_printLogStr(VOS_LOG_ERROR, "vos_semaTake() ERROR invalid parameter 'sema' == NULL\n");
        return VOS_PARAM_ERR;
    }
    else if (timeout == 0u)
    {
        /* Take Semaphore, return ERROR if Semaphore cannot be taken immediately instead of blocking */
        rc = sem_trywait(&sema->sem);
    }
    else if (timeout == VOS_SEMA_WAIT_FOREVER)
    {
        /* Take Semaphore, block until Semaphore becomes available */
        rc = sem_wait(&sema->sem);
    }
    else
    {
        /* Get time and convert it to timespec format */
#ifdef __APPLE__
        VOS_TIMEVAL_T waitTimeVos = {0u, 0};
        vos_getTime(&waitTimeVos);
        waitTimeSpec.tv_sec     = waitTimeVos.tv_sec;
        waitTimeSpec.tv_nsec    = waitTimeVos.tv_usec * (suseconds_t) NSECS_PER_USEC;
#elif defined(CLOCK_MONOTONIC) && defined(sem_clockwait)        // #430 avoid lint warning about sem_clockwait
        (void) clock_gettime(CLOCK_MONOTONIC, &waitTimeSpec);   // since glibc 2.30: sem_clockwait() available for use with monotonic clock
#else
        (void) clock_gettime(CLOCK_REALTIME, &waitTimeSpec);
#endif

        /* add offset */
        if (timeout >= (USECS_PER_MSEC * MSECS_PER_SEC))
        {
            /* Timeout longer than 1 sec, add sec and nsec seperately */
            waitTimeSpec.tv_sec     += timeout / (USECS_PER_MSEC * MSECS_PER_SEC);
            waitTimeSpec.tv_nsec    += (timeout % (USECS_PER_MSEC * MSECS_PER_SEC)) * NSECS_PER_USEC;
        }
        else
        {
            /* Timeout shorter than 1 sec, only add nsecs */
            waitTimeSpec.tv_nsec += timeout * NSECS_PER_USEC;
        }
        /* Carry if tv_nsec > 1.000.000.000 */
        if (waitTimeSpec.tv_nsec >= (long) (NSECS_PER_USEC * USECS_PER_MSEC * MSECS_PER_SEC))
        {
            waitTimeSpec.tv_sec++;
            waitTimeSpec.tv_nsec -= (long) (NSECS_PER_USEC * USECS_PER_MSEC * MSECS_PER_SEC);
        }
        else
        {
            /* carry not necessary */
        }
        /* take semaphore with specified timeout */
#ifdef __QNXNTO__
        rc = sem_timedwait_monotonic(&sema->sem, &waitTimeSpec);
#elif defined(CLOCK_MONOTONIC) && defined(sem_clockwait)                 // #430 avoid lint warning about sem_clockwait
        rc = sem_clockwait(&sema->sem, CLOCK_MONOTONIC, &waitTimeSpec);  // since glibc 2.30: behaves like sem_timedwait() except the time is measured against the clock specified by clockid (CLOCK_MONOTONIC or CLOCK_REALTIME)
#else
        rc = sem_timedwait(&sema->sem, &waitTimeSpec);
#endif
    }
    if (0 != rc)
    {
        /* Could not take Semaphore in time */
        retVal = VOS_SEMA_ERR;
    }
    else
    {
        /* Semaphore take success */
        retVal = VOS_NO_ERR;
    }
    return retVal;
}



/**********************************************************************************************************************/
/** Give a semaphore.
 *  Release (increase) a semaphore.
 *
 *  @param[in]      sema            semaphore handle
 */

EXT_DECL void vos_semaGive (
    VOS_SEMA_T sema)
{
    int rc = 0;

    /* Check parameter */
    if (sema == NULL)
    {
        vos_printLogStr(VOS_LOG_ERROR, "vos_semaGive() ERROR invalid parameter 'sema' == NULL\n");
    }
    else
    {
        /* release semaphore */
        rc = sem_post(&sema->sem);
        if (0 == rc)
        {
            /* Semaphore released */
        }
        else
        {
            /* Could not release Semaphore */
            vos_printLog(VOS_LOG_ERROR, "vos_semaGive() ERROR (%d) could not release semaphore\n", errno);
        }
    }
    return;
}

