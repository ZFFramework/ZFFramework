/**
 * @page DocTag_Tutorial_Serializable Serializable
 *
 * to make an object serializable is easy:
 * @code
 *   // extend from any ZFSerializable type
 *   zfclass MyObject : zfextend ZFSerializable {
 *       ZFOBJECT_DECLARE(MyObject, MyParent)
 *
 *       // normal property value would be serialized automatically
 *       ZFPROPERTY_ASSIGN(zfindex, myProperty)
 *
 *       // object type property can be serialized automatically
 *       // if it's serializable
 *       ZFPROPERTY_RETAIN(zfanyT<SomeSerializable>, mySerializableProperty)
 *   };
 * @endcode
 *
 * once declared, the object can be serialized by:
 * @code
 *   zfobj<MyObject> obj;
 *
 *   // serialize to an data holder,
 *   // which can be converted to raw data and write to file,
 *   // you may also convert it to xml or json or other data formats
 *   ZFSerializableData data = ZFObjectToData(obj);
 *
 *   // serialize object from existing data
 *   zfauto serializedObject = ZFObjectFromData(data);
 * @endcode
 *
 * @section DocTag_Tutorial_Serializable_Advanced Advanced
 * if any of contents of your object can't be serialized automatically,
 * you may override some methods to supply your own serialize logic:
 * @code
 *   zfclass MyObject : zfextend ZFSerializable {
 *       ZFOBJECT_DECLARE(MyObject, ZFSerializable)
 *
 *   protected:
 *       virtual zfbool serializableOnSerializeFromData(
 *               ZF_IN const ZFSerializableData &serializableData
 *               , ZF_OUT_OPT zfstring *errorHint = zfnull
 *               , ZF_OUT_OPT ZFSerializableData *errorPos = zfnull
 *               ) {
 *           if(!zfsuperI(ZFSerializable)::serializableOnSerializeFromData(serializableData, errorHint, errorPos)) {return zffalse;}
 *
 *           // serialize your type from serializableData
 *           // recommended to use ZFSerializableUtilSerializeAttrFromData series
 *           return zftrue;
 *       }
 *       virtual zfbool serializableOnSerializeToData(
 *               ZF_IN_OUT ZFSerializableData &serializableData
 *               , ZF_OUT_OPT zfstring *errorHint = zfnull
 *               , ZF_IN_OPT ZFSerializable *refOwner = zfnull
 *               ) {
 *           if(!zfsuperI(ZFSerializable)::serializableOnSerializeToData(serializableData, errorHint, refOwner)) {return zffalse;}
 *
 *           // serialize your type to serializableData
 *           // recommended to use ZFSerializableUtilSerializeAttrFromData series
 *           return zftrue;
 *       }
 *   private:
 *       YourNotSerializableType data;
 *   };
 * @endcode
 * for detailed usage, please refer to #ZFSerializable
 */

