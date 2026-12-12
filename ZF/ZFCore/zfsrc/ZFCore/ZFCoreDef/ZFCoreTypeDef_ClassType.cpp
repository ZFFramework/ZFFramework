#include "ZFCoreTypeDef_ClassType.h"

#if _ZFP_ZFMEM_rpmalloc
#include "../../../zfsrc_ext/ZFImpl/_repo/rpmalloc/rpmalloc.h"
#endif

ZF_NAMESPACE_GLOBAL_BEGIN

// ============================================================
#if _ZFP_ZFMEM_rpmalloc
    void *_ZFP_zfmalloc(zfindex size) {
        return rpmalloc((size_t)size);
    }
    void *_ZFP_zfrealloc(void *oldPtr, zfindex newSize) {
        return rprealloc(oldPtr, (size_t)newSize);
    }
    void _ZFP_zffree(void *ptr) {
        rpfree(ptr);
    }
#else
    void *_ZFP_zfmalloc(zfindex size) {
        return malloc((size_t)size);
    }
    void *_ZFP_zfrealloc(void *oldPtr, zfindex newSize) {
        return realloc(oldPtr, (size_t)newSize);
    }
    void _ZFP_zffree(void *ptr) {
        free(ptr);
    }
#endif

ZF_NAMESPACE_GLOBAL_END

// ============================================================
#if _ZFP_ZFMEM_LOG_LARGE_OBJECT || _ZFP_ZFMEM_LOG
ZF_NAMESPACE_GLOBAL_BEGIN
static const char *_ZFP_ZFMEM_LOG_file(const char *file) {
    const char *fileEnd = file;
    while(*fileEnd) {++fileEnd;}
    const char *fileStart = fileEnd;
    while(fileStart > file && (*fileStart != '/' && *fileStart != '\\')) {--fileStart;}
    if(*fileStart == '/' || *fileStart == '\\') {++fileStart;}
    return fileStart;
}
ZF_NAMESPACE_GLOBAL_END
#endif

// ============================================================
#if _ZFP_ZFMEM_LOG_LARGE_OBJECT
#include "../ZFObjectDef/ZFObjectImpl.h"
ZF_NAMESPACE_GLOBAL_BEGIN
zfindex _ZFP_ZFMEM_LOG_LARGE_OBJECT_action(zfindex size, const char *file, const char *func, int line, const char *prettyFunc) {
#if 0
    if(size >= 512) {
        file = _ZFP_ZFMEM_LOG_file(file);
        if(zftrue
                // && zfstringFind(file, "xxx") != zfindexMax()
                // && zfstringFind(func, "xxx") != zfindexMax()
                ) {
            file = _ZFP_ZFMEM_LOG_file(file);
        }
    }
#endif
    return size;
}
ZF_NAMESPACE_GLOBAL_END
#endif

// ============================================================
#if _ZFP_ZFMEM_LOG
#include "zfimplLog.h"
#define _ZFP_ZFMemLog(fmt, ...) zfimplLog("[ZFMem] " fmt, ##__VA_ARGS__)
#include "../ZFSTLWrapper/zfstlmap.h"
#include "../ZFSTLWrapper/zfstlstring.h"
#include "../ZFSTLWrapper/zfstldeque.h"
#include "../ZFObjectDef/ZFObjectImpl.h"
ZF_NAMESPACE_GLOBAL_BEGIN

class _ZFP_ZFMEM_LOG_Info {
public:
    size_t size;
    zfstlstring hint;
public:
    bool operator < (_ZFP_ZFMEM_LOG_Info const &ref) const {
        return size < ref.size || (size == ref.size && hint.compare(ref.hint) < 0);
    }
};

static void _ZFP_ZFMEM_LOG_hint(zfstlstring &hint, const char *action, size_t size, const char *file, const char *func, int line, const char *prettyFunc) {
    hint += action;
    char buf[32];
    snprintf(buf, sizeof(buf), "%6u", (unsigned int)size);
    hint += buf;
    hint += " [";
    hint += _ZFP_ZFMEM_LOG_file(file);
    hint += ' ';
    hint += func;
    hint += ' ';
    snprintf(buf, sizeof(buf), "%d", line);
    hint += buf;
    hint += "] ";
    hint += prettyFunc;
}

static zfstlmap<void *, _ZFP_ZFMEM_LOG_Info> &_ZFP_ZFMEM_LOG_d(void) {
    static zfstlmap<void *, _ZFP_ZFMEM_LOG_Info> d;
    return d;
}

