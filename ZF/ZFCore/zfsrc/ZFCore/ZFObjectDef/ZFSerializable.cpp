#include "ZFSerializable.h"
#include "ZFObjectImpl.h"
#include "ZFPropertyUtil.h"

#include "../ZFSTLWrapper/zfstlordermap.h"

ZF_NAMESPACE_GLOBAL_BEGIN

// ============================================================
// cache in class's meta data for performance
zfclass _ZFP_I_ZFSerializablePropertyTypeHolder : zfextend ZFObject {
    ZFOBJECT_DECLARE(_ZFP_I_ZFSerializablePropertyTypeHolder, ZFObject)
public:
    zfclassNotPOD Data {
    public:
        const ZFProperty *property;
        ZFSerializablePropertyType propertyType;
    };
public:
    typedef zfimplordermap<zfstring, Data> MapType;
    MapType m; // <propertyName, Data>

public:
    void addData(
            ZF_IN const ZFProperty *property
            , ZF_IN ZFSerializablePropertyType propertyType
            ) {
        zfstlpair<zfstring, Data> entry;
        entry.first = property->propertyName();
        entry.second.property = property;
        entry.second.propertyType = propertyType;
        m.insert(entry);
    }
    Data *get(ZF_IN const zfstring &propertyName) {
        MapType::iterator it = m.find(propertyName);
        if(it != m.end()) {
            return &(it->second);
        }
        else {
            return zfnull;
        }
    }
};

// ============================================================
// ZFSerializable
ZFOBJECT_REGISTER(ZFSerializable)

ZFEVENT_REGISTER(ZFSerializable, SerializeFromPrev)
ZFEVENT_REGISTER(ZFSerializable, SerializeFromPost)
ZFEVENT_REGISTER(ZFSerializable, SerializeToPrev)
ZFEVENT_REGISTER(ZFSerializable, SerializeToPost)

