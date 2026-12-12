/**
 * @file ZFCoreTypeDef_ClassType.h
 * @brief types for ZFFramework
 */

#ifndef _ZFI_ZFCoreTypeDef_ClassType_h_
#define _ZFI_ZFCoreTypeDef_ClassType_h_

#include "ZFCoreTypeDef_CoreType.h"
#include <cstdlib>
#include <memory>
#include <cstring>

#define _ZFP_ZFMEM_rpmalloc ZF_ENV_CPP11

// for internal debug use only
// #define _ZFP_ZFMEM_LOG_DISABLE_MEMPOOL 1
// #define _ZFP_ZFMEM_LOG 1
// #define _ZFP_ZFMEM_LOG_VERBOSE 1
// #define _ZFP_ZFMEM_LOG_LARGE_OBJECT 1

ZF_NAMESPACE_GLOBAL_BEGIN

// ============================================================
/**
 * @brief forward declaration of a class type
 */
#define zfclassFwd class
/**
 * @brief shows the class is a POD type
 */
#define zfclassPOD class
/**
 * @brief shows the class is not a POD type,
 *   but you may use it like a POD
 *   except memset it to 0
 */
#define zfclassLikePOD class
/**
 * @brief shows the class is not a POD type,
 *   you should not memset it
 *   or declare it in stack
 *   or copy value by copy constructor or operator =
 */
#define zfclassNotPOD class

/**
 * @brief dummy macro shows class inherit from another
 */
#define zfextend public

/**
 * @brief dummy macro shows that method override parent's method
 */
#define zfoverride

/**
 * @brief dummy macro shows that a method or class is designed must not to be overrided
 */
#define zffinal

/**
 * @brief dummy macro shows that a method is pure virtual method
 */
#define zfpurevirtual = 0

// ============================================================
/**
 * @brief a macro to show that a class doesn't allow copy constructor
 *
 * usage:
 * @code
 *   class YourClass {
 *       ZFCLASS_DISALLOW_COPY_CONSTRUCTOR(YourClass)
 *   };
 * @endcode
 */
#define ZFCLASS_DISALLOW_COPY_CONSTRUCTOR(ClassName) \
    private: \
        ClassName(const ClassName &); \
        ClassName &operator = (const ClassName &); \
    public:

// ============================================================
extern ZFLIB_ZFCore void *_ZFP_zfmalloc(zfindex size);
/** @brief same as malloc defined for future use, see #zfnew for more info */
#define zfmalloc(size) _ZFP_zfmalloc(size)

extern ZFLIB_ZFCore void *_ZFP_zfrealloc(void *oldPtr, zfindex newSize);
/** @brief same as realloc defined for future use, see #zfnew for more info */
#define zfrealloc(oldPtr, newSize) _ZFP_zfrealloc((oldPtr), (newSize))

extern ZFLIB_ZFCore void _ZFP_zffree(void *ptr);
/** @brief same as free defined for future use, see #zfnew for more info */
#define zffree(ptr) _ZFP_zffree(ptr)

/**
 * @brief memory management in ZFFramework
 *
 * we have these memory functions, similar to original C++ world:
 * -  zfmalloc/zfrealloc/zffree, zfnew/zfdelete, zfnewPlacement/zfdeletePlacement
 * -  zfpoolMalloc/zfpoolRealloc/zfpoolFree, zfpoolNew/zfpoolDelete
 *
 * (ZFTAG_LIMITATION) but there are some rules you must follow:
 * -  if your object has private destructor,
 *   you must declare #zfpoolDeclareFriend
 * -  if you pass base class pointer to zfdelete or zfpoolDelete,
 *   you must make sure it suits all of these conditions:
 *   -  pointer addr value is exactly same as the one returned from zfnew/zfpoolNew
 *   -  pointer type is exactly same as the one returned from zfnew/zfpoolNew,
 *     or base class has virtual destructor
 */
#define zfnew(Type, ...) (new (_ZFP_zfmalloc(sizeof(Type))) Type(__VA_ARGS__))
template<typename Type>
ZFLIB_HIDDEN inline void _ZFP_zfdelete(Type *obj) {obj->~Type(); _ZFP_zffree((void *)obj);}
/** @brief see #zfnew */
#define zfdelete(instance) _ZFP_zfdelete(instance)

/** @brief placement new defined for future use, see #zfnew for more info */
#define zfnewPlacement(buf, Type, ...) (new (buf) Type(__VA_ARGS__))
template<typename Type>
ZFLIB_HIDDEN inline void _ZFP_zfdeletePlacement(Type *obj) {obj->~Type();}
/** @brief placement delete (instance->~Type()) defined for future use, see #zfnew for more info */
#define zfdeletePlacement(instance) _ZFP_zfdeletePlacement(instance)

