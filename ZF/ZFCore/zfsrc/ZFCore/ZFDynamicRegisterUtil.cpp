#include "ZFDynamicRegisterUtil.h"

#include "ZFSTLWrapper/zfstlhashmap.h"

ZF_NAMESPACE_GLOBAL_BEGIN
/* ZFMETHOD_MAX_PARAM */

ZFTYPEID_ACCESS_ONLY_DEFINE(ZFDynamicImplementInfo, ZFDynamicImplementInfo)
ZFOUTPUT_TYPE_DEFINE(ZFDynamicImplementInfo, {
    zfstringAppend(s, "(%s : %s)"
            , v.cls ? v.cls->classNameFull() : zfstring()
            , v.clsToImplement ? v.clsToImplement->classNameFull() : zfstring()
            );
})
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_VAR(v_ZFDynamicImplementInfo, const ZFClass *, cls)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_VAR(v_ZFDynamicImplementInfo, const ZFClass *, clsToImplement)

ZFTYPEID_ACCESS_ONLY_DEFINE(ZFDynamicPropLifeCycleInfo, ZFDynamicPropLifeCycleInfo)
ZFOUTPUT_TYPE_DEFINE(ZFDynamicPropLifeCycleInfo, {
    zfstringAppend(s, "(%s::%s.%s)"
            , v.ownerClassOrNull ? v.ownerClassOrNull->classNameFull() : zfstring()
            , v.property ? v.property->propertyName() : zfstring()
            , v.lifeCycle
            );
})
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_VAR(v_ZFDynamicPropLifeCycleInfo, const ZFProperty *, property)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_VAR(v_ZFDynamicPropLifeCycleInfo, const ZFClass *, ownerClassOrNull)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_VAR(v_ZFDynamicPropLifeCycleInfo, ZFPropertyLifeCycle, lifeCycle)

ZFTYPEID_ACCESS_ONLY_DEFINE(ZFDynamicEventImplInfo, ZFDynamicEventImplInfo)
ZFOUTPUT_TYPE_DEFINE(ZFDynamicEventImplInfo, {
    zfstringAppend(s, "(%s::%s)"
            , v.cls ? v.cls->classNameFull() : zfstring()
            , v.eventId != zfidentityInvalid() ? ZFEventNameForId(v.eventId) : zfstring()
            );
})
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_VAR(v_ZFDynamicEventImplInfo, const ZFClass *, cls)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_VAR(v_ZFDynamicEventImplInfo, zfidentity, eventId)

// ============================================================
static void _ZFP_ZFDynamicEventImplDetach(ZF_IN const ZFDynamicEventImplInfo &info);
zfclassLikePOD _ZFP_ZFDynamicGlobalStateType {
public:
    ZFCoreArray<const ZFClass *> allClass;
    ZFCoreArray<ZFDynamicImplementInfo> allImplement;
    ZFCoreArray<const ZFClass *> allEnum;
    ZFCoreArray<const ZFMethod *> allMethod;
    ZFCoreArray<const ZFProperty *> allProperty;
    ZFCoreArray<ZFDynamicPropLifeCycleInfo> allPropertyLifeCycle;
    ZFCoreArray<zfidentity> allEvent;
    ZFCoreArray<ZFDynamicEventImplInfo> allEventImpl;

public:
    void removeAll(void) {
        ZFCoreMutexLocker();

        if(!this->allEventImpl.isEmpty()) {
            ZFCoreArray<ZFDynamicEventImplInfo> allEventImpl = this->allEventImpl;
            this->allEventImpl = ZFCoreArray<ZFDynamicEventImplInfo>();
            for(zfindex i = allEventImpl.count() - 1; i != zfindexMax(); --i) {
                _ZFP_ZFDynamicEventImplDetach(allEventImpl[i]);
            }
        }

        if(!this->allEvent.isEmpty()) {
            ZFCoreArray<zfidentity> allEvent = this->allEvent;
            this->allEvent = ZFCoreArray<zfidentity>();
            for(zfindex i = allEvent.count() - 1; i != zfindexMax(); --i) {
                ZFEventDynamicUnregister(allEvent[i]);
            }
        }

        if(!this->allMethod.isEmpty()) {
            ZFCoreArray<const ZFMethod *> allMethod = this->allMethod;
            this->allMethod = ZFCoreArray<const ZFMethod *>();
            for(zfindex i = allMethod.count() - 1; i != zfindexMax(); --i) {
                ZFMethodDynamicUnregister(allMethod[i]);
            }
        }

        if(!this->allPropertyLifeCycle.isEmpty()) {
            ZFCoreArray<ZFDynamicPropLifeCycleInfo> allPropertyLifeCycle = this->allPropertyLifeCycle;
            this->allPropertyLifeCycle = ZFCoreArray<ZFDynamicPropLifeCycleInfo>();
            for(zfindex i = allPropertyLifeCycle.count() - 1; i != zfindexMax(); --i) {
                ZFDynamicPropLifeCycleInfo const &info = allPropertyLifeCycle[i];
                ZFPropertyDynamicUnregisterLifeCycle(info.property, info.ownerClassOrNull, info.lifeCycle);
            }
        }

        if(!this->allProperty.isEmpty()) {
            ZFCoreArray<const ZFProperty *> allProperty = this->allProperty;
            this->allProperty = ZFCoreArray<const ZFProperty *>();
            for(zfindex i = allProperty.count() - 1; i != zfindexMax(); --i) {
                ZFPropertyDynamicUnregister(allProperty[i]);
            }
        }

        if(!this->allEnum.isEmpty()) {
            ZFCoreArray<const ZFClass *> allEnum = this->allEnum;
            this->allEnum = ZFCoreArray<const ZFClass *>();
            for(zfindex i = allEnum.count() - 1; i != zfindexMax(); --i) {
                ZFEnumDynamicUnregister(allEnum[i]);
            }
        }

        if(!this->allImplement.isEmpty()) {
            ZFCoreArray<ZFDynamicImplementInfo> allImplement = this->allImplement;
            this->allImplement = ZFCoreArray<ZFDynamicImplementInfo>();
            for(zfindex i = allImplement.count() - 1; i != zfindexMax(); --i) {
                ZFDynamicImplementInfo const &info = allImplement[i];
                ZFImplementDynamicUnregister(info.cls, info.clsToImplement);
            }
        }

        if(!this->allClass.isEmpty()) {
            ZFCoreArray<const ZFClass *> allClass = this->allClass;
            this->allClass = ZFCoreArray<const ZFClass *>();
            for(zfindex i = allClass.count() - 1; i != zfindexMax(); --i) {
                ZFClassDynamicUnregister(allClass[i]);
            }
        }
    }
};
static _ZFP_ZFDynamicGlobalStateType &_ZFP_ZFDynamicGlobalState(void) {
    static _ZFP_ZFDynamicGlobalStateType d;
    return d;
}

ZF_GLOBAL_INITIALIZER_INIT_WITH_LEVEL(ZFDynamicAutoCleanup, ZFLevelZFFrameworkNormal) {
}
ZF_GLOBAL_INITIALIZER_DESTROY(ZFDynamicAutoCleanup) {
    _ZFP_ZFDynamicGlobalState().removeAll();
}
ZF_GLOBAL_INITIALIZER_END(ZFDynamicAutoCleanup)