zfbool ZFSerializable::serializable(void) {
    return this->serializableOnCheck();
}
zfbool ZFSerializable::serializeFromData(
            ZF_IN const ZFSerializableData &serializableData
            , ZF_OUT_OPT zfstring *errorHint /* = zfnull */
            , ZF_OUT_OPT ZFSerializableData *errorPos /* = zfnull */
            ) {
    // events
    if(this->toObject()->observerHasAdd(zfself::E_SerializeFromPrev())) {
        ZFArgs zfargs;
        this->toObject()->observerNotify(zfself::E_SerializeFromPrev(), zfargs
                .param0(zfobj<v_ZFSerializableData>(serializableData))
                );
        if(!zfargs.success()) {
            ZFSerializableUtilErrorOccurredAt(errorHint, errorPos, serializableData
                    , "custom serialize failed: %s"
                    , zfargs.errorHint()
                    );
            return zffalse;
        }
    }

    // style logic
    ZFStyleable *styleable = zfcast(ZFStyleable *, this);
    {
        zfstring styleKey = ZFSerializableUtil::checkAttr(serializableData, ZFSerializableKeyword_styleKey);
        if(styleKey != zfnull) {
            if(styleable == zfnull) {
                ZFSerializableUtilErrorOccurredAt(errorHint, errorPos, serializableData
                        , "styleKey exists but the object is not ZFStyleable: %s"
                        , this->toObject()->objectInfoOfInstance()
                        );
                return zffalse;
            }
            styleable->styleKey(styleKey);
        }
    }

    // property with wrappedValuePreferStringConverter or ZFSerializable::serializeFromString
    {
        for(zfiter it = serializableData.attrIter(); it; ++it) {
            zfstring name = serializableData.attrIterKey(it);
            if(serializableData.attrIterResolved(it)) {
                continue;
            }
            const ZFProperty *property = this->classData()->propertyForName(name);
            if(property == zfnull) {
                continue;
            }
            const ZFTypeInfo *typeId = ZFTypeInfoForName(property->propertyTypeId());
            const ZFClass *propertyClass = (typeId != zfnull ? typeId->typeIdClass() : property->propertyClassOfRetainProperty());
            if(propertyClass == zfnull || propertyClass->classIsAbstract()) {
                continue;
            }
            zfauto propertyValue;
            if(!ZFObjectFromStringT(propertyValue, propertyClass, serializableData.attrIterValue(it))) {
                continue;
            }
            property->setterMethod()->methodInvoke(this->toObject(), propertyValue);
            serializableData.attrIterResolveMark(it);
        }
    }

    // property
    {
        _ZFP_I_ZFSerializablePropertyTypeHolder *holder = this->_ZFP_ZFSerializable_getPropertyTypeHolder();
        for(zfindex i = 0; i < serializableData.childCount(); ++i) {
            const ZFSerializableData &element = serializableData.childAt(i);
            if(element.resolved() || element.category() != zfnull) {
                continue;
            }
            zfstring propertyName = ZFSerializableUtil::checkPropertyName(element);
            if(propertyName == zfnull) {
                continue;
            }
            _ZFP_I_ZFSerializablePropertyTypeHolder::Data *data = holder->get(propertyName);
            if(data == zfnull) {
                continue;
            }

            // serialize the property
            switch(data->propertyType) {
                case ZFSerializablePropertyTypeSerializable: {
                        zfstring styleKey = ZFSerializableUtil::checkAttr(element, ZFSerializableKeyword_styleKey);
                        if(styleKey != zfnull) {
                            if(styleable == zfnull) {
                                ZFSerializableUtilErrorOccurredAt(errorHint, errorPos, serializableData
                                        , "styleKey exists in property %s but the object is not ZFStyleable: %s"
                                        , data->property
                                        , this->toObject()->objectInfoOfInstance()
                                        );
                                return zffalse;
                            }
                            styleable->propStyle(data->property->propertyName(), styleKey);
                            break;
                        }
                    }
                    if(!this->serializableOnSerializePropertyFromData(
                                element
                                , data->property
                                , errorHint
                                , errorPos
                                )) {
                        return zffalse;
                    }
                    break;
                case ZFSerializablePropertyTypeEmbeded:
                    if(!this->serializableOnSerializeEmbededPropertyFromData(
                                element
                                , data->property
                                , errorHint
                                , errorPos
                                )) {
                        return zffalse;
                    }
                    break;
                case ZFSerializablePropertyTypeNotSerializable:
                case ZFSerializablePropertyTypeUnspecified:
                default:
                    ZFCoreCriticalShouldNotGoHere();
                    return zffalse;
            }
        }
    }

    // dynamic => subclass
    if(this->classData()->classContainDynamicRegister()) {
        ZFCoreArray<const ZFMethod *> dynamicMethod = this->classData()->methodForNameGetAll(zftext("serializableOnSerializeFromData"));
        if(!dynamicMethod.isEmpty()) {
            zfobj<v_ZFSerializableData> serializableDataHolder(serializableData);
            zfautoT<v_zfstring> errorHintHolder;
            if(errorHint) {
                errorHintHolder = zfobj<v_zfstring>(*errorHint);
            }
            zfautoT<v_ZFSerializableData> errorPosHolder;
            if(errorPos) {
                errorPosHolder = zfobj<v_ZFSerializableData>(*errorPos);
            }
            for(zfindex i = 0; i < dynamicMethod.count(); ++i) {
                if(!(dynamicMethod[i]->methodInvoke(
                                this->toObject()
                                , serializableDataHolder
                                , errorHintHolder
                                , errorPosHolder
                                ).to<v_zfbool *>()->zfv)) {
                    if(errorHint) {
                        *errorHint = errorHintHolder->zfv;
                    }
                    if(errorPos) {
                        *errorPos = errorPosHolder->zfv;
                    }
                    return zffalse;
                }
            }
        }
        else if(!this->serializableOnSerializeFromData(serializableData, errorHint, errorPos)) {
            return zffalse;
        }
    }
    else if(!this->serializableOnSerializeFromData(serializableData, errorHint, errorPos)) {
        return zffalse;
    }

    // mark self as resolved
    serializableData.resolveMark();

    // events
    if(this->toObject()->observerHasAdd(zfself::E_SerializeFromPost())) {
        ZFArgs zfargs;
        this->toObject()->observerNotify(zfself::E_SerializeFromPost(), zfargs
                .param0(zfobj<v_ZFSerializableData>(serializableData))
                );
        if(!zfargs.success()) {
            ZFSerializableUtilErrorOccurredAt(errorHint, errorPos, serializableData
                    , "custom serialize failed: %s"
                    , zfargs.errorHint()
                    );
            return zffalse;
        }
    }

    // check whether all resoved
    if(ZFSerializableDataResolveCheckEnable) {
        zfstring tmp;
        if(ZFSerializableUtil::printResolveStatus(serializableData, ZFOutputForString(tmp))) {
            ZFCoreLogTrim("%s", tmp);
        }
    }

    return zftrue;
}
zfbool ZFSerializable::serializeToData(
        ZF_OUT ZFSerializableData &serializableData
        , ZF_OUT_OPT zfstring *errorHint /* = zfnull */
        , ZF_IN_OPT ZFSerializable *refOwner /* = zfnull */
        ) {
    // events
    if(this->toObject()->observerHasAdd(zfself::E_SerializeToPrev())) {
        ZFArgs zfargs;
        this->toObject()->observerNotify(zfself::E_SerializeToPrev(), zfargs
                .param0(zfobj<v_ZFSerializableData>(serializableData))
                );
        if(!zfargs.success()) {
            ZFSerializableUtilErrorOccurred(errorHint
                    , "custom serialize failed: %s"
                    , zfargs.errorHint()
                    );
            return zffalse;
        }
    }

    zfauto referencedObjectHolder;
    ZFSerializable *referencedObject = zfnull;
    ZFStyleable *styleable = zfcast(ZFStyleable *, this);
    if(styleable != zfnull && styleable->styleKey() != zfnull) {
        referencedObjectHolder = ZFStyleGet(styleable->styleKey());
        referencedObject = referencedObjectHolder;
        serializableData.attr(ZFSerializableKeyword_styleKey, styleable->styleKey());
    }
    if(referencedObject == zfnull) {
        referencedObject = refOwner;
    }

    if(referencedObject != zfnull
            && !referencedObject->classData()->classIsTypeOf(this->classData())
            && !this->classData()->classIsTypeOf(referencedObject->classData())
            ) {
        ZFSerializableUtilErrorOccurred(errorHint
                , "serialize with a reference style object whose type mismatch, self: %s, style: %s"
                , this->classData()->classNameFull()
                , referencedObject->classData()->classNameFull()
                );
        return zffalse;
    }

    // property
    {
        _ZFP_I_ZFSerializablePropertyTypeHolder::MapType &propertyMap = this->_ZFP_ZFSerializable_getPropertyTypeHolder()->m;
        for(_ZFP_I_ZFSerializablePropertyTypeHolder::MapType::iterator it = propertyMap.begin(); it != propertyMap.end(); ++it) {
            _ZFP_I_ZFSerializablePropertyTypeHolder::Data *data = &(it->second);
            switch(data->propertyType) {
                case ZFSerializablePropertyTypeSerializable:
                    if(styleable != zfnull) {
                        const zfstring &styleKey = styleable->propStyle(data->property->propertyName());
                        if(styleKey != zfnull) {
                            ZFSerializableData propertyData;
                            propertyData.itemClass(data->property->propertyTypeId());
                            propertyData.attr(ZFSerializableKeyword_styleKey, styleKey);
                            propertyData.propertyName(data->property->propertyName());
                            serializableData.child(propertyData);
                            break;
                        }
                    }
                    if(!this->serializableOnSerializePropertyToData(
                                serializableData
                                , data->property
                                , errorHint
                                , referencedObject
                                )) {
                        return zffalse;
                    }
                    break;
                case ZFSerializablePropertyTypeEmbeded:
                    if(!this->serializableOnSerializeEmbededPropertyToData(
                                serializableData
                                , data->property
                                , referencedObject
                                , errorHint
                                )) {
                        return zffalse;
                    }
                    break;
                case ZFSerializablePropertyTypeNotSerializable:
                    break;
                case ZFSerializablePropertyTypeUnspecified:
                default:
                    ZFCoreCriticalShouldNotGoHere();
                    return zffalse;
            }
        }
    }

    // dynamic => subclass
    if(this->classData()->classContainDynamicRegister()) {
        ZFCoreArray<const ZFMethod *> dynamicMethod = this->classData()->methodForNameGetAll(zftext("serializableOnSerializeToData"));
        if(!dynamicMethod.isEmpty()) {
            zfobj<v_ZFSerializableData> serializableDataHolder(serializableData);
            zfautoT<v_zfstring> errorHintHolder;
            if(errorHint) {
                errorHintHolder = zfobj<v_zfstring>(*errorHint);
            }
            for(zfindex i = 0; i < dynamicMethod.count(); ++i) {
                if(!(dynamicMethod[i]->methodInvoke(
                                this->toObject()
                                , serializableDataHolder
                                , zfcast(ZFObject *, referencedObject)
                                , errorHintHolder
                                ).to<v_zfbool *>()->zfv)) {
                    if(errorHint) {
                        *errorHint = errorHintHolder->zfv;
                    }
                    return zffalse;
                }
            }
            serializableData = serializableDataHolder->zfv;
        }
        else if(!this->serializableOnSerializeToData(serializableData, errorHint, referencedObject)) {
            return zffalse;
        }
    }
    else if(!this->serializableOnSerializeToData(serializableData, errorHint, referencedObject)) {
        return zffalse;
    }

    serializableData.itemClass(this->classData()->classNameFull());

    // events
    if(this->toObject()->observerHasAdd(zfself::E_SerializeToPost())) {
        ZFArgs zfargs;
        this->toObject()->observerNotify(zfself::E_SerializeToPost(), zfargs
                .param0(zfobj<v_ZFSerializableData>(serializableData))
                );
        if(!zfargs.success()) {
            ZFSerializableUtilErrorOccurred(errorHint
                    , "custom serialize failed: %s"
                    , zfargs.errorHint()
                    );
            return zffalse;
        }
    }

    return zftrue;
}

