#include "ZFSourceCodeMap.h"

ZF_NAMESPACE_GLOBAL_BEGIN
ZF_NAMESPACE_BEGIN(ZFSourceCodeMap)

ZFTYPEID_ACCESS_ONLY_DEFINE(Info, Info)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_VAR(v_Info, ZFPathInfo, pathInfo)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_VAR(v_Info, zfindex, line)

ZFEXPORT_VAR_DEFINE(zfbool, enable, zffalse)

// ============================================================
static ZFCoreMap<zfstring, ZFCoreArray<Info> > _ZFP_SCM_Namespace;
ZFMETHOD_FUNC_DEFINE_2(void, attachNamespace
        , ZFMP_IN(const zfstring &, v)
        , ZFMP_IN(const Info &, info)
        ) {
    if(v == zfnull) {
        return;
    }
    ZFCoreArray<Info> &list = _ZFP_SCM_Namespace[v];
    if(!list.isContain(info)) {
        list.add(info);
    }
}
ZFMETHOD_FUNC_DEFINE_2(void, detachNamespace
        , ZFMP_IN(const zfstring &, v)
        , ZFMP_IN(const Info &, info)
        ) {
    zfiter it = _ZFP_SCM_Namespace.iterFind(v);
    if(!it) {
        return;
    }
    ZFCoreArray<Info> &value = _ZFP_SCM_Namespace.iterValue(it);
    ZFCoreArrayRemoveElement(value, info);
    if(value.isEmpty()) {
        _ZFP_SCM_Namespace.iterRemove(it);
    }
}
ZFMETHOD_FUNC_DEFINE_1(ZFCoreArray<Info>, checkNamespace
        , ZFMP_IN(const zfstring &, v)
        ) {
    zfiter it = _ZFP_SCM_Namespace.iterFind(v);
    if(it) {
        return _ZFP_SCM_Namespace.iterValue(it);
    }
    else {
        return zfnull;
    }
}
ZFMETHOD_FUNC_DEFINE_2(void, listNamespace
        , ZFMP_IN(ZFCoreArray<zfstring> &, v)
        , ZFMP_IN(ZFCoreArray<ZFCoreArray<Info> > &, info)
        ) {
    for(zfiter it = _ZFP_SCM_Namespace.iter(); it; ++it) {
        v.add(_ZFP_SCM_Namespace.iterKey(it));
        info.add(_ZFP_SCM_Namespace.iterValue(it));
    }
}

// ============================================================
static ZFCoreMap<const ZFClass *, ZFCoreArray<Info> > _ZFP_SCM_Class;
ZFMETHOD_FUNC_DEFINE_2(void, attachClass
        , ZFMP_IN(const ZFClass *, v)
        , ZFMP_IN(const Info &, info)
        ) {
    if(v == zfnull) {
        return;
    }
    ZFCoreArray<Info> &list = _ZFP_SCM_Class[v];
    if(!list.isContain(info)) {
        list.add(info);
    }
}
ZFMETHOD_FUNC_DEFINE_2(void, detachClass
        , ZFMP_IN(const ZFClass *, v)
        , ZFMP_IN(const Info &, info)
        ) {
    zfiter it = _ZFP_SCM_Class.iterFind(v);
    if(!it) {
        return;
    }
    ZFCoreArray<Info> &value = _ZFP_SCM_Class.iterValue(it);
    ZFCoreArrayRemoveElement(value, info);
    if(value.isEmpty()) {
        _ZFP_SCM_Class.iterRemove(it);
    }
}
ZFMETHOD_FUNC_DEFINE_1(ZFCoreArray<Info>, checkClass
        , ZFMP_IN(const ZFClass *, v)
        ) {
    zfiter it = _ZFP_SCM_Class.iterFind(v);
    if(it) {
        return _ZFP_SCM_Class.iterValue(it);
    }
    else {
        return zfnull;
    }
}
ZFMETHOD_FUNC_DEFINE_2(void, listClass
        , ZFMP_IN(ZFCoreArray<const ZFClass *> &, v)
        , ZFMP_IN(ZFCoreArray<ZFCoreArray<Info> > &, info)
        ) {
    for(zfiter it = _ZFP_SCM_Class.iter(); it; ++it) {
        v.add(_ZFP_SCM_Class.iterKey(it));
        info.add(_ZFP_SCM_Class.iterValue(it));
    }
}