// ============================================================
zfclassLikePOD _ZFP_ZFDynamicRegScopeInfo {
public:
    typedef enum {
        ScopeType_NS,
        ScopeType_class,
        ScopeType_enum,
    } ScopeType;
public:
    zfclassLikePOD EnumInfo {
    public:
        zfstring enumClassNameFull;
        zfuint enumDefault;
        zfbool enumIsFlags;
        zfuint enumValueNext;
        ZFCoreArray<zfuint> enumValues;
        ZFCoreArray<zfstring> enumNames;
    };
    typedef union {
        zfstring *NS; // for NSBegin, full namespace, including nested
        const ZFClass *cls; // for classBegin
        EnumInfo *enumInfo; // for enumBegin
    } D;
public:
    ScopeType scopeType;
    D d;
public:
    zfstring scopeNS(void) {
        switch(this->scopeType) {
            case ScopeType_NS:
                return *(d.NS);
            case ScopeType_class:
                return d.cls->classNameFull();
            case ScopeType_enum:
                return d.enumInfo->enumClassNameFull;
            default:
                return zfnull;
        }
    }
public:
    _ZFP_ZFDynamicRegScopeInfo(ScopeType scopeType)
    : scopeType(scopeType)
    {
        if(scopeType == ScopeType_enum) {
            d.enumInfo = zfpoolNew(EnumInfo);
        }
        else {
            zfmemset(&d, 0, sizeof(D));
        }
    }
    ~_ZFP_ZFDynamicRegScopeInfo(void) {
        switch(scopeType) {
            case ScopeType_NS:
                zfpoolDelete(d.NS);
                break;
            case ScopeType_class:
                break;
            case ScopeType_enum:
                zfpoolDelete(d.enumInfo);
                break;
            default:
                break;
        }
    }
};
zfclassNotPOD _ZFP_ZFDynamicPrivate {
public:
    // global
    zfuint refCount;
    zfbool errorOccurred;

    // scope
    ZFCoreArray<_ZFP_ZFDynamicRegScopeInfo *> scopeList;

    // state
    ZFCoreArray<const ZFClass *> allClass;
    ZFCoreArray<ZFDynamicImplementInfo> allImplement;
    ZFCoreArray<const ZFClass *> allEnum;
    ZFCoreArray<const ZFMethod *> allMethod;
    ZFCoreArray<const ZFProperty *> allProperty;
    ZFCoreArray<ZFDynamicPropLifeCycleInfo> allPropertyLifeCycle;
    ZFCoreArray<zfidentity> allEvent;
    ZFCoreArray<ZFDynamicEventImplInfo> allEventImpl;
public:
    _ZFP_ZFDynamicPrivate(void)
    : refCount(1)
    , errorOccurred(zffalse)
    , scopeList()
    , allClass()
    , allImplement()
    , allEnum()
    , allMethod()
    , allProperty()
    , allPropertyLifeCycle()
    , allEvent()
    , allEventImpl()
    {
    }
    ~_ZFP_ZFDynamicPrivate(void) {
        if(!this->errorOccurred) {
            this->scopeCheck_all();
        }
        while(!this->scopeList.isEmpty()) {
            _ZFP_ZFDynamicRegScopeInfo *scope = ZFCoreArrayRemoveLastAndGet(this->scopeList);
            zfpoolDelete(scope);
        }
    }
public:
    void error(ZF_IN const zfstring &errorHint) {
        this->errorOccurred = zftrue;
        if(!ZFDynamic::errorCallbacks().isEmpty()) {
            zfstring s;
            s += errorHint;
            s += "\n";

            for(zfindex i = 0; i < ZFDynamic::errorCallbacks().count(); ++i) {
                ZFDynamic::errorCallbacks()[i].execute(s.cString(), s.length());
            }
        }
    }
public:
    zfstring typeIdFix(ZF_IN const zfstring &v) {
        for(zfindex i = this->scopeList.count() - 1; i != zfindexMax(); --i) {
            _ZFP_ZFDynamicRegScopeInfo *scope = this->scopeList.get(i);
            if(scope->scopeType == _ZFP_ZFDynamicRegScopeInfo::ScopeType_enum) {
                continue;
            }
            zfstring tmp = zfstr("%s.%s", scope->scopeNS(), v);
            if(ZFClass::classForName(tmp) != zfnull
                    || ZFTypeInfoForName(tmp) != zfnull
                    ) {
                return tmp;
            }
        }
        return v;
    }
    ZFMP typeIdFix(ZF_IN const ZFMP &mp) {
        if(mp.paramCount() == 0) {
            return mp;
        }
        ZFMP mpFix;
        for(zfindex i = 0; i < mp.paramCount(); ++i) {
            mpFix.mpWithInit(
                    mp.paramTypeIdAt(i)
                    , mp.paramNameAt(i)
                    , mp.paramDefaultValueCallbackAt(i)
                    );
        }
        return mpFix;
    }
public:
    zfbool scopeCheck_all(void) {
        if(this->scopeList.isEmpty()) {
            return zftrue;
        }
        else {
            _ZFP_ZFDynamicRegScopeInfo *scope = ZFCoreArrayGetLast(this->scopeList);
            switch(scope->scopeType) {
                case _ZFP_ZFDynamicRegScopeInfo::ScopeType_NS:
                    this->error(zfstr("%s not closed, have you forgot NSEnd?", scope->d.NS));
                    return zffalse;
                case _ZFP_ZFDynamicRegScopeInfo::ScopeType_class:
                    this->error(zfstr("%s not closed, have you forgot classEnd?", scope->d.cls->classNameFull()));
                    return zffalse;
                case _ZFP_ZFDynamicRegScopeInfo::ScopeType_enum:
                    this->error(zfstr("%s not closed, have you forgot enumEnd?", scope->d.enumInfo->enumClassNameFull));
                    return zffalse;
                default:
                    return zftrue;
            }
        }
    }
    zfbool scopeCheck_NS(void) {
        if(this->scopeList.isEmpty()) {
            return zftrue;
        }
        else {
            _ZFP_ZFDynamicRegScopeInfo *scope = ZFCoreArrayGetLast(this->scopeList);
            switch(scope->scopeType) {
                case _ZFP_ZFDynamicRegScopeInfo::ScopeType_class:
                    this->error(zfstr("%s not closed, have you forgot classEnd?", scope->d.cls->classNameFull()));
                    return zffalse;
                case _ZFP_ZFDynamicRegScopeInfo::ScopeType_enum:
                    this->error(zfstr("%s not closed, have you forgot enumEnd?", scope->d.enumInfo->enumClassNameFull));
                    return zffalse;
                default:
                    return zftrue;
            }
        }
    }
    zfbool scopeCheck_class(void) {
        if(this->scopeList.isEmpty()) {
            return zftrue;
        }
        else {
            _ZFP_ZFDynamicRegScopeInfo *scope = ZFCoreArrayGetLast(this->scopeList);
            switch(scope->scopeType) {
                case _ZFP_ZFDynamicRegScopeInfo::ScopeType_enum:
                    this->error(zfstr("%s not closed, have you forgot enumEnd?", scope->d.enumInfo->enumClassNameFull));
                    return zffalse;
                default:
                    return zftrue;
            }
        }
    }
    zfbool scopeCheck_enum(void) {
        if(this->scopeList.isEmpty()) {
            return zftrue;
        }
        else {
            _ZFP_ZFDynamicRegScopeInfo *scope = ZFCoreArrayGetLast(this->scopeList);
            switch(scope->scopeType) {
                case _ZFP_ZFDynamicRegScopeInfo::ScopeType_enum:
                    this->error(zfstr("%s not closed, have you forgot enumEnd?", scope->d.enumInfo->enumClassNameFull));
                    return zffalse;
                default:
                    return zftrue;
            }
        }
    }
public:
    void removeAll(void) {
        ZFCoreMutexLocker();
        _ZFP_ZFDynamicGlobalStateType &g = _ZFP_ZFDynamicGlobalState();

        if(!this->allEventImpl.isEmpty()) {
            ZFCoreArray<ZFDynamicEventImplInfo> allEventImpl = this->allEventImpl;
            this->allEventImpl = ZFCoreArray<ZFDynamicEventImplInfo>();
            for(zfindex i = allEventImpl.count() - 1; i != zfindexMax(); --i) {
                _ZFP_ZFDynamicEventImplDetach(allEventImpl[i]);
                ZFCoreArrayRemoveElement(g.allEventImpl, allEventImpl[i]);
            }
        }

        if(!this->allEvent.isEmpty()) {
            ZFCoreArray<zfidentity> allEvent = this->allEvent;
            this->allEvent = ZFCoreArray<zfidentity>();
            for(zfindex i = allEvent.count() - 1; i != zfindexMax(); --i) {
                ZFEventDynamicUnregister(allEvent[i]);
                ZFCoreArrayRemoveElement(g.allEvent, allEvent[i]);
            }
        }

        if(!this->allMethod.isEmpty()) {
            ZFCoreArray<const ZFMethod *> allMethod = this->allMethod;
            this->allMethod = ZFCoreArray<const ZFMethod *>();
            for(zfindex i = allMethod.count() - 1; i != zfindexMax(); --i) {
                ZFMethodDynamicUnregister(allMethod[i]);
                ZFCoreArrayRemoveElement(g.allMethod, allMethod[i]);
            }
        }

        if(!this->allPropertyLifeCycle.isEmpty()) {
            ZFCoreArray<ZFDynamicPropLifeCycleInfo> allPropertyLifeCycle = this->allPropertyLifeCycle;
            this->allPropertyLifeCycle = ZFCoreArray<ZFDynamicPropLifeCycleInfo>();
            for(zfindex i = allPropertyLifeCycle.count() - 1; i != zfindexMax(); --i) {
                ZFDynamicPropLifeCycleInfo const &info = allPropertyLifeCycle[i];
                ZFPropertyDynamicUnregisterLifeCycle(info.property, info.ownerClassOrNull, info.lifeCycle);
                for(zfindex i = g.allPropertyLifeCycle.count() - 1; i != zfindexMax(); --i) {
                    if(zfcmpPOD(g.allPropertyLifeCycle[i], info) == 0) {
                        g.allPropertyLifeCycle.remove(i);
                        break;
                    }
                }
            }
        }

        if(!this->allProperty.isEmpty()) {
            ZFCoreArray<const ZFProperty *> allProperty = this->allProperty;
            this->allProperty = ZFCoreArray<const ZFProperty *>();
            for(zfindex i = allProperty.count() - 1; i != zfindexMax(); --i) {
                ZFPropertyDynamicUnregister(allProperty[i]);
                ZFCoreArrayRemoveElement(g.allProperty, allProperty[i]);
            }
        }

        if(!this->allEnum.isEmpty()) {
            ZFCoreArray<const ZFClass *> allEnum = this->allEnum;
            this->allEnum = ZFCoreArray<const ZFClass *>();
            for(zfindex i = allEnum.count() - 1; i != zfindexMax(); --i) {
                ZFEnumDynamicUnregister(allEnum[i]);
                ZFCoreArrayRemoveElement(g.allEnum, allEnum[i]);
            }
        }

        if(!this->allImplement.isEmpty()) {
            ZFCoreArray<ZFDynamicImplementInfo> allImplement = this->allImplement;
            this->allImplement = ZFCoreArray<ZFDynamicImplementInfo>();
            for(zfindex i = allImplement.count() - 1; i != zfindexMax(); --i) {
                ZFDynamicImplementInfo const &info = allImplement[i];
                ZFImplementDynamicUnregister(info.cls, info.clsToImplement);
                for(zfindex i = g.allImplement.count() - 1; i != zfindexMax(); --i) {
                    if(zfcmpPOD(g.allImplement[i], info) == 0) {
                        g.allImplement.remove(i);
                        break;
                    }
                }
            }
        }

        if(!this->allClass.isEmpty()) {
            ZFCoreArray<const ZFClass *> allClass = this->allClass;
            this->allClass = ZFCoreArray<const ZFClass *>();
            for(zfindex i = allClass.count() - 1; i != zfindexMax(); --i) {
                ZFClassDynamicUnregister(allClass[i]);
                ZFCoreArrayRemoveElement(g.allClass, allClass[i]);
            }
        }

        this->errorOccurred = zffalse;

        while(!this->scopeList.isEmpty()) {
            _ZFP_ZFDynamicRegScopeInfo *scope = ZFCoreArrayRemoveLastAndGet(this->scopeList);
            zfpoolDelete(scope);
        }
    }
};

// ============================================================
ZFDynamic::ZFDynamic(void)
: d(zfpoolNew(_ZFP_ZFDynamicPrivate))
{
}
ZFDynamic::ZFDynamic(ZF_IN const ZFDynamic &ref)
: d(ref.d)
{
    ++(d->refCount);
}
ZFDynamic::~ZFDynamic(void) {
    --(d->refCount);
    if(d->refCount == 0) {
        zfpoolDelete(d);
    }
}
ZFDynamic &ZFDynamic::operator = (ZF_IN const ZFDynamic &ref) {
    ++(ref.d->refCount);
    --(d->refCount);
    if(d->refCount == 0) {
        zfpoolDelete(d);
    }
    d = ref.d;
    return *this;
}
zfbool ZFDynamic::operator == (ZF_IN const ZFDynamic &ref) const {
    return (d == ref.d);
}

void ZFDynamic::exportTag(
        ZF_IN_OUT const ZFOutput &output
        , ZF_IN_OPT zfbool exportScope /* = zffalse */
        , ZF_IN_OPT zfbool exportInternal /* = zftrue */
        ) {
    if(!output) {
        return;
    }

    ZFCoreArray<const ZFClass *> allClass;
    ZFClassGetAllT(allClass);

    ZFCoreArray<const ZFMethod *> allMethod;
    ZFMethodGetAllT(allMethod);

    ZFCoreArray<const ZFTypeInfo *> allTypeId;
    ZFTypeInfoGetAllT(allTypeId);

    ZFCoreArray<zfstring> allNamespace;
    ZFNamespaceGetAllT(allNamespace);

    ZFCoreSet<zfstring> tags;

    for(zfindex i = 0; i < allClass.count(); ++i) {
        const ZFClass *t = allClass[i];
        if(t->classIsInternalPrivate() || (!exportInternal && t->classIsInternal())) {
            continue;
        }
        if(exportScope && t->classNamespace()) {
            tags.add(t->classNameFull());
        }
        else {
            tags.add(t->className());
        }
    }
    for(zfindex i = 0; i < allMethod.count(); ++i) {
        const ZFMethod *t = allMethod[i];
        if(t->isInternalPrivate() || (!exportInternal && t->isInternal())) {
            continue;
        }
        if(exportScope) {
            if(t->ownerClass() != zfnull) {
                zfstring tag;
                tag += t->ownerClass()->classNameFull();
                tag += ".";
                tag += t->methodName();
                tags.add(tag);
            }
            else if(t->methodNamespace()) {
                zfstring tag;
                tag += t->methodNamespace();
                tag += ".";
                tag += t->methodName();
                tags.add(tag);
            }
            else {
                tags.add(t->methodName());
            }
        }
        else {
            tags.add(t->methodName());
        }
    }
    for(zfindex i = 0; i < allTypeId.count(); ++i) {
        const ZFTypeInfo *t = allTypeId[i];
        if(t->typeIdClass() == zfnull || t->typeIdClass()->classIsInternalPrivate() || (!exportInternal && t->typeIdClass()->classIsInternal())) {
            continue;
        }
        tags.add(t->typeId());
    }
    for(zfindex i = 0; i < allNamespace.count(); ++i) {
        tags.add(allNamespace[i]);
    }

    for(zfiter it = tags.iter(); it; ++it) {
        output << tags.iterValue(it) << "\n";
    }
}

void ZFDynamic::removeAll(void) {
    d->removeAll();
}