zfbool ZFSerializable::serializeFromString(
        ZF_IN const zfchar *src
        , ZF_IN_OPT zfindex srcLen /* = zfindexMax() */
        , ZF_OUT_OPT zfstring *errorHint /* = zfnull */
        ) {
    // events
    if(this->toObject()->observerHasAdd(zfself::E_SerializeFromPrev())) {
        ZFArgs zfargs;
        this->toObject()->observerNotify(zfself::E_SerializeFromPrev(), zfargs
                .param0(zfobj<v_zfstring>(srcLen == zfindexMax() ? zftext(src, srcLen) : zfstring(src, srcLen)))
                );
        if(!zfargs.success()) {
            ZFSerializableUtilErrorOccurred(errorHint
                    , "custom serialize failed: %s"
                    , zfargs.errorHint()
                    );
            return zffalse;
        }
    }

    // dynamic
    if(this->classData()->classContainDynamicRegister()) {
        const ZFMethod *dynamicMethod = this->classData()->methodForName(zftext("serializableOnSerializeFromString"));
        if(dynamicMethod) {
            zfautoT<v_zfstring> errorHintHolder;
            if(errorHint) {
                errorHintHolder = zfobj<v_zfstring>(*errorHint);
            }
            if(!(dynamicMethod->methodInvoke(
                            this->toObject()
                            , zfobj<v_zfstring>(zfstring(src, srcLen))
                            , zfobj<v_zfindex>(srcLen)
                            , errorHintHolder
                            ).to<v_zfbool *>()->zfv)) {
                if(errorHint) {
                    *errorHint = errorHintHolder->zfv;
                }
                return zffalse;
            }
        }
        else if(!this->serializableOnSerializeFromString(src, srcLen, errorHint)) {
            return zffalse;
        }
    }
    else if(!this->serializableOnSerializeFromString(src, srcLen, errorHint)) {
        return zffalse;
    }

    // events
    if(this->toObject()->observerHasAdd(zfself::E_SerializeFromPost())) {
        ZFArgs zfargs;
        this->toObject()->observerNotify(zfself::E_SerializeFromPost(), zfargs
                .param0(zfobj<v_zfstring>(srcLen == zfindexMax() ? zftext(src, srcLen) : zfstring(src, srcLen)))
                );
        if(!zfargs.success()) {
            ZFSerializableUtilErrorOccurred(errorHint
                    , "custom serialize failed: %s"
                    , zfargs.errorHint()
                    );
            return zffalse;
        }
    }

    return zftrue;
}
zfbool ZFSerializable::serializeToString(
        ZF_IN_OUT zfstring &ret
        , ZF_OUT_OPT zfstring *errorHint /* = zfnull */
        ) {
    // events
    if(this->toObject()->observerHasAdd(zfself::E_SerializeToPrev())) {
        ZFArgs zfargs;
        this->toObject()->observerNotify(zfself::E_SerializeToPrev(), zfargs
                .param0(zfobj<v_zfstring>(ret))
                );
        if(!zfargs.success()) {
            ZFSerializableUtilErrorOccurred(errorHint
                    , "custom serialize failed: %s"
                    , zfargs.errorHint()
                    );
            return zffalse;
        }
    }

    // dynamic
    if(this->classData()->classContainDynamicRegister()) {
        const ZFMethod *dynamicMethod = this->classData()->methodForName(zftext("serializableOnSerializeToString"));
        if(dynamicMethod) {
            zfobj<v_zfstring> retHolder;
            zfautoT<v_zfstring> errorHintHolder;
            if(errorHint) {
                errorHintHolder = zfobj<v_zfstring>(*errorHint);
            }
            if(!(dynamicMethod->methodInvoke(
                            this->toObject()
                            , retHolder
                            , errorHintHolder
                            ).to<v_zfbool *>()->zfv)) {
                if(errorHint) {
                    *errorHint = errorHintHolder->zfv;
                }
                return zffalse;
            }
            ret += retHolder->zfv;
        }
        else if(!this->serializableOnSerializeToString(ret, errorHint)) {
            return zffalse;
        }
    }
    else if(!this->serializableOnSerializeToString(ret, errorHint)) {
        return zffalse;
    }

    // events
    if(this->toObject()->observerHasAdd(zfself::E_SerializeToPost())) {
        ZFArgs zfargs;
        this->toObject()->observerNotify(zfself::E_SerializeToPost(), zfargs
                .param0(zfobj<v_zfstring>(ret))
                );
        if(!zfargs.success()) {
            ZFSerializableUtilErrorOccurred(errorHint
                    , "custom serialize failed: %s"
                    , zfargs.errorHint()
                    );
            return zffalse;
        }
    }

    return zftrue;
}