/** @brief use to declare friend if your type has non-public constructors */
#define zfmemDeclareFriend() \
    template<typename Type> \
    friend void ZF_NAMESPACE_GLOBAL::_ZFP_zfdelete(Type *obj); \
    template<typename Type> \
    friend void ZF_NAMESPACE_GLOBAL::_ZFP_zfdeletePlacement(Type *obj);

// ============================================================
/** @brief wrapper to memset */
inline void *zfmemset(void *p, zfint ch, zfindex size) {return memset(p, ch, (size_t)size);}
/** @brief wrapper to memcpy */
inline void *zfmemcpy(void *dst, const void *src, zfindex size) {return memcpy(dst, src, (size_t)size);}
/** @brief wrapper to memmove */
inline void *zfmemmove(void *dst, const void *src, zfindex size) {return memmove(dst, src, (size_t)size);}
/** @brief wrapper to memcmp */
inline zfint zfmemcmp(const void *p1, const void *p2, zfindex size) {return (zfint)memcmp(p1, p2, (size_t)size);}

/**
 * @brief memmove for common object type, object must support operator =
 *
 * it's all right if dst and src share same memory
 */
template<typename T_Element>
T_Element *zfmemmoveObject(T_Element *dst, const T_Element *src, zfindex count) {
    if(dst && src && count != 0 && count != zfindexMax()) {
        if(dst > src && src + count > dst) {
            const T_Element *srcEnd = src;
            src += count;
            dst += count;
            while(src > srcEnd) {
                --dst;
                --src;
                *dst = *src;
            }
        }
        else {
            const T_Element *srcEnd = src + count;
            while(src < srcEnd) {
                *dst = *src;
                ++dst;
                ++src;
            }
        }
    }
    return dst;
}

// ============================================================
/**
 * @brief dummy macro that shows the param used as required input
 */
#define ZF_IN
/**
 * @brief dummy macro that shows the param used as optional input
 */
#define ZF_IN_OPT
/**
 * @brief dummy macro that shows the param used as required output
 */
#define ZF_OUT
/**
 * @brief dummy macro that shows the param used as optional output
 */
#define ZF_OUT_OPT
/**
 * @brief dummy macro that shows the param used as required input and output
 */
#define ZF_IN_OUT
/**
 * @brief dummy macro that shows the param used as optional input and output
 */
#define ZF_IN_OUT_OPT

// ============================================================
#if _ZFP_ZFMEM_LOG_LARGE_OBJECT || _ZFP_ZFMEM_LOG
    #if defined(_MSC_VER)
        #define _ZFP_ZFMEM_LOG_PRETTY_FUNC __FUNCSIG__
    #elif defined(__GNUC__) || defined(__clang__)
        #define _ZFP_ZFMEM_LOG_PRETTY_FUNC __PRETTY_FUNCTION__
    #else
        #define _ZFP_ZFMEM_LOG_PRETTY_FUNC "?"
    #endif
#endif

// ============================================================
#if _ZFP_ZFMEM_LOG_LARGE_OBJECT
    extern ZFLIB_ZFCore zfindex _ZFP_ZFMEM_LOG_LARGE_OBJECT_action(zfindex size, const char *file, const char *func, int line, const char *prettyFunc);
    #undef zfmalloc
    #define zfmalloc(size) _ZFP_zfmalloc(_ZFP_ZFMEM_LOG_LARGE_OBJECT_action((size), __FILE__, __FUNCTION__, __LINE__, _ZFP_ZFMEM_LOG_PRETTY_FUNC))
    #undef zfrealloc
    #define zfrealloc(oldPtr, newSize) _ZFP_zfrealloc((oldPtr), _ZFP_ZFMEM_LOG_LARGE_OBJECT_action((newSize), __FILE__, __FUNCTION__, __LINE__, _ZFP_ZFMEM_LOG_PRETTY_FUNC))
    #undef zfnew
    #define zfnew(Type, ...) (new (_ZFP_zfmalloc(_ZFP_ZFMEM_LOG_LARGE_OBJECT_action(sizeof(Type), __FILE__, __FUNCTION__, __LINE__, _ZFP_ZFMEM_LOG_PRETTY_FUNC))) Type(__VA_ARGS__))
#endif