const ZFCoreArray<const ZFClass *> &ZFDynamic::allClass(void) const {
    return d->allClass;
}
const ZFCoreArray<ZFDynamicImplementInfo> &ZFDynamic::allImplement(void) const {
    return d->allImplement;
}
const ZFCoreArray<const ZFClass *> &ZFDynamic::allEnum(void) const {
    return d->allEnum;
}
const ZFCoreArray<const ZFMethod *> &ZFDynamic::allMethod(void) const {
    return d->allMethod;
}
const ZFCoreArray<const ZFProperty *> &ZFDynamic::allProperty(void) const {
    return d->allProperty;
}
const ZFCoreArray<ZFDynamicPropLifeCycleInfo> &ZFDynamic::allPropertyLifeCycle(void) const {
    return d->allPropertyLifeCycle;
}
const ZFCoreArray<zfidentity> &ZFDynamic::allEvent(void) const {
    return d->allEvent;
}
const ZFCoreArray<ZFDynamicEventImplInfo> &ZFDynamic::allEventImpl(void) const {
    return d->allEventImpl;
}

// ============================================================
ZFDynamic &ZFDynamic::classBegin(
        ZF_IN const zfstring &className
        , ZF_IN const zfstring &parentClassName
        , ZF_IN_OPT ZFObject *classDynamicRegisterUserData /* = zfnull */
        ) {
    if(d->errorOccurred) {return *this;}
    if(!d->scopeCheck_class()) {return *this;}
    if(!parentClassName) {
        return this->classBegin(className, ZFObject::ClassData(), classDynamicRegisterUserData);
    }
    else {
        const ZFClass *classParent = ZFClass::classForName(d->typeIdFix(parentClassName));
        if(classParent != zfnull) {
            return this->classBegin(className, classParent, classDynamicRegisterUserData);
        }
        else {
            d->error(zfstr("no such parent class: %s, for class: %s", parentClassName, className));
            return *this;
        }
    }
}
ZFDynamic &ZFDynamic::classBegin(
        ZF_IN const zfstring &className
        , ZF_IN_OPT const ZFClass *classParent /* = ZFObject::ClassData() */
        , ZF_IN_OPT ZFObject *classDynamicRegisterUserData /* = zfnull */
        ) {
    if(d->errorOccurred) {return *this;}
    if(!d->scopeCheck_class()) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scopePrev = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    const ZFClass *cls = ZFClass::classForName(className, scopePrev ? scopePrev->scopeNS() : zfstring());
    if(cls != zfnull) {
        _ZFP_ZFDynamicRegScopeInfo *scope = zfpoolNew(_ZFP_ZFDynamicRegScopeInfo, _ZFP_ZFDynamicRegScopeInfo::ScopeType_class);
        d->scopeList.add(scope);
        scope->d.cls = cls;
        return *this;
    }
    zfstring errorHint;
    const ZFClass *dynClass = ZFClassDynamicRegister(
        scopePrev && scopePrev->scopeNS() ? zfstr("%s.%s", scopePrev->scopeNS(), className) : className,
        classParent, classDynamicRegisterUserData, &errorHint);
    if(dynClass == zfnull) {
        d->error(zfstr("unable to register class: %s, reason: %s"
                    , className
                    , errorHint
                    ));
        return *this;
    }

    d->allClass.add(dynClass);
    _ZFP_ZFDynamicGlobalState().allClass.add(dynClass);

    _ZFP_ZFDynamicRegScopeInfo *scopeNew = zfpoolNew(_ZFP_ZFDynamicRegScopeInfo, _ZFP_ZFDynamicRegScopeInfo::ScopeType_class);
    d->scopeList.add(scopeNew);
    scopeNew->d.cls = dynClass;
    return *this;
}
ZFDynamic &ZFDynamic::classBegin(ZF_IN const ZFClass *cls) {
    if(d->errorOccurred) {return *this;}
    if(!d->scopeCheck_class()) {return *this;}
    if(cls == zfnull) {
        d->error("null class");
        return *this;
    }

    _ZFP_ZFDynamicRegScopeInfo *scopeNew = zfpoolNew(_ZFP_ZFDynamicRegScopeInfo, _ZFP_ZFDynamicRegScopeInfo::ScopeType_class);
    d->scopeList.add(scopeNew);
    scopeNew->scopeType = _ZFP_ZFDynamicRegScopeInfo::ScopeType_class;
    scopeNew->d.cls = cls;
    return *this;
}
ZFDynamic &ZFDynamic::classEnd(void) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope == zfnull || scope->scopeType != _ZFP_ZFDynamicRegScopeInfo::ScopeType_class) {
        d->error("no paired classBegin");
        return *this;
    }
    ZFCoreArrayRemoveLast(d->scopeList);
    zfpoolDelete(scope);
    return *this;
}

ZFDynamic &ZFDynamic::classImplement(ZF_IN const ZFClass *clsToImplement) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope == zfnull || scope->scopeType != _ZFP_ZFDynamicRegScopeInfo::ScopeType_class) {
        d->error(zfstr("have you forgot classBegin? while classImplement(%s)", clsToImplement));
        return *this;
    }
    if(clsToImplement) {
        d->error("null clsToImplement");
        return *this;
    }
    if(scope->d.cls->classIsTypeOf(clsToImplement)) {
        return *this;
    }
    if(!ZFImplementDynamicRegister(scope->d.cls, clsToImplement)) {
        d->error(zfstr("classImplement fail: %s : %s", scope->d.cls, clsToImplement));
        return *this;
    }
    ZFDynamicImplementInfo info;
    info.cls = scope->d.cls;
    info.clsToImplement = clsToImplement;
    d->allImplement.add(info);
    _ZFP_ZFDynamicGlobalState().allImplement.add(info);
    return *this;
}

ZFDynamic &ZFDynamic::classCanAllocPublic(ZF_IN zfbool value) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope == zfnull || scope->scopeType != _ZFP_ZFDynamicRegScopeInfo::ScopeType_class) {
        d->error(zfstr("have you forgot classBegin? while classCanAllocPublic(%s)", value));
        return *this;
    }
    if(scope->d.cls->classIsDynamicRegister()) {
        scope->d.cls->_ZFP_ZFClass_removeConst()->_ZFP_ZFClass_classCanNotAllocPublic(!value);
    }
    return *this;
}

// ============================================================
// onEvent()
typedef zfimplhashmap<const ZFClass *, zfimplhashmap<zfidentity, ZFListener> > _ZFP_ZFDynamicClassEventMap;
ZF_GLOBAL_INITIALIZER_INIT_WITH_LEVEL(ZFDynamicClassEventDataHolder, ZFLevelZFFrameworkEssential) {
}
ZF_GLOBAL_INITIALIZER_DESTROY(ZFDynamicClassEventDataHolder) {
    if(this->classOnUpdateListener) {
        ZFClassDataUpdateObserver().observerRemove(ZFGlobalEvent::E_ClassDataUpdate(), this->classOnUpdateListener);
    }
}
_ZFP_ZFDynamicClassEventMap classEventMap;
ZFListener classOnUpdateListener;
void classOnUpdateCheckAttach(void) {
    if(!this->classOnUpdateListener) {
        this->classOnUpdateListener = ZFCallbackForFunc(zfself::classOnUpdate);
        ZFClassDataUpdateObserver().observerAdd(ZFGlobalEvent::E_ClassDataUpdate(), this->classOnUpdateListener);
    }
}
static void classOnUpdate(ZF_IN const ZFArgs &zfargs) {
    ZFClassDataUpdateData const &data = zfargs.param0().to<v_ZFClassDataUpdateData *>()->zfv;
    if(data.changeType == ZFClassDataUpdateTypeDetach && data.changedClass != zfnull) {
        ZF_GLOBAL_INITIALIZER_CLASS(ZFDynamicClassEventDataHolder) *d = ZF_GLOBAL_INITIALIZER_INSTANCE(ZFDynamicClassEventDataHolder);
        d->classEventMap.erase(data.changedClass);
        if(d->classEventMap.empty()) {
            ZFClassDataUpdateObserver().observerRemove(ZFGlobalEvent::E_ClassDataUpdate(), d->classOnUpdateListener);
            d->classOnUpdateListener = zfnull;
        }
    }
}
ZF_GLOBAL_INITIALIZER_END(ZFDynamicClassEventDataHolder)

static void _ZFP_ZFDynamicEventImplDetach(ZF_IN const ZFDynamicEventImplInfo &info) {
    ZF_GLOBAL_INITIALIZER_CLASS(ZFDynamicClassEventDataHolder) *d = ZF_GLOBAL_INITIALIZER_INSTANCE(ZFDynamicClassEventDataHolder);
    _ZFP_ZFDynamicClassEventMap::iterator it = d->classEventMap.find(info.cls);
    if(it == d->classEventMap.end()) {
        return;
    }
    it->second.erase(info.eventId);
    if(it->second.empty()) {
        d->classEventMap.erase(it);
    }
}

ZFDynamic &ZFDynamic::onEvent(
        ZF_IN zfidentity eventId
        , ZF_IN const ZFListener &callback
        , ZF_IN_OPT ZFLevel level /* = ZFLevelAppNormal */
        ) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope == zfnull || scope->scopeType != _ZFP_ZFDynamicRegScopeInfo::ScopeType_class) {
        d->error(zfstr("have you forgot classBegin? while onEvent(%s, %s, %s)", eventId, callback, level));
        return *this;
    }
    if(eventId == zfidentityInvalid()) {
        d->error("invalid eventId");
        return *this;
    }
    if(!callback) {
        d->error("invalid callback");
        return *this;
    }
    ZFDynamicEventImplInfo info;
    info.cls = scope->d.cls;
    info.eventId = eventId;
    if(_ZFP_ZFDynamicGlobalState().allEventImpl.find(info) != zfindexMax()) {
        return *this;
    }

    const ZFClass *cls = scope->d.cls;

    ZF_GLOBAL_INITIALIZER_CLASS(ZFDynamicClassEventDataHolder) *g = ZF_GLOBAL_INITIALIZER_INSTANCE(ZFDynamicClassEventDataHolder);
    _ZFP_ZFDynamicClassEventMap::iterator it;
    if(g->classEventMap.iterAccess(it, cls)) {
        it->second[eventId] = callback;
    }
    else {
        it->second[eventId] = callback;

        ZFLISTENER_2(instanceOnCreate
                , const ZFClass *, cls
                , ZFLevel, level
                ) {
            ZF_GLOBAL_INITIALIZER_CLASS(ZFDynamicClassEventDataHolder) *d = ZF_GLOBAL_INITIALIZER_INSTANCE(ZFDynamicClassEventDataHolder);
            _ZFP_ZFDynamicClassEventMap::iterator itClass = d->classEventMap.find(cls);
            if(itClass == d->classEventMap.end()) {
                return;
            }
            ZFObject *obj = zfargs.sender();
            zfimplhashmap<zfidentity, ZFListener> &eventMap = itClass->second;
            for(zfimplhashmap<zfidentity, ZFListener>::iterator itEvent = eventMap.begin(); itEvent != eventMap.end(); ++itEvent) {
                obj->observerAdd(itEvent->first, itEvent->second, level);
            }
        } ZFLISTENER_END()
        cls->instanceObserverAdd(instanceOnCreate, zfnull, ZFLevelZFFrameworkNormal);
    }
    g->classOnUpdateCheckAttach();

    d->allEventImpl.add(info);
    _ZFP_ZFDynamicGlobalState().allEventImpl.add(info);
    return *this;
}