void ZFSerializable::serializablePropertyTypeGetAll(
        ZF_OUT ZFCoreArray<const ZFProperty *> &notSerializableProperty
        , ZF_OUT ZFCoreArray<const ZFProperty *> &serializableProperty
        , ZF_OUT ZFCoreArray<const ZFProperty *> &embededProperty
        ) {
    _ZFP_I_ZFSerializablePropertyTypeHolder::MapType &m = this->_ZFP_ZFSerializable_getPropertyTypeHolder()->m;
    for(_ZFP_I_ZFSerializablePropertyTypeHolder::MapType::iterator it = m.begin(); it != m.end(); ++it) {
        _ZFP_I_ZFSerializablePropertyTypeHolder::Data *data = &(it->second);
        switch(data->propertyType) {
            case ZFSerializablePropertyTypeNotSerializable:
                notSerializableProperty.add(data->property);
                break;
            case ZFSerializablePropertyTypeSerializable:
                serializableProperty.add(data->property);
                break;
            case ZFSerializablePropertyTypeEmbeded:
                embededProperty.add(data->property);
                break;
            case ZFSerializablePropertyTypeUnspecified:
            default:
                break;
        }
    }
}
zfstring ZFSerializable::serializablePropertyTypeInfo(void) {
    ZFCoreArray<const ZFProperty *> notSerializableProperty;
    ZFCoreArray<const ZFProperty *> serializableProperty;
    ZFCoreArray<const ZFProperty *> embededProperty;
    this->serializablePropertyTypeGetAll(notSerializableProperty, serializableProperty, embededProperty);

    zfstring ret;
    ret += "not serializable:\n";
    for(zfindex i = 0; i < notSerializableProperty.count(); ++i) {
        const ZFProperty *p = notSerializableProperty[i];
        zfstringAppend(ret, "    (%s) %s::%s", p->propertyTypeName(), p->ownerClass()->className(), p->propertyName());
    }
    ret += "serializable:\n";
    for(zfindex i = 0; i < serializableProperty.count(); ++i) {
        const ZFProperty *p = serializableProperty[i];
        zfstringAppend(ret, "    (%s) %s::%s", p->propertyTypeName(), p->ownerClass()->className(), p->propertyName());
    }
    ret += "embeded:\n";
    for(zfindex i = 0; i < embededProperty.count(); ++i) {
        const ZFProperty *p = embededProperty[i];
        zfstringAppend(ret, "    (%s) %s::%s", p->propertyTypeName(), p->ownerClass()->className(), p->propertyName());
    }
    return ret;
}

_ZFP_I_ZFSerializablePropertyTypeHolder *ZFSerializable::_ZFP_ZFSerializable_getPropertyTypeHolder(void) {
    ZFCoreMutexLocker();
    _ZFP_I_ZFSerializablePropertyTypeHolder *holder = this->classData()->dataCache(_ZFP_I_ZFSerializablePropertyTypeHolder::ClassData()->classNameFull());
    if(holder == zfnull) {
        zfobj<_ZFP_I_ZFSerializablePropertyTypeHolder> holderTmp;
        ZFCoreArray<const ZFProperty *> allProperty;
        {
            // the order affects the serialization step's order,
            // sort parent's property first for human-readable
            ZFCoreArray<const ZFClass *> allClass;
            const ZFClass *tmpCls = this->classData();
            allClass.add(tmpCls);
            do {
                for(zfindex i = tmpCls->dynamicInterfaceCount() - 1; i != zfindexMax(); --i) {
                    allClass.add(tmpCls->dynamicInterfaceAt(i));
                }
                for(zfindex i = tmpCls->implementedInterfaceCount() - 1; i != zfindexMax(); --i) {
                    allClass.add(tmpCls->implementedInterfaceAt(i));
                }
                if(tmpCls->classParent() != zfnull) {
                    allClass.add(tmpCls->classParent());
                }
                tmpCls = tmpCls->classParent();
            } while(tmpCls != zfnull);
            for(zfindex i = allClass.count() - 1; i != zfindexMax(); --i) {
                allClass[i]->propertyGetAllIgnoreParentT(allProperty);
            }
        }

        ZFCoreArray<const ZFMethod *> dynamicMethod = this->classData()->methodForNameGetAll(zftext("serializableOnCheckPropertyType"));
        for(zfindex i = 0; i < allProperty.count(); ++i) {
            const ZFProperty *property = allProperty[i];

            ZFSerializablePropertyType propertyType = ZFSerializablePropertyTypeUnspecified;
            if(!dynamicMethod.isEmpty()) {
                for(zfindex i = 0; i < dynamicMethod.count(); ++i) {
                    ZFSerializablePropertyType propertyTypeTmp = dynamicMethod[i]->methodInvoke(
                            dynamicMethod[i]->methodType() == ZFMethodTypeStatic ? zfnull : this->toObject()
                            , zfobj<v_ZFProperty>(property)
                            ).to<v_ZFSerializablePropertyType *>()->zfv;
                    if(propertyTypeTmp == ZFSerializablePropertyTypeNotSerializable) {
                        propertyType = propertyTypeTmp;
                        break;
                    }
                    else if(propertyTypeTmp != ZFSerializablePropertyTypeUnspecified) {
                        propertyType = propertyTypeTmp;
                    }
                }
            }
            if(propertyType == ZFSerializablePropertyTypeUnspecified) {
                propertyType = this->serializableOnCheckPropertyType(property);
            }

            switch(propertyType) {
                case ZFSerializablePropertyTypeUnspecified:
                    break;
                case ZFSerializablePropertyTypeNotSerializable:
                    break;
                case ZFSerializablePropertyTypeSerializable:
                    holderTmp->addData(property, ZFSerializablePropertyTypeSerializable);
                    break;
                case ZFSerializablePropertyTypeEmbeded:
                    holderTmp->addData(property, ZFSerializablePropertyTypeEmbeded);
                    break;
                default:
                    ZFCoreCriticalShouldNotGoHere();
                    return zfnull;
            }
        }

        holder = holderTmp;
        this->classData()->dataCache(
                _ZFP_I_ZFSerializablePropertyTypeHolder::ClassData()->classNameFull()
                , holderTmp
                );
    }
    return holder;
}
void ZFSerializable::serializableGetAllSerializablePropertyT(ZF_IN_OUT ZFCoreArray<const ZFProperty *> &ret) {
    _ZFP_I_ZFSerializablePropertyTypeHolder::MapType &m = this->_ZFP_ZFSerializable_getPropertyTypeHolder()->m;
    for(_ZFP_I_ZFSerializablePropertyTypeHolder::MapType::iterator it = m.begin(); it != m.end(); ++it) {
        _ZFP_I_ZFSerializablePropertyTypeHolder::Data *data = &(it->second);
        if(data->propertyType == ZFSerializablePropertyTypeSerializable) {
            ret.add(data->property);
        }
    }
}
void ZFSerializable::serializableGetAllSerializableEmbededPropertyT(ZF_IN_OUT ZFCoreArray<const ZFProperty *> &ret) {
    _ZFP_I_ZFSerializablePropertyTypeHolder::MapType &m = this->_ZFP_ZFSerializable_getPropertyTypeHolder()->m;
    for(_ZFP_I_ZFSerializablePropertyTypeHolder::MapType::iterator it = m.begin(); it != m.end(); ++it) {
        _ZFP_I_ZFSerializablePropertyTypeHolder::Data *data = &(it->second);
        if(data->propertyType == ZFSerializablePropertyTypeEmbeded) {
            ret.add(data->property);
        }
    }
}