void _ZFP_ZFMEM_LOG_logNew(void *p, const char *action, size_t size, const char *file, const char *func, int line, const char *prettyFunc) {
    zfstlmap<void *, _ZFP_ZFMEM_LOG_Info> &d = _ZFP_ZFMEM_LOG_d();
    _ZFP_ZFMEM_LOG_Info &info = d[p];
    info.size = size;
    info.hint.clear();
    _ZFP_ZFMEM_LOG_hint(info.hint, action, size, file, func, line, prettyFunc);

    #if _ZFP_ZFMEM_LOG_VERBOSE
    _ZFP_ZFMemLog("%p %s", p, info.hint.c_str());
    #endif
}
void _ZFP_ZFMEM_LOG_logDelete(void *p, const char *action, const char *file, const char *func, int line, const char *prettyFunc) {
    if(!p) {
        return;
    }

    #if _ZFP_ZFMEM_LOG_VERBOSE
    zfstlstring hint;
    _ZFP_ZFMEM_LOG_hint(hint, action, 0, file, func, line, prettyFunc);
    _ZFP_ZFMemLog("%p %s", p, hint.c_str());
    #endif

    zfstlmap<void *, _ZFP_ZFMEM_LOG_Info> &d = _ZFP_ZFMEM_LOG_d();
    d.erase(p);
}

void _ZFP_ZFMEM_LOG_printStatus(int countThreshold /* = 10 */, int sizeThresHold /* = 512 */) {
    zfstlmap<_ZFP_ZFMEM_LOG_Info, zfint> m;
    zfstlmap<void *, _ZFP_ZFMEM_LOG_Info> &d = _ZFP_ZFMEM_LOG_d();
    for(zfstlmap<void *, _ZFP_ZFMEM_LOG_Info>::iterator it = d.begin(); it != d.end(); ++it) {
        ++(m[it->second]);
    }
    _ZFP_ZFMemLog("============================================================");
    zfstldeque<int> countList;
    zfstldeque<zfstlstring> hintList;
    for(zfstlmap<_ZFP_ZFMEM_LOG_Info, zfint>::iterator it = m.begin(); it != m.end(); ++it) {
        if(it->second >= countThreshold || it->first.size >= (size_t)sizeThresHold) {
            int count = it->second;
            size_t index = 0;
            while(index < countList.size() && count < countList[index]) {++index;}
            countList.insert(countList.begin() + index, count);
            hintList.insert(hintList.begin() + index, it->first.hint);
        }
    }
    for(zfstlsize i = 0; i < countList.size(); ++i) {
        _ZFP_ZFMemLog("%8d %s", countList[i], hintList[i].c_str());
    }
    _ZFP_ZFMemLog("------------------------------------------------------------");
}

ZFMETHOD_FUNC_DEFINE_2(void, ZFMEM_LOG_printStatus
        , ZFMP_IN_OPT(zfindex, countThreshold, 10)
        , ZFMP_IN_OPT(zfindex, sizeThresHold, 512)
        ) {
    _ZFP_ZFMEM_LOG_printStatus((int)countThreshold, (int)sizeThresHold);
}

ZFMETHOD_FUNC_DEFINE_3(void, ZFMEM_LOG_DEBUG
        , ZFMP_IN_OPT(zfindex, sizeThresHold, 512)
        , ZFMP_IN_OPT(const ZFCoreArray<zfstring> &, matchText, zfnull)
        , ZFMP_IN_OPT(const ZFCoreArray<zfstring> &, excludeText, zfnull)
        ) {
    zfstlmap<void *, _ZFP_ZFMEM_LOG_Info> &d = _ZFP_ZFMEM_LOG_d();
    _ZFP_ZFMemLog("============================================================");
    for(zfstlmap<void *, _ZFP_ZFMEM_LOG_Info>::iterator it = d.begin(); it != d.end(); ++it) {
        _ZFP_ZFMEM_LOG_Info const &info = it->second;
        if(info.size <= sizeThresHold) {
            continue;
        }
        zfbool excluded = zffalse;
        for(zfindex i = excludeText.count() - 1; i != zfindexMax(); --i) {
            if(zfstringFind(info.hint.c_str(), excludeText[i]) != zfindexMax()) {
                excluded = zftrue;
                break;
            }
        }
        if(excluded) {
            continue;
        }
        if(!matchText.isEmpty()) {
            excluded = zftrue;
            for(zfindex i = matchText.count() - 1; i != zfindexMax(); --i) {
                if(zfstringFind(info.hint.c_str(), matchText[i]) != zfindexMax()) {
                    excluded = zffalse;
                    break;
                }
            }
            if(excluded) {
                continue;
            }
        }
        void *p = it->first;
        const char *hint = info.hint.c_str();
        _ZFP_ZFMemLog("%p %s", p, hint);
    }
    _ZFP_ZFMemLog("------------------------------------------------------------");
}

ZF_NAMESPACE_GLOBAL_END
#endif