// ============================================================
ZFDynamic &ZFDynamic::onInit(
        ZF_IN const ZFMP &mp
        , ZF_IN_OPT const ZFListener &impl /* = zfnull */
        ) {
    if(d->errorOccurred) {return *this;}
    if(!d->scopeCheck_class()) {return *this;}
    if(mp.paramCount() == 0) {
        _ZFP_ZFDynamicRegScopeInfo *scope = ZFCoreArrayGetLast(d->scopeList);
        d->error(zfstr("onInit(ZFMP) must have one or more init param, class: %s", scope->d.cls->classNameFull()));
        return *this;
    }
    ZFMP mpFix = d->typeIdFix(mp);
    ZFListener implWrap;
    if(impl) {
        implWrap = impl;
    }
    else {
        for(zfindex i = 0; i < mpFix.paramCount(); ++i) {
            if(!mpFix.paramNameAt(i) || mpFix.paramNameAt(i) == mpFix.paramTypeIdAt(i)) {
                d->error(zfstr("onInit(ZFMP) init param must have proper param name, class: %s, param index: %s, type: %s"
                            , ZFCoreArrayGetLast(d->scopeList)->d.cls->classNameFull()
                            , i
                            , mpFix.paramTypeIdAt(i)
                            ));
                return *this;
            }
        }
        ZFLISTENER(onInit
                ) {
            ZFDynamic::onInitImpl(zfargs);
        } ZFLISTENER_END()
        implWrap = onInit;
    }
    return this->method(ZFTypeId_void(), "objectOnInit", mpFix, implWrap, ZFMethodTypeVirtual, ZFMethodAccessTypeProtected);
}

void ZFDynamic::onInitImpl(ZF_IN const ZFArgs &zfargs) {
    const ZFMethod *method = zfargs.ownerMethod();
    for(zfindex i = 0; i < method->paramCount(); ++i) {
        ZFArgs zfargsSetter;
        zfargsSetter
            .sender(zfargs.sender())
            .paramInit()
            .param0(zfargs.paramAt(i))
            .ignoreError(zfargs.ignoreError())
            .ignoreErrorEvent(zfargs.ignoreErrorEvent())
            ;
        ZFDI_invoke(zfargsSetter, method->paramNameAt(i));
        if(!zfargsSetter.success()) {
            zfargs.success(zffalse);
            if(!zfargs.ignoreError()) {
                zfargs.errorHint(zfstr("unable to construct %s(%s) at param %s : %s"
                            , zfargs.sender()->classData()->classNameFull()
                            , ZFDI_paramInfo(zfargs)
                            , i
                            , zfargsSetter.errorHint()
                            ));
            }
            return;
        }
    }
}

ZFDynamic &ZFDynamic::objectInfoImplByProp(void) {
    ZFLISTENER(impl) {
        v_zfstring *ret = zfargs.param0();
        ZFObjectPrettyInfoT(ret->zfv, zfargs.sender());
    } ZFLISTENER_END()
    return this->method(
            ZFTypeId_void()
            , "objectInfoImpl"
            , ZFMP()
            .mp(ZFTypeId_zfstring(), "ret")
            , impl
            );
}
ZFDynamic &ZFDynamic::objectInfoImplByStruct(void) {
    ZFLISTENER(impl) {
        v_zfstring *ret = zfargs.param0();
        ZFObjectShortInfoT(ret->zfv, zfargs.sender());
    } ZFLISTENER_END()
    return this->method(
            ZFTypeId_void()
            , "objectInfoImpl"
            , ZFMP()
            .mp(ZFTypeId_zfstring(), "ret")
            , impl
            );
}
ZFDynamic &ZFDynamic::objectHashImplByProp(void) {
    ZFLISTENER(impl) {
        ZFCoreArray<const ZFProperty *> allProperty = zfargs.sender()->classData()->propertyGetAll();
        zfobj<v_zfidentity> retHolder;
        zfidentity &ret = retHolder->zfv;
        for(zfindex i = 0; i < allProperty.count(); ++i) {
            const ZFProperty *prop = allProperty[i];
            if(prop->isInternal()) {
                continue;
            }
            zfauto v = prop->getterMethod()->methodInvoke(zfargs.sender());
            if(v) {
                ret = zfidentityHash(ret, v->objectHash());
            }
        }
        zfargs.result(retHolder);
    } ZFLISTENER_END()
    return this->method(
            ZFTypeId_zfidentity()
            , "objectHashImpl"
            , ZFMP()
            , impl
            );
}
ZFDynamic &ZFDynamic::objectCompareImplByProp(void) {
    ZFLISTENER(impl) {
        zfobj<v_ZFCompareResult> ret;
        ret->zfv = ZFPropertyAllEqual(zfargs.sender(), zfargs.param0())
            ? ZFCompareEqual
            : ZFCompareUncomparable
            ;
        zfargs.result(ret);
    } ZFLISTENER_END()
    return this->method(
            ZFTypeId_ZFCompareResult()
            , "objectCompareImpl"
            , ZFMP()
            .mp(ZFObject::ClassData()->classNameFull(), "ref")
            , impl
            );
}
ZFDynamic &ZFDynamic::objectCompareValueImplByProp(void) {
    ZFLISTENER(impl) {
        zfobj<v_ZFCompareResult> ret;
        ret->zfv = ZFPropertyAllEqual(zfargs.sender(), zfargs.param0())
            ? ZFCompareEqual
            : ZFCompareUncomparable
            ;
        zfargs.result(ret);
    } ZFLISTENER_END()
    return this->method(
            ZFTypeId_ZFCompareResult()
            , "objectCompareValueImpl"
            , ZFMP()
            .mp(ZFObject::ClassData()->classNameFull(), "ref")
            , impl
            );
}

// ============================================================
ZFDynamic &ZFDynamic::NSBegin(ZF_IN const zfstring &methodNamespace) {
    if(d->errorOccurred) {return *this;}
    if(!d->scopeCheck_NS()) {return *this;}
    zfstring methodNamespaceTmp = ZFNamespaceSkipGlobal(methodNamespace);
    if(!methodNamespaceTmp) {
        d->error("empty namespace or NSBegin on global namespace");
        return *this;
    }
    _ZFP_ZFDynamicRegScopeInfo *scopePrev = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    _ZFP_ZFDynamicRegScopeInfo *scope = zfpoolNew(_ZFP_ZFDynamicRegScopeInfo, _ZFP_ZFDynamicRegScopeInfo::ScopeType_NS);
    d->scopeList.add(scope);
    if(scopePrev != zfnull) {
        scope->d.NS = zfpoolNew(zfstring);
        zfstring &tmp = *(scope->d.NS);
        tmp += scope->scopeNS();
        tmp += ".";
        tmp += methodNamespaceTmp;
    }
    else {
        scope->d.NS = zfpoolNew(zfstring, methodNamespaceTmp);
    }
    return *this;
}
ZFDynamic &ZFDynamic::NSEnd(void) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope == zfnull || scope->scopeType != _ZFP_ZFDynamicRegScopeInfo::ScopeType_NS) {
        d->error("no paired NSBegin");
    }
    else {
        ZFCoreArrayRemoveLast(d->scopeList);
        zfpoolDelete(scope);
    }
    return *this;
}

// ============================================================
ZFDynamic &ZFDynamic::enumBegin(ZF_IN const zfstring &enumClassName) {
    if(d->errorOccurred) {return *this;}
    if(!d->scopeCheck_enum()) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scopePrev = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    _ZFP_ZFDynamicRegScopeInfo *scope = zfpoolNew(_ZFP_ZFDynamicRegScopeInfo, _ZFP_ZFDynamicRegScopeInfo::ScopeType_enum);
    d->scopeList.add(scope);
    if(scopePrev != zfnull) {
        scope->d.enumInfo->enumClassNameFull += scopePrev->scopeNS();
        scope->d.enumInfo->enumClassNameFull += ".";
    }
    scope->d.enumInfo->enumClassNameFull += enumClassName;
    scope->d.enumInfo->enumIsFlags = zffalse;
    return *this;
}
ZFDynamic &ZFDynamic::enumBeginFlags(ZF_IN const zfstring &enumClassName) {
    if(d->errorOccurred) {return *this;}
    if(!d->scopeCheck_enum()) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scopePrev = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    _ZFP_ZFDynamicRegScopeInfo *scope = zfpoolNew(_ZFP_ZFDynamicRegScopeInfo, _ZFP_ZFDynamicRegScopeInfo::ScopeType_enum);
    d->scopeList.add(scope);
    if(scopePrev != zfnull) {
        scope->d.enumInfo->enumClassNameFull += scopePrev->scopeNS();
        scope->d.enumInfo->enumClassNameFull += ".";
    }
    scope->d.enumInfo->enumClassNameFull += enumClassName;
    scope->d.enumInfo->enumIsFlags = zftrue;
    return *this;
}
ZFDynamic &ZFDynamic::enumValue(
        ZF_IN const zfstring &enumName
        , ZF_IN_OPT zfuint enumValue /* = ZFEnumInvalid() */
        ) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope == zfnull || scope->scopeType != _ZFP_ZFDynamicRegScopeInfo::ScopeType_enum) {
        d->error(zfstr("have you forgot enumBegin? while enumValue(%s, %s)", enumName, enumValue));
        return *this;
    }
    if(enumValue == ZFEnumInvalid()) {
        enumValue = scope->d.enumInfo->enumValueNext;
        ++(scope->d.enumInfo->enumValueNext);
    }
    else {
        if(scope->d.enumInfo->enumValueNext <= enumValue) {
            scope->d.enumInfo->enumValueNext = enumValue + 1;
        }
    }
    scope->d.enumInfo->enumValues.add(enumValue);
    scope->d.enumInfo->enumNames.add(enumName);
    return *this;
}
ZFDynamic &ZFDynamic::enumEnd(ZF_IN_OPT zfuint enumDefault /* = ZFEnumInvalid() */) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope == zfnull || scope->scopeType != _ZFP_ZFDynamicRegScopeInfo::ScopeType_enum) {
        d->error("have you forgot enumBegin?");
        return *this;
    }
    ZFCoreArrayRemoveLast(d->scopeList);
    zfcleanupInScope_1({
            zfpoolDelete(scope);
        }
        , _ZFP_ZFDynamicRegScopeInfo *, scope
        );

    {
        const ZFClass *exist = ZFClass::classForName(scope->d.enumInfo->enumClassNameFull);
        if(exist != zfnull && exist->classIsTypeOf(ZFEnum::ClassData())) {
            return *this;
        }
    }

    zfstring errorHint;
    const ZFClass *enumClass = ZFEnumDynamicRegister(
        scope->d.enumInfo->enumClassNameFull,
        scope->d.enumInfo->enumValues,
        scope->d.enumInfo->enumNames,
        scope->d.enumInfo->enumDefault,
        scope->d.enumInfo->enumIsFlags,
        &errorHint);
    if(enumClass == zfnull) {
        d->error(zfstr("unable to register enum: %s, reason: %s", scope->d.enumInfo->enumClassNameFull, errorHint));
        return *this;
    }
    d->allEnum.add(enumClass);
    _ZFP_ZFDynamicGlobalState().allEnum.add(enumClass);
    return *this;
}