ZFSerializablePropertyType ZFSerializable::serializableOnCheckPropertyType(ZF_IN const ZFProperty *property) {
    if(property->propertyName()[0] == '_') {
        return ZFSerializablePropertyTypeNotSerializable;
    }
    if(property->isRetainProperty()) {
        if(property->setterMethod()->isPrivate()) {
            if(property->getterMethod()->isPrivate()
                    || !property->propertyClassOfRetainProperty()->classIsTypeOf(ZFSerializable::ClassData())
                    ) {
                return ZFSerializablePropertyTypeNotSerializable;
            }
            else {
                return ZFSerializablePropertyTypeEmbeded;
            }
        }
        else {
            if(property->getterMethod()->isPrivate()) {
                return ZFSerializablePropertyTypeNotSerializable;
            }
            else {
                return ZFSerializablePropertyTypeSerializable;
            }
        }
    }
    else {
        if(!property->propertySerializable()
                || property->getterMethod()->isPrivate()
                ) {
            return ZFSerializablePropertyTypeNotSerializable;
        }
        else {
            return ZFSerializablePropertyTypeSerializable;
        }
    }
}

zfbool ZFSerializable::serializableOnSerializePropertyFromData(
        ZF_IN const ZFSerializableData &propertyData
        , ZF_IN const ZFProperty *property
        , ZF_OUT_OPT zfstring *errorHint /* = zfnull */
        , ZF_OUT_OPT ZFSerializableData *errorPos /* = zfnull */
        ) {
    if(property->isRetainProperty()) {
        zfauto obj;
        if(!ZFObjectFromDataT(obj, propertyData, errorHint, errorPos)) {
            return zffalse;
        }
        if(obj != zfnull && !obj->classData()->classIsTypeOf(property->propertyClassOfRetainProperty())) {
            ZFSerializableUtilErrorOccurredAt(errorHint, errorPos, propertyData
                    , "object %s not type of %s"
                    , obj->objectInfoOfInstance()
                    , property->propertyClassOfRetainProperty()->classNameFull()
                    );
            return zffalse;
        }
        property->setterMethod()->methodInvoke(this->toObject(), obj);
        return zftrue;
    }
    else {
        const ZFTypeInfo *typeId = ZFTypeInfoForName(property->propertyTypeId());
        if(typeId == zfnull) {
            ZFSerializableUtilErrorOccurredAt(errorHint, errorPos, propertyData
                    , "property %s is not serializable"
                    , property
                    );
            return zffalse;
        }

        const ZFClass *propertyClass = typeId->typeIdClass();
        if(propertyClass == zfnull || propertyClass->classIsAbstract()) {
            ZFSerializableUtilErrorOccurredAt(errorHint, errorPos, propertyData
                    , "property %s is not serializable"
                    , property->propertyName()
                    );
            return zffalse;
        }
        zfauto propertyValue = propertyClass->newInstance();
        if(!zfcast(ZFTypeIdWrapper *, propertyValue)->zfvFromData(propertyData, errorHint, errorPos)) {
            return zffalse;
        }
        property->setterMethod()->methodInvoke(this->toObject(), propertyValue);
        return zftrue;
    }
}
zfbool ZFSerializable::serializableOnSerializePropertyToData(
        ZF_OUT ZFSerializableData &ownerData
        , ZF_IN const ZFProperty *property
        , ZF_OUT_OPT zfstring *errorHint /* = zfnull */
        , ZF_IN_OPT ZFSerializable *refOwner /* = zfnull */
        ) {
    if(refOwner != zfnull
            && ZFPropertyCompareValue(property, this->toObject(), refOwner->toObject()) == ZFCompareEqual
            ) {
        return zftrue;
    }
    if(property->callbackIsInitValue(property, this->toObject(), zfnull)) {
        return zftrue;
    }

    zfauto propertyValue = property->getterMethod()->methodInvoke(this->toObject());
    ZFSerializable *wrapper = propertyValue;
    if(wrapper != zfnull) {
        zfstring value;
        if(wrapper->serializeToString(value)) {
            ownerData.attr(property->propertyName(), value);
            return zftrue;
        }
    }

    if(property->isRetainProperty()) {
        ZFSerializableData propertyData;
        if(!ZFObjectToDataT(propertyData, propertyValue, errorHint)) {
            return zffalse;
        }
        propertyData.propertyName(property->propertyName());
        ownerData.child(propertyData);
        return zftrue;
    }
    else {
        if(propertyValue == zfnull) {
            ZFSerializableUtilErrorOccurred(errorHint
                    , "property %s is not serializable"
                    , property->propertyName()
                    );
            return zffalse;
        }
        ZFSerializableData propertyData;
        if(!zfcast(ZFTypeIdWrapper *, propertyValue)->zfvToData(propertyData, errorHint)) {
            return zffalse;
        }
        propertyData.propertyName(property->propertyName());
        ownerData.child(propertyData);
        return zftrue;
    }
}
zfbool ZFSerializable::serializableOnSerializeEmbededPropertyFromData(
        ZF_IN const ZFSerializableData &propertyData
        , ZF_IN const ZFProperty *property
        , ZF_OUT_OPT zfstring *errorHint /* = zfnull */
        , ZF_OUT_OPT ZFSerializableData *errorPos /* = zfnull */
        ) {
    zfauto obj = property->getterMethod()->methodInvoke(this->toObject());
    if(obj == zfnull) {
        ZFSerializableUtilErrorOccurred(errorHint
                , "embeded property %s is null while serializing \"%s\""
                , property->propertyName()
                , this->classData()->classNameFull()
                );
        return zffalse;
    }
    else if(!ZFObjectIsSerializable(obj)) {
        ZFSerializableUtilErrorOccurred(errorHint
                , "not serializable object %s while serializing \"%s\""
                , obj->objectInfoOfInstance()
                , this->classData()->classNameFull()
                );
        return zffalse;
    }
    else {
        const ZFClass *cls = ZFClass::classForName(propertyData.itemClass());
        if(cls == zfnull) {
            ZFSerializableUtilErrorOccurred(errorHint
                    , "no class named %s while serializing \"%s\"'s property %s"
                    , propertyData.itemClass()
                    , this->classData()->classNameFull()
                    , property->propertyName()
                    );
            return zffalse;
        }
        else if(!cls->classIsTypeOf(property->propertyClassOfRetainProperty())) {
            ZFSerializableUtilErrorOccurred(errorHint
                    , "node %s is not type of %s while serializing \"%s\"'s property %s"
                    , propertyData.itemClass()
                    , property->propertyClassOfRetainProperty()->classNameFull()
                    , this->classData()->classNameFull()
                    , property->propertyName()
                    );
            return zffalse;
        }
    }
    return zfcast(zfself *, obj)->serializeFromData(propertyData, errorHint, errorPos);
}
zfbool ZFSerializable::serializableOnSerializeEmbededPropertyToData(
        ZF_OUT ZFSerializableData &ownerData
        , ZF_IN const ZFProperty *property
        , ZF_IN ZFSerializable *refOwner
        , ZF_OUT_OPT zfstring *errorHint /* = zfnull */
        ) {
    if(refOwner != zfnull
            && ZFPropertyCompareValue(property, this->toObject(), refOwner->toObject()) == ZFCompareEqual
            ) {
        return zftrue;
    }
    zfauto initValue;
    if(property->callbackIsInitValue(property, this->toObject(), &initValue)) {
        return zftrue;
    }

    zfauto objHolder = property->getterMethod()->methodInvoke(this->toObject());
    ZFSerializable *obj = objHolder;
    if(obj == zfnull || !ZFObjectIsSerializable(obj->toObject())) {
        return zftrue;
    }

    ZFSerializable *propertyRef = zfnull;
    if(refOwner != zfnull) {
        zfauto t = property->getterMethod()->methodInvoke(refOwner->toObject());
        if(t != zfnull) {
            propertyRef = t;
        }
    }
    if(propertyRef == zfnull) {
        propertyRef = initValue;
    }

    ZFSerializableData propertyData;
    if(!obj->serializeToData(propertyData, errorHint, propertyRef)) {
        return zffalse;
    }

    if(propertyData.childCount() == 0
            && propertyData.attrCount() == 0
            ) {
        propertyData.itemClass(zfnull);
    }
    propertyData.propertyName(property->propertyName());
    ownerData.child(propertyData);
    return zftrue;
}