// ============================================================
static ZFCoreMap<const ZFMethod *, ZFCoreArray<Info> > _ZFP_SCM_Method;
ZFMETHOD_FUNC_DEFINE_2(void, attachMethod
        , ZFMP_IN(const ZFMethod *, v)
        , ZFMP_IN(const Info &, info)
        ) {
    if(v == zfnull) {
        return;
    }
    ZFCoreArray<Info> &list = _ZFP_SCM_Method[v];
    if(!list.isContain(info)) {
        list.add(info);
    }
}
ZFMETHOD_FUNC_DEFINE_2(void, detachMethod
        , ZFMP_IN(const ZFMethod *, v)
        , ZFMP_IN(const Info &, info)
        ) {
    zfiter it = _ZFP_SCM_Method.iterFind(v);
    if(!it) {
        return;
    }
    ZFCoreArray<Info> &value = _ZFP_SCM_Method.iterValue(it);
    ZFCoreArrayRemoveElement(value, info);
    if(value.isEmpty()) {
        _ZFP_SCM_Method.iterRemove(it);
    }
}
ZFMETHOD_FUNC_DEFINE_1(ZFCoreArray<Info>, checkMethod
        , ZFMP_IN(const ZFMethod *, v)
        ) {
    zfiter it = _ZFP_SCM_Method.iterFind(v);
    if(it) {
        return _ZFP_SCM_Method.iterValue(it);
    }
    else {
        return zfnull;
    }
}
ZFMETHOD_FUNC_DEFINE_2(void, listMethod
        , ZFMP_IN(ZFCoreArray<const ZFMethod *> &, v)
        , ZFMP_IN(ZFCoreArray<ZFCoreArray<Info> > &, info)
        ) {
    for(zfiter it = _ZFP_SCM_Method.iter(); it; ++it) {
        v.add(_ZFP_SCM_Method.iterKey(it));
        info.add(_ZFP_SCM_Method.iterValue(it));
    }
}

// ============================================================
ZF_GLOBAL_INITIALIZER_INIT_WITH_LEVEL(ZFSourceCodeMapAutoClean, ZFLevelZFFrameworkPostNormal) {
    ZFClassDataUpdateObserver().observerAdd(ZFGlobalEvent::E_ClassDataUpdate(), ZFCallbackForFunc(zfself::action));
}
ZF_GLOBAL_INITIALIZER_DESTROY(ZFSourceCodeMapAutoClean) {
    ZFClassDataUpdateObserver().observerRemove(ZFGlobalEvent::E_ClassDataUpdate(), ZFCallbackForFunc(zfself::action));
}
private:
    static void action(ZF_IN const ZFArgs &zfargs) {
        ZFClassDataUpdateData const &data = zfargs.param0().to<v_ZFClassDataUpdateData *>()->zfv;
        if(data.changeType == ZFClassDataUpdateTypeDetach) {
            if(data.changedClass) {
                _ZFP_SCM_Class.remove(data.changedClass);
            }
            if(data.changedMethod) {
                _ZFP_SCM_Method.remove(data.changedMethod);
            }
        }
    }
ZF_GLOBAL_INITIALIZER_END(ZFSourceCodeMapAutoClean)

ZFMETHOD_FUNC_DEFINE_0(zfstring, debugInfo) {
    zfstring ret;
    ret += "[";

    {
        ret += "[";
        zfbool first = zftrue;
        for(zfiter it = _ZFP_SCM_Namespace.iter(); it; ++it) {
            if(first) {
                first = zffalse;
            }
            else {
                ret += ",";
            }
            ret += _ZFP_SCM_Namespace.iterKey(it);
        }
        ret += "]";
    }
    ret += ",";
    {
        ret += "[";
        zfbool first = zftrue;
        for(zfiter it = _ZFP_SCM_Class.iter(); it; ++it) {
            if(first) {
                first = zffalse;
            }
            else {
                ret += ",";
            }
            _ZFP_SCM_Class.iterKey(it)->objectInfoTrimT(ret);
        }
        ret += "]";
    }
    ret += ",";
    {
        ret += "[";
        zfbool first = zftrue;
        for(zfiter it = _ZFP_SCM_Method.iter(); it; ++it) {
            if(first) {
                first = zffalse;
            }
            else {
                ret += ",";
            }
            _ZFP_SCM_Method.iterKey(it)->objectInfoTrimT(ret);
        }
        ret += "]";
    }

    ret += "]";
    return ret;
}

ZF_NAMESPACE_END(ZFSourceCodeMap)
ZF_NAMESPACE_GLOBAL_END