// ============================================================
static void _ZFP_ZFDynamicEventGI(ZF_IN_OUT const ZFArgs &zfargs) {
    if(!ZFMethodGenericInvokerParamsCheck(zfargs)) {
        return;
    }
    zfargs.result(zfargs.ownerMethod()->dynamicRegisterUserData());
}
ZFDynamic &ZFDynamic::event(ZF_IN const zfstring &name) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope != zfnull && scope->scopeType == _ZFP_ZFDynamicRegScopeInfo::ScopeType_enum) {
        d->error(zfstr("event() can not be called within enumBegin, enum: %s", scope->d.enumInfo->enumClassNameFull));
        return *this;
    }
    if(!name) {
        d->error("empty event name");
        return *this;
    }
    zfstring idName;
    const ZFClass *cls = zfnull;
    zfstring NS;
    if(scope == zfnull) {
        NS = zftext("ZFGlobalEvent");
        idName += NS;
    }
    else if(scope->scopeType == _ZFP_ZFDynamicRegScopeInfo::ScopeType_NS) {
        idName += *(scope->d.NS);
        NS = *(scope->d.NS);
    }
    else if(scope->scopeType == _ZFP_ZFDynamicRegScopeInfo::ScopeType_class) {
        idName += scope->d.cls->classNameFull();
        cls = scope->d.cls;
    }
    idName += ".E_";
    idName += name;
    zfidentity idValue = ZFEventIdForName(idName);
    if(idValue != zfidentityInvalid()) {
        return *this;
    }

    idValue = ZFEventDynamicRegister(idName);
    d->allEvent.add(idValue);
    _ZFP_ZFDynamicGlobalState().allEvent.add(idValue);

    zfobj<v_zfidentity> t;
    t->zfv = idValue;
    const ZFMethod *method = ZFMethodDynamicRegister(ZFMethodDynamicRegisterParam()
            .methodGenericInvoker(_ZFP_ZFDynamicEventGI)
            .dynamicRegisterUserData(t)
            .ownerClass(cls)
            .methodNamespace(NS)
            .methodName(zfstr("E_%s", name))
            .returnTypeId(ZFTypeId_zfidentity())
            .methodType(ZFMethodTypeStatic)
        );
    ZFCoreAssert(method != zfnull);
    d->allMethod.add(method);
    _ZFP_ZFDynamicGlobalState().allMethod.add(method);
    return *this;
}

// ============================================================
ZFDynamic &ZFDynamic::method(
        ZF_IN const zfstring &returnTypeId
        , ZF_IN const zfstring &methodName
        , ZF_IN const ZFMP &methodParam
        , ZF_IN const ZFListener &methodImpl
        , ZF_IN_OPT ZFMethodType methodType /* = ZFMethodTypeVirtual */
        , ZF_IN_OPT ZFMethodAccessType methodAccessType /* = ZFMethodAccessTypePublic */
        ) {
    ZFMethodDynamicRegisterParam p;
    p.returnTypeId(d->typeIdFix(returnTypeId));
    p.methodName(methodName);
    p.methodImpl(methodImpl);
    p.methodType(methodType);
    p.methodAccessType(methodAccessType);
    for(zfindex i = 0; i < methodParam.paramCount(); ++i) {
        p.methodParam(
                d->typeIdFix(methodParam.paramTypeIdAt(i))
                , methodParam.paramNameAt(i)
                , methodParam.paramDefaultValueCallbackAt(i)
                );
    }
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope != zfnull) {
        switch(scope->scopeType) {
            case _ZFP_ZFDynamicRegScopeInfo::ScopeType_NS:
                p.methodNamespace(*(scope->d.NS));
                break;
            case _ZFP_ZFDynamicRegScopeInfo::ScopeType_class:
                p.ownerClass(scope->d.cls);
                break;
            case _ZFP_ZFDynamicRegScopeInfo::ScopeType_enum:
            default:
                break;
        }
    }
    return this->method(p);
}

ZFDynamic &ZFDynamic::method(ZF_IN const ZFMethodDynamicRegisterParam &param) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope != zfnull && scope->scopeType == _ZFP_ZFDynamicRegScopeInfo::ScopeType_enum) {
        d->error(zfstr("method() can not be called within enumBegin, enum: %s, method: %s", scope->d.enumInfo->enumClassNameFull, param.methodName()));
        return *this;
    }
    if(param.ownerClass() != (scope != zfnull ? scope->d.cls : zfnull)) {
        d->error(zfstr("method() called with mismatch class: %s, desired: %s", param.ownerClass(), scope != zfnull ? scope->d.cls : zfnull));
        return *this;
    }

    if(param.ownerClass() != zfnull) {
        if(param.ownerClass()->methodForNameIgnoreParent(
                    param.methodName()
                    , param.paramTypeIdAt(0)
                    , param.paramTypeIdAt(1)
                    , param.paramTypeIdAt(2)
                    , param.paramTypeIdAt(3)
                    , param.paramTypeIdAt(4)
                    , param.paramTypeIdAt(5)
                    , param.paramTypeIdAt(6)
                    , param.paramTypeIdAt(7)
                    ) != zfnull) {
            return *this;
        }
    }
    else {
        if(ZFMethodFuncForName(
                    param.methodNamespace()
                    , param.methodName()
                    , param.paramTypeIdAt(0)
                    , param.paramTypeIdAt(1)
                    , param.paramTypeIdAt(2)
                    , param.paramTypeIdAt(3)
                    , param.paramTypeIdAt(4)
                    , param.paramTypeIdAt(5)
                    , param.paramTypeIdAt(6)
                    , param.paramTypeIdAt(7)
                    ) != zfnull) {
            return *this;
        }
    }

    zfstring errorHint;
    const ZFMethod *dynMethod = ZFMethodDynamicRegister(param, &errorHint);
    if(dynMethod == zfnull) {
        d->error(zfstr("unable to register method, scope: %s, reason: %s"
                    , scope
                        ? (scope->scopeType == _ZFP_ZFDynamicRegScopeInfo::ScopeType_class
                            ? scope->d.cls->classNameFull()
                            : *(scope->d.NS)
                            )
                        : zftext(ZFTOKEN_zfnull)
                    , errorHint
                    ));
        return *this;
    }
    d->allMethod.add(dynMethod);
    _ZFP_ZFDynamicGlobalState().allMethod.add(dynMethod);
    return *this;
}

ZFDynamic &ZFDynamic::staticMethod(
        ZF_IN const zfstring &returnTypeId
        , ZF_IN const zfstring &methodName
        , ZF_IN const ZFMP &methodParam
        , ZF_IN const ZFListener &methodImpl
        ) {
    return this->method(returnTypeId, methodName, methodParam, methodImpl, ZFMethodTypeStatic);
}

// ============================================================
static void _ZFP_ZFDynamicSingletonGI_getter(ZF_IN_OUT const ZFArgs &zfargs) {
    if(!ZFMethodGenericInvokerParamsCheck(zfargs)) {
        return;
    }
    zfauto ret = zfargs.ownerMethod()->ownerClass()->classTag("_ZFP_ZFDynamicSingleton");
    if(!ret) {
        ret = zfargs.ownerMethod()->ownerClass()->newInstance();
        zfargs.ownerMethod()->ownerClass()->classTag("_ZFP_ZFDynamicSingleton", ret);
    }
    zfargs.result(ret);
}
static void _ZFP_ZFDynamicSingletonGI_setter(ZF_IN_OUT const ZFArgs &zfargs) {
    if(!ZFMethodGenericInvokerParamsCheck(zfargs)) {
        return;
    }
    zfargs.ownerMethod()->ownerClass()->classTag("_ZFP_ZFDynamicSingleton"
            , zfargs.param0()
            );
}
ZFDynamic &ZFDynamic::singleton(ZF_IN_OPT const zfstring &methodName /* = zftext("instance") */) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope == zfnull || scope->scopeType != _ZFP_ZFDynamicRegScopeInfo::ScopeType_class) {
        d->error("singleton() can only be called within classBegin");
        return *this;
    }

    if(scope->d.cls->methodForNameIgnoreParent(
                methodName
                , zfnull
                ) != zfnull) {
        return *this;
    }

    const ZFMethod *getterMethod = ZFMethodDynamicRegister(ZFMethodDynamicRegisterParam()
            .methodGenericInvoker(_ZFP_ZFDynamicSingletonGI_getter)
            .ownerClass(scope->d.cls)
            .methodName(methodName)
            .returnTypeId(scope->d.cls->classNameFull())
            .methodType(ZFMethodTypeStatic)
            );
    if(getterMethod == zfnull) {
        d->error(zfstr("unable to register singleton getter, class: %s", scope->d.cls->classNameFull()));
        return *this;
    }
    const ZFMethod *setterMethod = ZFMethodDynamicRegister(ZFMethodDynamicRegisterParam()
            .methodGenericInvoker(_ZFP_ZFDynamicSingletonGI_setter)
            .ownerClass(scope->d.cls)
            .methodName(methodName)
            .methodParam(scope->d.cls->classNameFull())
            .methodType(ZFMethodTypeStatic)
            );
    if(setterMethod == zfnull) {
        ZFMethodDynamicUnregister(getterMethod);
        d->error(zfstr("unable to register singleton setter, class: %s", scope->d.cls->classNameFull()));
        return *this;
    }
    d->allMethod.add(getterMethod);
    d->allMethod.add(setterMethod);
    _ZFP_ZFDynamicGlobalState().allMethod.add(getterMethod);
    _ZFP_ZFDynamicGlobalState().allMethod.add(setterMethod);
    return *this;
}