void ZFSerializable::serializableInfoT(ZF_IN_OUT zfstring &ret) {
    ZFSerializableData serializableData;
    if(!this->serializable()
            || !this->serializeToData(serializableData)
            ) {
        ret += ZFTOKEN_ZFObjectInfoLeft;
        this->toObject()->objectInfoOfInstanceT(ret);
        ret += ": not serializable";
        ret += ZFTOKEN_ZFObjectInfoRight;
    }
    else {
        serializableData.objectInfoT(ret);
    }
}

// ============================================================
zfbool ZFObjectIsSerializable(ZF_IN ZFObject *obj) {
    if(obj == zfnull) {
        return zftrue;
    }
    else {
        ZFSerializable *tmp = zfcast(ZFSerializable *, obj);
        return (tmp != zfnull && tmp->serializable());
    }
}

// ============================================================
zfbool ZFObjectFromDataT(
        ZF_OUT zfauto &result
        , ZF_IN const ZFSerializableData &serializableData
        , ZF_OUT_OPT zfstring *errorHint /* = zfnull */
        , ZF_OUT_OPT ZFSerializableData *errorPos /* = zfnull */
        ) {
    result = zfnull;

    zfstring serializableClass = ZFSerializableUtil::requireItemClass(serializableData, ZFTypeId_none(), errorHint, errorPos);
    if(serializableClass == zfnull) {
        return zffalse;
    }
    if(zfstringIsEqual(serializableClass, ZFSerializableKeyword_null)) {
        serializableData.resolveMark();
        return zftrue;
    }

    const ZFClass *cls = ZFClass::classForName(serializableClass);
    if(cls == zfnull) {
        if(cls == zfnull) {
            ZFSerializableUtilErrorOccurredAt(errorHint, errorPos, serializableData
                    , "no class named \"%s\""
                    , serializableData.itemClass()
                    );
            return zffalse;
        }
    }
    zfauto obj;
    {
        const ZFMethod *overridedCreateMethod = cls->methodForNameIgnoreParent(ZFSerializableKeyword_serializableNewInstance);
        if(overridedCreateMethod != zfnull) {
            obj = overridedCreateMethod->methodInvoke();
        }
        else {
            obj = cls->newInstance();
        }
    }
    ZFSerializable *tmp = obj;
    if(tmp == zfnull || !tmp->serializable()) {
        ZFSerializableUtilErrorOccurredAt(errorHint, errorPos, serializableData
                , "object %s not serializable"
                , ZFObjectInfoOfInstance(obj)
                );
        return zffalse;
    }
    if(!tmp->serializeFromData(serializableData, errorHint, errorPos)) {
        return zffalse;
    }
    result = obj;
    return zftrue;
}
zfauto ZFObjectFromData(
        ZF_IN const ZFSerializableData &serializableData
        , ZF_OUT_OPT zfstring *errorHint /* = zfnull */
        , ZF_OUT_OPT ZFSerializableData *errorPos /* = zfnull */
        ) {
    zfauto result;
    ZFObjectFromDataT(result, serializableData, errorHint, errorPos);
    return result;
}
zfbool ZFObjectToDataT(
        ZF_OUT ZFSerializableData &serializableData
        , ZF_IN ZFObject *obj
        , ZF_OUT_OPT zfstring *errorHint /* = zfnull */
        , ZF_IN_OPT ZFSerializable *refOwner /* = zfnull */
        ) {
    if(obj == zfnull) {
        serializableData.itemClass(ZFSerializableKeyword_null);
        return zftrue;
    }
    ZFSerializable *tmp = zfcast(ZFSerializable *, obj);
    if(tmp == zfnull || !tmp->serializable()) {
        ZFSerializableUtilErrorOccurred(errorHint
                , "object %s not serializable"
                , obj->objectInfoOfInstance()
                );
        return zffalse;
    }
    return tmp->serializeToData(serializableData, errorHint, refOwner);
}
ZFSerializableData ZFObjectToData(
        ZF_IN ZFObject *obj
        , ZF_OUT_OPT zfbool *outSuccess /* = zfnull */
        , ZF_OUT_OPT zfstring *errorHint /* = zfnull */
        , ZF_IN_OPT ZFSerializable *refOwner /* = zfnull */
        ) {
    ZFSerializableData serializableData;
    zfbool success = ZFObjectToDataT(serializableData, obj, errorHint, refOwner);
    if(outSuccess != zfnull) {
        *outSuccess = success;
    }
    if(success) {
        return serializableData;
    }
    return ZFSerializableData();
}

