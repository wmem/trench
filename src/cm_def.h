/**
 * \file cm_def.h
 *
 * \brief Common define
 * 
 * \internal
 * \par Modification history
 * - 1.00 2018-10-24 MeM : first create the file
 * \endinternal
 */

#ifndef __CM_DEF_H_
#define __CM_DEF_H_

#include "stdint.h"

#ifndef CM_NULL
#define CM_NULL    ((void*)0)
#endif

#ifndef CM_UNUSED
#define CM_UNUSED(x) ((void)(x))
#endif

#ifndef CM_ARRAY_COUNT
#define CM_ARRAY_COUNT(array) (sizeof((array)) / sizeof((array)[0]))
#endif

#ifndef CM_ALIGNS_SIZE
#define CM_ALIGNS_SIZE(size, align) (((size) + (align) - 1) & ~((align) - 1))
#endif

#ifndef cm_bool_t
#define cm_bool_t uint8_t
#endif

#ifndef CM_TRUE
#define CM_TRUE    1
#endif

#ifndef CM_FALSE
#define CM_FALSE   0
#endif

#ifndef CM_U32_TIMEOUT
#define CM_U32_TIMEOUT(start,cur,timeout) ((uint32_t)(cur - (start + timeout)) < 0xFFFFFFFF/2)
#endif

#ifndef CM_ASSERT
#define CM_ASSERT(exp)      CM_ASSERT_MSG(exp, "")
#define CM_ASSERT_MSG(exp, ...) \
if (!(exp)) {\
    cm_assert(#exp, __FUNCTION__, __LINE__, __VA_ARGS__);\
}
#endif
void cm_assert(const char* ex_str, const char* func, int line, const char* fmt, ...);

typedef int (*cm_print_t)(const char* format, ...);
typedef void (*cm_void_pfn_t)(void);
typedef void (*cm_voidp_pfn_t)(void*);
#define cm_unused_function(func)\
void func##_()\
{\
    cm_void_pfn_t pfn = (cm_void_pfn_t)func;\
    pfn();\
}

#ifndef   CM_MIN
  #define CM_MIN(a, b)         (((a) < (b)) ? (a) : (b))
#endif

#ifndef   CM_MAX
  #define CM_MAX(a, b)         (((a) > (b)) ? (a) : (b))
#endif

#define CM_ERR_ARG      (-81)

#endif /* __CM_DEF_H_ */