// ============================================================
static zfauto _ZFP_ZFDynamicPropertyInit(ZF_IN const ZFProperty *property) {
    ZFStyleable *copyable = property->dynamicRegisterUserData();
    if(copyable != zfnull) {
        return copyable->copy();
    }
    ZFStyleable *styleable = property->dynamicRegisterUserData();
    if(styleable != zfnull) {
        zfauto ret = styleable->classData()->newInstance();
        ret.to<ZFStyleable *>()->copyFrom(styleable->toObject());
        return ret;
    }
    return property->dynamicRegisterUserData();
}
ZFDynamic &ZFDynamic::property(
        ZF_IN const zfstring &propertyTypeId
        , ZF_IN const zfstring &propertyName
        , ZF_IN_OPT ZFObject *propertyInitValue /* = zfnull */
        , ZF_IN_OPT ZFMethodAccessType setterAccessType /* = ZFMethodAccessTypePublic */
        , ZF_IN_OPT ZFMethodAccessType getterAccessType /* = ZFMethodAccessTypePublic */
        ) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope == zfnull || scope->scopeType != _ZFP_ZFDynamicRegScopeInfo::ScopeType_class) {
        d->error(zfstr("property() can only be called within classBegin, property: (%s)%s", propertyTypeId, propertyName));
        return *this;
    }
    zfstring propertyTypeIdFix = d->typeIdFix(propertyTypeId);
    const ZFClass *cls = ZFClass::classForName(propertyTypeIdFix);
    if(cls != zfnull && ZFTypeInfoForName(propertyTypeIdFix) == zfnull) {
        return this->property(cls, propertyName, propertyInitValue, setterAccessType, getterAccessType);
    }
    ZFPropertyDynamicRegisterParam param;
    param.ownerClass(scope->d.cls);
    param.propertyTypeId(propertyTypeIdFix);
    param.propertyName(propertyName);
    param.propertySetterType(setterAccessType);
    param.propertyGetterType(getterAccessType);
    if(propertyInitValue != zfnull) {
        zfauto wrap = zfconv(propertyTypeIdFix, propertyInitValue);
        if(wrap == zfnull) {
            d->error(zfstr("invalid init value (%s)\"%s\" for property: (%s)%s::%s"
                        , propertyInitValue->classData()->classNameFull()
                        , propertyInitValue
                        , propertyTypeIdFix
                        , scope->d.cls->classNameFull()
                        , propertyName
                        ));
            return *this;
        }
        param.propertyInitValueCallback(_ZFP_ZFDynamicPropertyInit);
        param.dynamicRegisterUserData(wrap);
    }
    return this->property(param);
}
ZFDynamic &ZFDynamic::property(
        ZF_IN const ZFClass *propertyClassOfRetainProperty
        , ZF_IN const zfstring &propertyName
        , ZF_IN_OPT ZFObject *propertyInitValue /* = zfnull */
        , ZF_IN_OPT ZFMethodAccessType setterAccessType /* = ZFMethodAccessTypePublic */
        , ZF_IN_OPT ZFMethodAccessType getterAccessType /* = ZFMethodAccessTypePublic */
        ) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope == zfnull || scope->scopeType != _ZFP_ZFDynamicRegScopeInfo::ScopeType_class) {
        d->error(zfstr("property() can only be called within classBegin, property: (%s)%s", propertyClassOfRetainProperty->classNameFull(), propertyName));
        return *this;
    }
    if(propertyClassOfRetainProperty == zfnull) {
        d->error(zfstr("type not set when register property %s::%s", scope->d.cls->classNameFull(), propertyName));
        return *this;
    }
    ZFPropertyDynamicRegisterParam param;
    param.ownerClass(scope->d.cls);
    param.propertyTypeId(propertyClassOfRetainProperty->classNameFull());
    param.propertyName(propertyName);
    param.propertyClassOfRetainProperty(propertyClassOfRetainProperty);
    param.propertySetterType(setterAccessType);
    param.propertyGetterType(getterAccessType);
    if(propertyInitValue != zfnull) {
        zfauto wrap = zfconv(propertyClassOfRetainProperty->classNameFull(), propertyInitValue);
        if(!wrap || !wrap->classData()->classIsTypeOf(propertyClassOfRetainProperty)) {
            d->error(zfstr("init value (%s)%s is not type of %s for property: %s::%s"
                        , propertyInitValue->classData()->classNameFull()
                        , propertyInitValue
                        , propertyClassOfRetainProperty->classNameFull()
                        , scope->d.cls->classNameFull()
                        , propertyName
                        ));
            return *this;
        }
        param.propertyInitValueCallback(_ZFP_ZFDynamicPropertyInit);
        param.dynamicRegisterUserData(wrap);
    }
    return this->property(param);
}
static zfauto _ZFP_ZFDynamicPropertyInitGetter(ZF_IN const ZFProperty *property) {
    v_ZFListener *impl = property->dynamicRegisterUserData();
    if(impl) {
        ZFListener l = impl->zfv;
        ZFArgs zfargs;
        zfargs.sender(zfobj<v_ZFProperty>(property));
        l.execute(zfargs);
        return zfargs.result();
    }
    return zfnull;
}
ZFDynamic &ZFDynamic::propertyWithInit(
        ZF_IN const zfstring &propertyTypeId
        , ZF_IN const zfstring &propertyName
        , ZF_IN const ZFListener &propertyInitValue
        , ZF_IN_OPT ZFMethodAccessType setterAccessType /* = ZFMethodAccessTypePublic */
        , ZF_IN_OPT ZFMethodAccessType getterAccessType /* = ZFMethodAccessTypePublic */
        ) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope == zfnull || scope->scopeType != _ZFP_ZFDynamicRegScopeInfo::ScopeType_class) {
        d->error(zfstr("propertyWithInit() can only be called within classBegin, property: (%s)%s", propertyTypeId, propertyName));
        return *this;
    }
    zfstring propertyTypeIdFix = d->typeIdFix(propertyTypeId);
    const ZFClass *cls = ZFClass::classForName(propertyTypeIdFix);
    if(cls != zfnull && ZFTypeInfoForName(propertyTypeIdFix) == zfnull) {
        return this->propertyWithInit(cls, propertyName, propertyInitValue, setterAccessType, getterAccessType);
    }
    ZFPropertyDynamicRegisterParam param;
    param.ownerClass(scope->d.cls);
    param.propertyTypeId(propertyTypeIdFix);
    param.propertyName(propertyName);
    param.propertySetterType(setterAccessType);
    param.propertyGetterType(getterAccessType);
    if(propertyInitValue != zfnull) {
        param.propertyInitValueCallback(_ZFP_ZFDynamicPropertyInitGetter);
        param.dynamicRegisterUserData(zfobj<v_ZFListener>(propertyInitValue));
    }
    return this->property(param);
}
ZFDynamic &ZFDynamic::propertyWithInit(
        ZF_IN const ZFClass *propertyClassOfRetainProperty
        , ZF_IN const zfstring &propertyName
        , ZF_IN const ZFListener &propertyInitValue
        , ZF_IN_OPT ZFMethodAccessType setterAccessType /* = ZFMethodAccessTypePublic */
        , ZF_IN_OPT ZFMethodAccessType getterAccessType /* = ZFMethodAccessTypePublic */
        ) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope == zfnull || scope->scopeType != _ZFP_ZFDynamicRegScopeInfo::ScopeType_class) {
        d->error(zfstr("propertyWithInit() can only be called within classBegin, property: (%s)%s", propertyClassOfRetainProperty->classNameFull(), propertyName));
        return *this;
    }
    if(propertyClassOfRetainProperty == zfnull) {
        d->error(zfstr("type not set when register property %s::%s", scope->d.cls->classNameFull(), propertyName));
        return *this;
    }
    ZFPropertyDynamicRegisterParam param;
    param.ownerClass(scope->d.cls);
    param.propertyTypeId(propertyClassOfRetainProperty->classNameFull());
    param.propertyName(propertyName);
    param.propertyClassOfRetainProperty(propertyClassOfRetainProperty);
    param.propertySetterType(setterAccessType);
    param.propertyGetterType(getterAccessType);
    if(propertyInitValue != zfnull) {
        param.propertyInitValueCallback(_ZFP_ZFDynamicPropertyInitGetter);
        param.dynamicRegisterUserData(zfobj<v_ZFListener>(propertyInitValue));
    }
    return this->property(param);
}
ZFDynamic &ZFDynamic::property(ZF_IN const ZFPropertyDynamicRegisterParam &param) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope == zfnull || scope->scopeType != _ZFP_ZFDynamicRegScopeInfo::ScopeType_class) {
        d->error(zfstr("property() can only be called within classBegin, property: (%s)%s", param.propertyTypeId(), param.propertyName()));
        return *this;
    }
    if(param.ownerClass() != scope->d.cls) {
        d->error(zfstr("property() called with mismatch class: %s, desired: %s", param.ownerClass(), scope->d.cls));
        return *this;
    }
    if(param.ownerClass()->propertyForNameIgnoreParent(param.propertyName()) != zfnull) {
        return *this;
    }

    zfstring errorHint;
    const ZFProperty *dynProperty = ZFPropertyDynamicRegister(param, &errorHint);
    if(dynProperty == zfnull) {
        d->error(zfstr("unable to register property (%s)%s for class %s, reason: %s"
                    , param.propertyTypeId()
                    , param.propertyName()
                    , scope->d.cls->classNameFull()
                    , errorHint
                    ));
        return *this;
    }
    d->allProperty.add(dynProperty);
    _ZFP_ZFDynamicGlobalState().allProperty.add(dynProperty);
    return *this;
}

ZFDynamic &ZFDynamic::propertyOnInit(
        ZF_IN const zfstring &propertyName
        , ZF_IN const ZFListener &callback
        ) {
    return this->propertyLifeCycle(propertyName, ZFPropertyLifeCycleOnInit, callback);
}
ZFDynamic &ZFDynamic::propertyOnUpdate(
        ZF_IN const zfstring &propertyName
        , ZF_IN const ZFListener &callback
        ) {
    return this->propertyLifeCycle(propertyName, ZFPropertyLifeCycleOnUpdate, callback);
}
ZFDynamic &ZFDynamic::propertyOnAttach(
        ZF_IN const zfstring &propertyName
        , ZF_IN const ZFListener &callback
        ) {
    return this->propertyLifeCycle(propertyName, ZFPropertyLifeCycleOnAttach, callback);
}
ZFDynamic &ZFDynamic::propertyOnDetach(
        ZF_IN const zfstring &propertyName
        , ZF_IN const ZFListener &callback
        ) {
    return this->propertyLifeCycle(propertyName, ZFPropertyLifeCycleOnDetach, callback);
}

ZFDynamic &ZFDynamic::propertyLifeCycle(
        ZF_IN const zfstring &propertyName
        , ZF_IN ZFPropertyLifeCycle lifeCycle
        , ZF_IN const ZFListener &callback
        ) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope == zfnull || scope->scopeType != _ZFP_ZFDynamicRegScopeInfo::ScopeType_class) {
        d->error(zfstr("property life cycle can only be called within classBegin, property: %s", propertyName));
        return *this;
    }
    ZFDynamicPropLifeCycleInfo info;
    info.property = scope->d.cls->propertyForName(propertyName);
    info.ownerClassOrNull = scope->d.cls;
    info.lifeCycle = lifeCycle;
    if(info.property == zfnull) {
        d->error(zfstr("no property %s for class %s, while registering property life cycle", propertyName, scope->d.cls->className()));
        return *this;
    }

    zfstring errorHint;
    if(!ZFPropertyDynamicRegisterLifeCycle(info.property, scope->d.cls, lifeCycle, callback, &errorHint)) {
        return *this;
    }
    d->allPropertyLifeCycle.add(info);
    _ZFP_ZFDynamicGlobalState().allPropertyLifeCycle.add(info);
    return *this;
}