#if _ZFP_ZFMEM_LOG
    extern ZFLIB_ZFCore void _ZFP_ZFMEM_LOG_printStatus(int countThreshold = 10, int sizeThresHold = 512);
    extern ZFLIB_ZFCore void _ZFP_ZFMEM_LOG_logNew(void *p, const char *action, size_t size, const char *file, const char *func, int line, const char *prettyFunc);
    extern ZFLIB_ZFCore void _ZFP_ZFMEM_LOG_logDelete(void *p, const char *action, const char *file, const char *func, int line, const char *prettyFunc);

    inline void *_ZFP_ZFMEM_LOG_zfmalloc(zfindex size, const char *file, const char *func, int line, const char *prettyFunc) {
        void *ret = _ZFP_zfmalloc(size);
        _ZFP_ZFMEM_LOG_logNew(ret, "zfmalloc         ", (size_t)size, file, func, line, prettyFunc);
        return ret;
    }
    #undef zfmalloc
    #if _ZFP_ZFMEM_LOG_LARGE_OBJECT
        #define zfmalloc(size) _ZFP_ZFMEM_LOG_zfmalloc(_ZFP_ZFMEM_LOG_LARGE_OBJECT_action((size), __FILE__, __FUNCTION__, __LINE__, _ZFP_ZFMEM_LOG_PRETTY_FUNC), __FILE__, __FUNCTION__, __LINE__, _ZFP_ZFMEM_LOG_PRETTY_FUNC)
    #else
        #define zfmalloc(size) _ZFP_ZFMEM_LOG_zfmalloc((size), __FILE__, __FUNCTION__, __LINE__, _ZFP_ZFMEM_LOG_PRETTY_FUNC)
    #endif

    inline void *_ZFP_ZFMEM_LOG_zfrealloc(void *oldPtr, zfindex newSize, const char *file, const char *func, int line, const char *prettyFunc) {
        _ZFP_ZFMEM_LOG_logDelete(oldPtr, "zfreallocD       ", file, func, line, prettyFunc);
        void *ret = _ZFP_zfrealloc(oldPtr, newSize);
        _ZFP_ZFMEM_LOG_logNew(ret, "zfrealloc        ", (size_t)newSize, file, func, line, prettyFunc);
        return ret;
    }
    #undef zfrealloc
    #if _ZFP_ZFMEM_LOG_LARGE_OBJECT
        #define zfrealloc(oldPtr, newSize) _ZFP_ZFMEM_LOG_zfrealloc((oldPtr), _ZFP_ZFMEM_LOG_LARGE_OBJECT_action((newSize), __FILE__, __FUNCTION__, __LINE__, _ZFP_ZFMEM_LOG_PRETTY_FUNC), __FILE__, __FUNCTION__, __LINE__, _ZFP_ZFMEM_LOG_PRETTY_FUNC)
    #else
        #define zfrealloc(oldPtr, newSize) _ZFP_ZFMEM_LOG_zfrealloc((oldPtr), (newSize), __FILE__, __FUNCTION__, __LINE__, _ZFP_ZFMEM_LOG_PRETTY_FUNC)
    #endif

    #undef zffree
    #define zffree(ptr) _ZFP_zffree(_ZFP_ZFMEM_LOG_delete((ptr), "zffree           "))

    template<typename T>
    T *_ZFP_ZFMEM_LOG_new_action(T *p, const char *action, const char *file, const char *func, int line, const char *prettyFunc) {
        _ZFP_ZFMEM_LOG_logNew((void *)p, action, sizeof(T), file, func, line, prettyFunc);
        return p;
    }
    template<typename T>
    T *_ZFP_ZFMEM_LOG_delete_action(T *p, const char *action, const char *file, const char *func, int line, const char *prettyFunc) {
        _ZFP_ZFMEM_LOG_logDelete((void *)p, action, file, func, line, prettyFunc);
        return p;
    }
    #define _ZFP_ZFMEM_LOG_new(p, action) _ZFP_ZFMEM_LOG_new_action((p), action, __FILE__, __FUNCTION__, __LINE__, _ZFP_ZFMEM_LOG_PRETTY_FUNC)
    #define _ZFP_ZFMEM_LOG_delete(p, action) _ZFP_ZFMEM_LOG_delete_action((p), action, __FILE__, __FUNCTION__, __LINE__, _ZFP_ZFMEM_LOG_PRETTY_FUNC)

    #undef zfnew
    #if _ZFP_ZFMEM_LOG_LARGE_OBJECT
        #define zfnew(Type, ...) _ZFP_ZFMEM_LOG_new((new (_ZFP_zfmalloc(_ZFP_ZFMEM_LOG_LARGE_OBJECT_action(sizeof(Type), __FILE__, __FUNCTION__, __LINE__, _ZFP_ZFMEM_LOG_PRETTY_FUNC))) Type(__VA_ARGS__)), "zfnew            ")
    #else
        #define zfnew(Type, ...) _ZFP_ZFMEM_LOG_new((new (_ZFP_zfmalloc(sizeof(Type))) Type(__VA_ARGS__)), "zfnew            ")
    #endif
    #undef zfdelete
    #define zfdelete(instance) _ZFP_zfdelete(_ZFP_ZFMEM_LOG_delete((instance), "zfdelete         "))

    #undef zfnewPlacement
    #define zfnewPlacement(buf, Type, ...) _ZFP_ZFMEM_LOG_new((new (buf) Type(__VA_ARGS__)), "zfnewPlacement   ")
    #undef zfdeletePlacement
    #define zfdeletePlacement(instance) _ZFP_zfdeletePlacement(_ZFP_ZFMEM_LOG_delete((instance), "zfdeletePlacement"))
#endif

ZF_NAMESPACE_GLOBAL_END

#endif // #ifndef _ZFI_ZFCoreTypeDef_ClassType_h_