static ZFSerializable *_ZFP_ZFObjectFromStringPrepare(
        ZF_OUT zfauto &result
        , ZF_IN const ZFClass *cls
        , ZF_OUT_OPT zfstring *errorHint /* = zfnull */
        ) {
    if(cls == zfnull) {
        if(errorHint) {
            *errorHint += "null class";
        }
        return zfnull;
    }
    if(!cls->classIsTypeOf(ZFSerializable::ClassData())) {
        if(errorHint) {
            zfstringAppend(*errorHint, "class is not serializable: %s", cls);
        }
        return zfnull;
    }
    const ZFMethod *createMethod = cls->methodForName(ZFSerializableKeyword_serializableNewInstance);
    if(createMethod == zfnull) {
        result = cls->newInstance();
    }
    else {
        result = createMethod->methodInvoke();
    }
    ZFSerializable *serializable = result;
    if(serializable == zfnull) {
        result = zfnull;
        if(errorHint) {
            zfstringAppend(*errorHint, "failed to alloc class: %s", cls);
        }
        return zfnull;
    }
    return serializable;
}
zfbool ZFObjectFromStringT(
        ZF_OUT zfauto &result
        , ZF_IN const ZFClass *cls
        , ZF_IN const zfchar *src
        , ZF_IN_OPT zfindex srcLen /* = zfindexMax() */
        , ZF_OUT_OPT zfstring *errorHint /* = zfnull */
        ) {
    ZFSerializable *serializable = _ZFP_ZFObjectFromStringPrepare(result, cls, errorHint);
    if(serializable == zfnull
            || !serializable->serializeFromString(src, srcLen, errorHint)
            ) {
        result = zfnull;
        return zffalse;
    }
    else {
        return zftrue;
    }
}

zfbool ZFObjectToStringT(
        ZF_IN_OUT zfstring &ret
        , ZF_IN ZFObject *obj
        , ZF_OUT_OPT zfstring *errorHint /* = zfnull */
        ) {
    if(obj == zfnull) {
        return zftrue;
    }
    ZFSerializable *t = zfcast(ZFSerializable *, obj);
    if(t == zfnull) {
        return zffalse;
    }
    return t->serializeToString(ret, errorHint);
}

zfbool ZFObjectFromStringOrDataT(
        ZF_OUT zfauto &result
        , ZF_IN const ZFClass *cls
        , ZF_IN const zfchar *src
        , ZF_IN_OPT zfindex srcLen /* = zfindexMax() */
        , ZF_OUT_OPT zfstring *errorHint /* = zfnull */
        ) {
    ZFSerializable *serializable = _ZFP_ZFObjectFromStringPrepare(result, cls, errorHint);
    if(serializable == zfnull) {
        result = zfnull;
        return zffalse;
    }
    zfstring errorHintTmp;
    if(serializable->serializeFromString(src, srcLen, errorHint ? &errorHintTmp : zfnull)) {
        return zftrue;
    }

    ZFSerializableData sd;
    if(!ZFSerializableDataFromStringT(sd, src, srcLen)) {
        if(errorHint) {
            *errorHint += errorHintTmp;
        }
        result = zfnull;
        return zffalse;
    }
    if(!serializable->serializeFromData(sd, errorHint)) {
        result = zfnull;
        return zffalse;
    }
    return zftrue;
}

zfbool ZFObjectToStringOrDataT(
        ZF_IN_OUT zfstring &ret
        , ZF_IN ZFObject *obj
        , ZF_OUT_OPT zfstring *errorHint /* = zfnull */
        ) {
    if(ZFObjectToStringT(ret, obj)) {
        return zftrue;
    }
    ZFSerializableData sd;
    if(!ZFObjectToDataT(sd, obj, errorHint)) {
        return zffalse;
    }
    return ZFSerializableDataToStringT(ret, sd, errorHint);
}

// ============================================================
ZFMETHOD_USER_REGISTER_FOR_ZFOBJECT_FUNC_0(ZFSerializable, zfbool, serializable)
ZFMETHOD_USER_REGISTER_FOR_ZFOBJECT_FUNC_3(ZFSerializable, zfbool, serializeFromData
        , ZFMP_IN(const ZFSerializableData &, serializableData)
        , ZFMP_OUT_OPT(zfstring *, errorHint, zfnull)
        , ZFMP_OUT_OPT(ZFSerializableData *, errorPos, zfnull)
        )
ZFMETHOD_USER_REGISTER_FOR_ZFOBJECT_FUNC_3(ZFSerializable, zfbool, serializeToData
        , ZFMP_OUT(ZFSerializableData &, serializableData)
        , ZFMP_OUT_OPT(zfstring *, errorHint, zfnull)
        , ZFMP_IN_OPT(ZFSerializable *, refOwner, zfnull)
        )
ZFMETHOD_USER_REGISTER_FOR_ZFOBJECT_FUNC_3(ZFSerializable, zfbool, serializeFromString
        , ZFMP_IN(const zfchar *, src)
        , ZFMP_IN_OPT(zfindex, srcLen, zfindexMax())
        , ZFMP_OUT_OPT(zfstring *, errorHint, zfnull)
        )
ZFMETHOD_USER_REGISTER_FOR_ZFOBJECT_FUNC_2(ZFSerializable, zfbool, serializeToString
        , ZFMP_IN_OUT(zfstring &, ret)
        , ZFMP_OUT_OPT(zfstring *, errorHint, zfnull)
        )
ZFMETHOD_USER_REGISTER_FOR_ZFOBJECT_FUNC_3(ZFSerializable, void, serializablePropertyTypeGetAll
        , ZFMP_OUT(ZFCoreArray<const ZFProperty *> &, notSerializableProperty)
        , ZFMP_OUT(ZFCoreArray<const ZFProperty *> &, serializableProperty)
        , ZFMP_OUT(ZFCoreArray<const ZFProperty *> &, embededProperty)
        )