// ============================================================
zfclass _ZFP_I_ZFDynamicStaticPropertyValueHolder : zfextend ZFObject {
    ZFOBJECT_DECLARE(_ZFP_I_ZFDynamicStaticPropertyValueHolder, ZFObject)
public:
    zfauto value;
};
static void _ZFP_ZFDynamicStaticPropertyGI_getter(ZF_IN_OUT const ZFArgs &zfargs) {
    if(!ZFMethodGenericInvokerParamsCheck(zfargs)) {
        return;
    }
    _ZFP_I_ZFDynamicStaticPropertyValueHolder *holder = zfargs.ownerMethod()->dynamicRegisterUserData();
    zfargs.result(holder->value);
}
static void _ZFP_ZFDynamicStaticPropertyGI_setter(ZF_IN_OUT const ZFArgs &zfargs) {
    if(!ZFMethodGenericInvokerParamsCheck(zfargs)) {
        return;
    }
    _ZFP_I_ZFDynamicStaticPropertyValueHolder *holder = zfargs.ownerMethod()->dynamicRegisterUserData();
    holder->value = zfargs.param0();
}
ZFDynamic &ZFDynamic::staticProperty(
        ZF_IN const zfstring &propertyTypeId
        , ZF_IN const zfstring &propertyName
        , ZF_IN_OPT ZFObject *propertyInitValue /* = zfnull */
        , ZF_IN_OPT ZFMethodAccessType setterAccessType /* = ZFMethodAccessTypePublic */
        , ZF_IN_OPT ZFMethodAccessType getterAccessType /* = ZFMethodAccessTypePublic */
        ) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope != zfnull && scope->scopeType == _ZFP_ZFDynamicRegScopeInfo::ScopeType_enum) {
        d->error(zfstr("staticProperty can not be called within enumBegin, property: %s", propertyName));
        return *this;
    }
    zfstring propertyTypeIdFix = d->typeIdFix(propertyTypeId);
    const ZFClass *cls = ZFClass::classForName(propertyTypeIdFix);
    if(cls == zfnull) {
        d->error(zfstr("unknown type \"%s\" for staticProperty: %s::%s", propertyTypeIdFix, scope ? scope->scopeNS() : zfstring(), propertyName));
        return *this;
    }
    return this->staticProperty(cls, propertyName, propertyInitValue, setterAccessType, getterAccessType);
}
ZFDynamic &ZFDynamic::staticProperty(
        ZF_IN const ZFClass *propertyClassOfRetainProperty
        , ZF_IN const zfstring &propertyName
        , ZF_IN_OPT ZFObject *propertyInitValue /* = zfnull */
        , ZF_IN_OPT ZFMethodAccessType setterAccessType /* = ZFMethodAccessTypePublic */
        , ZF_IN_OPT ZFMethodAccessType getterAccessType /* = ZFMethodAccessTypePublic */
        ) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope != zfnull && scope->scopeType == _ZFP_ZFDynamicRegScopeInfo::ScopeType_enum) {
        d->error(zfstr("staticProperty can not be called within enumBegin, property: %s", propertyName));
        return *this;
    }
    if(propertyClassOfRetainProperty == zfnull) {
        d->error(zfstr("type not set when register property %s::%s", scope ? scope->scopeNS() : zfstring(), propertyName));
        return *this;
    }

    zfstring methodNamespace;
    const ZFClass *ownerClass = zfnull;
    if(scope == zfnull || scope->scopeType == _ZFP_ZFDynamicRegScopeInfo::ScopeType_NS) {
        if(scope) {
            methodNamespace = *(scope->d.NS);
        }
    }
    else {
        ownerClass = scope->d.cls;
    }

    if(ownerClass) {
        if(ownerClass->methodForNameIgnoreParent(
                    propertyName
                    , zfnull
                    ) != zfnull) {
            return *this;
        }
    }
    else {
        if(ZFMethodFuncForName(
                    methodNamespace
                    , propertyName
                    , zfnull
                    ) != zfnull) {
            return *this;
        }
    }

    const zfstring &propertyTypeId = propertyClassOfRetainProperty->classNameFull();
    zfobj<_ZFP_I_ZFDynamicStaticPropertyValueHolder> wrap;
    if(propertyInitValue != zfnull) {
        wrap->value = zfconv(propertyTypeId, propertyInitValue);
        if(wrap->value == zfnull) {
            d->error(zfstr("invalid init value (%s)\"%s\" for staticProperty: (%s)%s::%s"
                        , propertyInitValue->classData()->classNameFull()
                        , propertyInitValue
                        , propertyTypeId
                        , scope ? scope->scopeNS() : zfstring()
                        , propertyName
                        ));
            return *this;
        }
    }

    const ZFMethod *getterMethod = ZFMethodDynamicRegister(ZFMethodDynamicRegisterParam()
            .methodGenericInvoker(_ZFP_ZFDynamicStaticPropertyGI_getter)
            .dynamicRegisterUserData(wrap)
            .methodNamespace(methodNamespace)
            .ownerClass(ownerClass)
            .methodName(propertyName)
            .returnTypeId(propertyTypeId)
            .methodType(ZFMethodTypeStatic)
            .methodAccessType(getterAccessType)
            );
    if(getterMethod == zfnull) {
        d->error(zfstr("unable to register staticProperty getter: %s::%s", scope ? scope->scopeNS() : zfstring(), propertyName));
        return *this;
    }
    if(setterAccessType == ZFMethodAccessTypePublic) {
        const ZFMethod *setterMethod = ZFMethodDynamicRegister(ZFMethodDynamicRegisterParam()
                .methodGenericInvoker(_ZFP_ZFDynamicStaticPropertyGI_setter)
                .dynamicRegisterUserData(wrap)
                .methodNamespace(methodNamespace)
                .ownerClass(ownerClass)
                .methodName(propertyName)
                .methodParam(propertyTypeId)
                .methodType(ZFMethodTypeStatic)
                .methodAccessType(setterAccessType)
                );
        if(setterMethod == zfnull) {
            ZFMethodDynamicUnregister(getterMethod);
            d->error(zfstr("unable to register staticProperty setter: %s::%s", scope ? scope->scopeNS() : zfstring(), propertyName));
            return *this;
        }
        d->allMethod.add(setterMethod);
        _ZFP_ZFDynamicGlobalState().allMethod.add(setterMethod);
    }
    d->allMethod.add(getterMethod);
    _ZFP_ZFDynamicGlobalState().allMethod.add(getterMethod);
    return *this;
}

// ============================================================
zfclass _ZFP_I_ZFDynamicStaticPropertyWithInit : zfextend ZFObject {
    ZFOBJECT_DECLARE(_ZFP_I_ZFDynamicStaticPropertyWithInit, ZFObject)
public:
    ZFListener impl;
};
static void _ZFP_ZFDynamicStaticPropertyWithInitGI_getter(ZF_IN_OUT const ZFArgs &zfargs) {
    if(!ZFMethodGenericInvokerParamsCheck(zfargs)) {
        return;
    }
    _ZFP_I_ZFDynamicStaticPropertyValueHolder *holder = zfargs.ownerMethod()->dynamicRegisterUserData();
    _ZFP_I_ZFDynamicStaticPropertyWithInit *impl = holder->value;
    if(impl != zfnull) {
        ZFArgs zfargsTmp;
        zfargsTmp.sender(zfobj<v_ZFMethod>(zfargs.ownerMethod()));
        impl->impl.execute(zfargsTmp);
        zfargs.result(zfargsTmp.result());
    }
    else {
        zfargs.result(holder->value);
    }
}
static void _ZFP_ZFDynamicStaticPropertyWithInitGI_setter(ZF_IN_OUT const ZFArgs &zfargs) {
    if(!ZFMethodGenericInvokerParamsCheck(zfargs)) {
        return;
    }
    _ZFP_I_ZFDynamicStaticPropertyValueHolder *holder = zfargs.ownerMethod()->dynamicRegisterUserData();
    holder->value = zfargs.param0();
}
ZFDynamic &ZFDynamic::staticPropertyWithInit(
        ZF_IN const zfstring &propertyTypeId
        , ZF_IN const zfstring &propertyName
        , ZF_IN const ZFListener &propertyInitValue
        , ZF_IN_OPT ZFMethodAccessType setterAccessType /* = ZFMethodAccessTypePublic */
        , ZF_IN_OPT ZFMethodAccessType getterAccessType /* = ZFMethodAccessTypePublic */
        ) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope != zfnull && scope->scopeType == _ZFP_ZFDynamicRegScopeInfo::ScopeType_enum) {
        d->error(zfstr("staticProperty can not be called within enumBegin, property: %s", propertyName));
        return *this;
    }
    zfstring propertyTypeIdFix = d->typeIdFix(propertyTypeId);
    const ZFClass *cls = ZFClass::classForName(propertyTypeIdFix);
    if(cls == zfnull) {
        d->error(zfstr("unknown type \"%s\" for staticProperty: %s::%s", propertyTypeIdFix, scope ? scope->scopeNS() : zfstring(), propertyName));
        return *this;
    }
    return this->staticPropertyWithInit(cls, propertyName, propertyInitValue, setterAccessType, getterAccessType);
}
ZFDynamic &ZFDynamic::staticPropertyWithInit(
        ZF_IN const ZFClass *propertyClassOfRetainProperty
        , ZF_IN const zfstring &propertyName
        , ZF_IN const ZFListener &propertyInitValue
        , ZF_IN_OPT ZFMethodAccessType setterAccessType /* = ZFMethodAccessTypePublic */
        , ZF_IN_OPT ZFMethodAccessType getterAccessType /* = ZFMethodAccessTypePublic */
        ) {
    if(d->errorOccurred) {return *this;}
    _ZFP_ZFDynamicRegScopeInfo *scope = d->scopeList.isEmpty() ? zfnull : ZFCoreArrayGetLast(d->scopeList);
    if(scope != zfnull && scope->scopeType == _ZFP_ZFDynamicRegScopeInfo::ScopeType_enum) {
        d->error(zfstr("staticProperty can not be called within enumBegin, property: %s", propertyName));
        return *this;
    }
    if(propertyClassOfRetainProperty == zfnull) {
        d->error(zfstr("type not set when register property %s::%s", scope ? scope->scopeNS() : zfstring(), propertyName));
        return *this;
    }

    zfstring methodNamespace;
    const ZFClass *ownerClass = zfnull;
    if(scope == zfnull || scope->scopeType == _ZFP_ZFDynamicRegScopeInfo::ScopeType_NS) {
        if(scope) {
            methodNamespace = *(scope->d.NS);
        }
    }
    else {
        ownerClass = scope->d.cls;
    }

    if(ownerClass) {
        if(ownerClass->methodForNameIgnoreParent(
                    propertyName
                    , zfnull
                    ) != zfnull) {
            return *this;
        }
    }
    else {
        if(ZFMethodFuncForName(
                    methodNamespace
                    , propertyName
                    , zfnull
                    ) != zfnull) {
            return *this;
        }
    }

    const zfstring &propertyTypeId = propertyClassOfRetainProperty->classNameFull();
    zfobj<_ZFP_I_ZFDynamicStaticPropertyValueHolder> wrap;
    if(propertyInitValue) {
        zfobj<_ZFP_I_ZFDynamicStaticPropertyWithInit> cbHolder;
        cbHolder->impl = propertyInitValue;
        wrap->value = cbHolder;
    }

    const ZFMethod *getterMethod = ZFMethodDynamicRegister(ZFMethodDynamicRegisterParam()
            .methodGenericInvoker(_ZFP_ZFDynamicStaticPropertyWithInitGI_getter)
            .dynamicRegisterUserData(wrap)
            .methodNamespace(methodNamespace)
            .ownerClass(ownerClass)
            .methodName(propertyName)
            .returnTypeId(propertyTypeId)
            .methodType(ZFMethodTypeStatic)
            .methodAccessType(getterAccessType)
            );
    if(getterMethod == zfnull) {
        d->error(zfstr("unable to register staticProperty getter: %s::%s", scope ? scope->scopeNS() : zfstring(), propertyName));
        return *this;
    }
    if(setterAccessType == ZFMethodAccessTypePublic
            && (scope == zfnull || scope->scopeType == _ZFP_ZFDynamicRegScopeInfo::ScopeType_NS)
            ) {
        const ZFMethod *setterMethod = ZFMethodDynamicRegister(ZFMethodDynamicRegisterParam()
                .methodGenericInvoker(_ZFP_ZFDynamicStaticPropertyWithInitGI_setter)
                .dynamicRegisterUserData(wrap)
                .methodNamespace(methodNamespace)
                .ownerClass(ownerClass)
                .methodName(propertyName)
                .methodParam(propertyTypeId)
                .methodType(ZFMethodTypeStatic)
                .methodAccessType(setterAccessType)
                );
        if(setterMethod == zfnull) {
            ZFMethodDynamicUnregister(getterMethod);
            d->error(zfstr("unable to register staticProperty setter: %s::%s", scope ? scope->scopeNS() : zfstring(), propertyName));
            return *this;
        }
        d->allMethod.add(setterMethod);
        _ZFP_ZFDynamicGlobalState().allMethod.add(setterMethod);
    }
    d->allMethod.add(getterMethod);
    _ZFP_ZFDynamicGlobalState().allMethod.add(getterMethod);
    return *this;
}

zfstring ZFDynamic::currentScope(void) const {
    if(!d->scopeList.isEmpty()) {
        return ZFCoreArrayGetLast(d->scopeList)->scopeNS();
    }
    else {
        return zfnull;
    }
}

// ============================================================
ZFCoreArray<ZFOutput> &ZFDynamic::errorCallbacks(void) {
    static ZFCoreArray<ZFOutput> d;
    return d;
}

void ZFDynamic::objectInfoT(ZF_IN_OUT zfstring &ret) const {
    ret += "<ZFDynamic";

    if(!d->allClass.isEmpty()) {
        ret += " allClass:";
        d->allClass.objectInfoT(ret);
    }

    if(!d->allImplement.isEmpty()) {
        ret += " allImplement:";
        d->allImplement.objectInfoT(ret);
    }

    if(!d->allEnum.isEmpty()) {
        ret += " allEnum:";
        d->allEnum.objectInfoT(ret);
    }

    if(!d->allMethod.isEmpty()) {
        ret += " allMethod:";
        d->allMethod.objectInfoT(ret);
    }

    if(!d->allProperty.isEmpty()) {
        ret += " allProperty:";
        d->allProperty.objectInfoT(ret);
    }

    if(!d->allPropertyLifeCycle.isEmpty()) {
        ret += " allPropertyLifeCycle:";
        d->allPropertyLifeCycle.objectInfoT(ret);
    }

    if(!d->allEvent.isEmpty()) {
        ret += " allEvent:";
        d->allEvent.objectInfoT(ret);
    }

    if(!d->allEventImpl.isEmpty()) {
        ret += " allEventImpl:";
        d->allEventImpl.objectInfoT(ret);
    }

    ret += ">";
}