ZFMETHOD_USER_REGISTER_FOR_ZFOBJECT_FUNC_0(ZFSerializable, zfstring, serializablePropertyTypeInfo)
ZFMETHOD_USER_REGISTER_FOR_ZFOBJECT_FUNC_1(ZFSerializable, void, serializableGetAllSerializablePropertyT
        , ZFMP_IN_OUT(ZFCoreArray<const ZFProperty *> &, ret)
        )
ZFMETHOD_USER_REGISTER_FOR_ZFOBJECT_FUNC_0(ZFSerializable, ZFCoreArray<const ZFProperty *>, serializableGetAllSerializableProperty)
ZFMETHOD_USER_REGISTER_FOR_ZFOBJECT_FUNC_1(ZFSerializable, void, serializableGetAllSerializableEmbededPropertyT
        , ZFMP_IN_OUT(ZFCoreArray<const ZFProperty *> &, ret)
        )
ZFMETHOD_USER_REGISTER_FOR_ZFOBJECT_FUNC_0(ZFSerializable, ZFCoreArray<const ZFProperty *>, serializableGetAllSerializableEmbededProperty)
ZFMETHOD_USER_REGISTER_FOR_ZFOBJECT_FUNC_1(ZFSerializable, void, serializableInfoT
        , ZFMP_IN_OUT(zfstring &, ret)
        )
ZFMETHOD_USER_REGISTER_FOR_ZFOBJECT_FUNC_0(ZFSerializable, zfstring, serializableInfo)

ZFMETHOD_FUNC_USER_REGISTER_FOR_FUNC_1(zfbool, ZFObjectIsSerializable
        , ZFMP_IN(ZFObject *, obj)
        )

ZFMETHOD_FUNC_USER_REGISTER_FOR_FUNC_4(zfbool, ZFObjectFromDataT
        , ZFMP_OUT(zfauto &, result)
        , ZFMP_IN(const ZFSerializableData &, serializableData)
        , ZFMP_OUT_OPT(zfstring *, errorHint, zfnull)
        , ZFMP_OUT_OPT(ZFSerializableData *, errorPos, zfnull)
        )
ZFMETHOD_FUNC_USER_REGISTER_FOR_FUNC_3(zfauto, ZFObjectFromData
        , ZFMP_IN(const ZFSerializableData &, serializableData)
        , ZFMP_OUT_OPT(zfstring *, errorHint, zfnull)
        , ZFMP_OUT_OPT(ZFSerializableData *, errorPos, zfnull)
        )
ZFMETHOD_FUNC_USER_REGISTER_FOR_FUNC_4(zfbool, ZFObjectToDataT
        , ZFMP_OUT(ZFSerializableData &, serializableData)
        , ZFMP_IN(ZFObject *, obj)
        , ZFMP_OUT_OPT(zfstring *, errorHint, zfnull)
        , ZFMP_IN_OPT(ZFSerializable *, refOwner, zfnull)
        )
ZFMETHOD_FUNC_USER_REGISTER_FOR_FUNC_4(ZFSerializableData, ZFObjectToData
        , ZFMP_IN(ZFObject *, obj)
        , ZFMP_OUT_OPT(zfbool *, outSuccess, zfnull)
        , ZFMP_OUT_OPT(zfstring *, errorHint, zfnull)
        , ZFMP_IN_OPT(ZFSerializable *, refOwner, zfnull)
        )
ZFMETHOD_FUNC_USER_REGISTER_FOR_FUNC_5(zfbool, ZFObjectFromStringT
        , ZFMP_OUT(zfauto &, result)
        , ZFMP_IN(const ZFClass *, cls)
        , ZFMP_IN(const zfchar *, src)
        , ZFMP_IN_OPT(zfindex, srcLen, zfindexMax())
        , ZFMP_OUT_OPT(zfstring *, errorHint, zfnull)
        )
ZFMETHOD_FUNC_USER_REGISTER_FOR_FUNC_4(zfauto, ZFObjectFromString
        , ZFMP_IN(const ZFClass *, cls)
        , ZFMP_IN(const zfchar *, src)
        , ZFMP_IN_OPT(zfindex, srcLen, zfindexMax())
        , ZFMP_OUT_OPT(zfstring *, errorHint, zfnull)
        )
ZFMETHOD_FUNC_USER_REGISTER_FOR_FUNC_3(zfbool, ZFObjectToStringT
        , ZFMP_IN_OUT(zfstring &, ret)
        , ZFMP_IN(ZFObject *, obj)
        , ZFMP_OUT_OPT(zfstring *, errorHint, zfnull)
        )
ZFMETHOD_FUNC_USER_REGISTER_FOR_FUNC_2(zfstring, ZFObjectToString
        , ZFMP_IN(ZFObject *, obj)
        , ZFMP_OUT_OPT(zfstring *, errorHint, zfnull)
        )
ZFMETHOD_FUNC_USER_REGISTER_FOR_FUNC_5(zfbool, ZFObjectFromStringOrDataT
        , ZFMP_OUT(zfauto &, result)
        , ZFMP_IN(const ZFClass *, cls)
        , ZFMP_IN(const zfchar *, src)
        , ZFMP_IN_OPT(zfindex, srcLen, zfindexMax())
        , ZFMP_OUT_OPT(zfstring *, errorHint, zfnull)
        )
ZFMETHOD_FUNC_USER_REGISTER_FOR_FUNC_4(zfauto, ZFObjectFromStringOrData
        , ZFMP_IN(const ZFClass *, cls)
        , ZFMP_IN(const zfchar *, src)
        , ZFMP_IN_OPT(zfindex, srcLen, zfindexMax())
        , ZFMP_OUT_OPT(zfstring *, errorHint, zfnull)
        )
ZFMETHOD_FUNC_USER_REGISTER_FOR_FUNC_3(zfbool, ZFObjectToStringOrDataT
        , ZFMP_IN_OUT(zfstring &, ret)
        , ZFMP_IN(ZFObject *, obj)
        , ZFMP_OUT_OPT(zfstring *, errorHint, zfnull)
        )
ZFMETHOD_FUNC_USER_REGISTER_FOR_FUNC_2(zfstring, ZFObjectToStringOrData
        , ZFMP_IN(ZFObject *, obj)
        , ZFMP_OUT_OPT(zfstring *, errorHint, zfnull)
        )

ZF_NAMESPACE_GLOBAL_END