ZF_GLOBAL_INITIALIZER_INIT_WITH_LEVEL(ZFDynamicErrorCallbacks, ZFLevelZFFrameworkNormal) {
    ZFDynamic::errorCallbacks().add(ZFOutputDefault());
}
ZF_GLOBAL_INITIALIZER_DESTROY(ZFDynamicErrorCallbacks) {
    ZFDynamic::errorCallbacks().removeAll();
}
ZF_GLOBAL_INITIALIZER_END(ZFDynamicErrorCallbacks)

// ============================================================
ZFTYPEID_ACCESS_ONLY_DEFINE(ZFDynamic, ZFDynamic)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_STATIC_3(ZFDynamic, v_ZFDynamic, void, exportTag
        , ZFMP_IN_OUT(const ZFOutput &, output)
        , ZFMP_IN_OPT(zfbool, exportScope, zffalse)
        , ZFMP_IN_OPT(zfbool, exportInternal, zftrue)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, void, removeAll)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, const ZFCoreArray<const ZFClass *> &, allClass)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, const ZFCoreArray<ZFDynamicImplementInfo> &, allImplement)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, const ZFCoreArray<const ZFClass *> &, allEnum)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, const ZFCoreArray<const ZFMethod *> &, allMethod)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, const ZFCoreArray<const ZFProperty *> &, allProperty)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, const ZFCoreArray<ZFDynamicPropLifeCycleInfo> &, allPropertyLifeCycle)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, const ZFCoreArray<zfidentity> &, allEvent)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, const ZFCoreArray<ZFDynamicEventImplInfo> &, allEventImpl)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_3(v_ZFDynamic, ZFDynamic &, classBegin
        , ZFMP_IN(const zfstring &, className)
        , ZFMP_IN(const zfstring &, parentClassName)
        , ZFMP_IN_OPT(ZFObject *, classDynamicRegisterUserData, zfnull)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_3(v_ZFDynamic, ZFDynamic &, classBegin
        , ZFMP_IN(const zfstring &, className)
        , ZFMP_IN_OPT(const ZFClass *, classParent, ZFObject::ClassData())
        , ZFMP_IN_OPT(ZFObject *, classDynamicRegisterUserData, zfnull)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_1(v_ZFDynamic, ZFDynamic &, classBegin
        , ZFMP_IN(const ZFClass *, cls)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_1(v_ZFDynamic, ZFDynamic &, classImplement
        , ZFMP_IN(const ZFClass *, clsToImplement)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, ZFDynamic &, classEnd)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_1(v_ZFDynamic, ZFDynamic &, classCanAllocPublic
        , ZFMP_IN(zfbool, value)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_3(v_ZFDynamic, ZFDynamic &, onEvent
        , ZFMP_IN(zfidentity, eventId)
        , ZFMP_IN(const ZFListener &, callback)
        , ZFMP_IN_OPT(ZFLevel, level, ZFLevelAppNormal)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_1(v_ZFDynamic, ZFDynamic &, onInit
        , ZFMP_IN(const ZFListener &, callback)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_1(v_ZFDynamic, ZFDynamic &, onInitFinish
        , ZFMP_IN(const ZFListener &, callback)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_1(v_ZFDynamic, ZFDynamic &, onDeallocPrepare
        , ZFMP_IN(const ZFListener &, callback)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_1(v_ZFDynamic, ZFDynamic &, onDealloc
        , ZFMP_IN(const ZFListener &, callback)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_2(v_ZFDynamic, ZFDynamic &, onInit
        , ZFMP_IN(const ZFMP &, mp)
        , ZFMP_IN_OPT(const ZFListener &, impl, zfnull)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_STATIC_1(ZFDynamic, v_ZFDynamic, void, onInitImpl
        , ZFMP_IN(const ZFArgs &, zfargs)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, ZFDynamic &, objectInfoImplByProp)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, ZFDynamic &, objectInfoImplByStruct)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, ZFDynamic &, objectHashImplByProp)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, ZFDynamic &, objectCompareImplByProp)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, ZFDynamic &, objectCompareValueImplByProp)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_1(v_ZFDynamic, ZFDynamic &, NSBegin
        , ZFMP_IN(const zfstring &, methodNamespace)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, ZFDynamic &, NSEnd)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_1(v_ZFDynamic, ZFDynamic &, enumBegin
        , ZFMP_IN(const zfstring &, enumClassName)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_1(v_ZFDynamic, ZFDynamic &, enumBeginFlags
        , ZFMP_IN(const zfstring &, enumClassName)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_2(v_ZFDynamic, ZFDynamic &, enumValue
        , ZFMP_IN(const zfstring &, enumName)
        , ZFMP_IN_OPT(zfuint, enumValue, ZFEnumInvalid())
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_1(v_ZFDynamic, ZFDynamic &, enumEnd
        , ZFMP_IN_OPT(zfuint, enumDefault, ZFEnumInvalid())
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_1(v_ZFDynamic, ZFDynamic &, event
        , ZFMP_IN(const zfstring &, name)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_6(v_ZFDynamic, ZFDynamic &, method
        , ZFMP_IN(const zfstring &, returnTypeId)
        , ZFMP_IN(const zfstring &, methodName)
        , ZFMP_IN(const ZFMP &, methodParam)
        , ZFMP_IN(const ZFListener &, methodImpl)
        , ZFMP_IN_OPT(ZFMethodType, methodType, ZFMethodTypeVirtual)
        , ZFMP_IN_OPT(ZFMethodAccessType, methodAccessType, ZFMethodAccessTypePublic)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_1(v_ZFDynamic, ZFDynamic &, method
        , ZFMP_IN(const ZFMethodDynamicRegisterParam &, param)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_4(v_ZFDynamic, ZFDynamic &, staticMethod
        , ZFMP_IN(const zfstring &, returnTypeId)
        , ZFMP_IN(const zfstring &, methodName)
        , ZFMP_IN(const ZFMP &, methodParam)
        , ZFMP_IN(const ZFListener &, methodImpl)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_1(v_ZFDynamic, ZFDynamic &, singleton
        , ZFMP_IN_OPT(const zfstring &, methodName, zftext("instance"))
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_5(v_ZFDynamic, ZFDynamic &, property
        , ZFMP_IN(const zfstring &, propertyTypeId)
        , ZFMP_IN(const zfstring &, propertyName)
        , ZFMP_IN_OPT(ZFObject *, propertyInitValue, zfnull)
        , ZFMP_IN_OPT(ZFMethodAccessType, setterAccessType, ZFMethodAccessTypePublic)
        , ZFMP_IN_OPT(ZFMethodAccessType, getterAccessType, ZFMethodAccessTypePublic)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_5(v_ZFDynamic, ZFDynamic &, property
        , ZFMP_IN(const ZFClass *, propertyClassOfRetainProperty)
        , ZFMP_IN(const zfstring &, propertyName)
        , ZFMP_IN_OPT(ZFObject *, propertyInitValue, zfnull)
        , ZFMP_IN_OPT(ZFMethodAccessType, setterAccessType, ZFMethodAccessTypePublic)
        , ZFMP_IN_OPT(ZFMethodAccessType, getterAccessType, ZFMethodAccessTypePublic)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_5(v_ZFDynamic, ZFDynamic &, propertyWithInit
        , ZFMP_IN(const zfstring &, propertyTypeId)
        , ZFMP_IN(const zfstring &, propertyName)
        , ZFMP_IN(const ZFListener &, propertyInitValue)
        , ZFMP_IN_OPT(ZFMethodAccessType, setterAccessType, ZFMethodAccessTypePublic)
        , ZFMP_IN_OPT(ZFMethodAccessType, getterAccessType, ZFMethodAccessTypePublic)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_5(v_ZFDynamic, ZFDynamic &, propertyWithInit
        , ZFMP_IN(const ZFClass *, propertyClassOfRetainProperty)
        , ZFMP_IN(const zfstring &, propertyName)
        , ZFMP_IN(const ZFListener &, propertyInitValue)
        , ZFMP_IN_OPT(ZFMethodAccessType, setterAccessType, ZFMethodAccessTypePublic)
        , ZFMP_IN_OPT(ZFMethodAccessType, getterAccessType, ZFMethodAccessTypePublic)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_1(v_ZFDynamic, ZFDynamic &, property
        , ZFMP_IN(const ZFPropertyDynamicRegisterParam &, param)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_2(v_ZFDynamic, ZFDynamic &, propertyOnInit
        , ZFMP_IN(const zfstring &, propertyName)
        , ZFMP_IN(const ZFListener &, callback)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_2(v_ZFDynamic, ZFDynamic &, propertyOnUpdate
        , ZFMP_IN(const zfstring &, propertyName)
        , ZFMP_IN(const ZFListener &, callback)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_2(v_ZFDynamic, ZFDynamic &, propertyOnAttach
        , ZFMP_IN(const zfstring &, propertyName)
        , ZFMP_IN(const ZFListener &, callback)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_2(v_ZFDynamic, ZFDynamic &, propertyOnDetach
        , ZFMP_IN(const zfstring &, propertyName)
        , ZFMP_IN(const ZFListener &, callback)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_5(v_ZFDynamic, ZFDynamic &, staticProperty
        , ZFMP_IN(const zfstring &, propertyTypeId)
        , ZFMP_IN(const zfstring &, propertyName)
        , ZFMP_IN_OPT(ZFObject *, propertyInitValue, zfnull)
        , ZFMP_IN_OPT(ZFMethodAccessType, setterAccessType, ZFMethodAccessTypePublic)
        , ZFMP_IN_OPT(ZFMethodAccessType, getterAccessType, ZFMethodAccessTypePublic)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_5(v_ZFDynamic, ZFDynamic &, staticProperty
        , ZFMP_IN(const ZFClass *, propertyClassOfRetainProperty)
        , ZFMP_IN(const zfstring &, propertyName)
        , ZFMP_IN_OPT(ZFObject *, propertyInitValue, zfnull)
        , ZFMP_IN_OPT(ZFMethodAccessType, setterAccessType, ZFMethodAccessTypePublic)
        , ZFMP_IN_OPT(ZFMethodAccessType, getterAccessType, ZFMethodAccessTypePublic)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_5(v_ZFDynamic, ZFDynamic &, staticPropertyWithInit
        , ZFMP_IN(const zfstring &, propertyTypeId)
        , ZFMP_IN(const zfstring &, propertyName)
        , ZFMP_IN(const ZFListener &, propertyInitValue)
        , ZFMP_IN_OPT(ZFMethodAccessType, setterAccessType, ZFMethodAccessTypePublic)
        , ZFMP_IN_OPT(ZFMethodAccessType, getterAccessType, ZFMethodAccessTypePublic)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_5(v_ZFDynamic, ZFDynamic &, staticPropertyWithInit
        , ZFMP_IN(const ZFClass *, propertyClassOfRetainProperty)
        , ZFMP_IN(const zfstring &, propertyName)
        , ZFMP_IN(const ZFListener &, propertyInitValue)
        , ZFMP_IN_OPT(ZFMethodAccessType, setterAccessType, ZFMethodAccessTypePublic)
        , ZFMP_IN_OPT(ZFMethodAccessType, getterAccessType, ZFMethodAccessTypePublic)
        )
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, zfstring, currentScope)
ZFMETHOD_USER_REGISTER_FOR_WRAPPER_FUNC_0(v_ZFDynamic, ZFCoreArray<ZFOutput> &, errorCallbacks)

ZF_NAMESPACE_GLOBAL_END

