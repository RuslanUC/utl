import gc
from io import BytesIO
from typing import cast, Optional

import pytest

import pyutl


def test_parse() -> None:
    assert pyutl.def_pool

    InputGeoPointBase = pyutl.create_type("InputGeoPoint")
    assert pyutl.has_type("InputGeoPoint")

    cls = pyutl.parse_tl("inputGeoPoint#48222faf flags:# lat:double long:double accuracy_radius:flags.0?int = InputGeoPoint;", 177, pyutl.TLSection.TYPES)
    assert cls
    assert issubclass(cls, pyutl.TLObject)
    assert cls is not pyutl.TLObject

    assert pyutl.has_type("InputGeoPoint")
    assert not pyutl.has_type("InputGeoPointa")

    assert issubclass(pyutl.get_type("InputGeoPoint"), pyutl.TLType)
    assert pyutl.get_type("InputGeoPointa") is None
    assert pyutl.get_type("InputGeoPoint") is InputGeoPointBase

    assert pyutl.has_constructor(0x48222faf)
    assert not pyutl.has_constructor(0x48222fae)

    assert pyutl.get_constructor(0x48222faf) is cls


def test_create_object() -> None:
    cls = pyutl.parse_tl("inputGeoPoint#48222faf flags:# lat:double long:double accuracy_radius:flags.0?int = InputGeoPoint;", 177, pyutl.TLSection.TYPES)
    assert cls

    obj = cls(lat=123.456, long=456.123)
    assert obj.lat == 123.456
    assert obj.long == 456.123
    assert obj.accuracy_radius is None

    obj.long = 123.789
    obj.accuracy_radius = 111
    assert obj.long == 123.789
    assert obj.accuracy_radius == 111


def test_encode_object() -> None:
    cls = pyutl.parse_tl("inputGeoPoint#48222faf flags:# lat:double long:double accuracy_radius:flags.0?int = InputGeoPoint;", 177, pyutl.TLSection.TYPES)
    assert cls

    obj = cls(lat=42.24, long=24.42)
    assert obj.write() == bytes([0xaf, 0x2f, 0x22, 0x48, 0x0, 0x0, 0x0, 0x0, 0x1f, 0x85, 0xeb, 0x51, 0xb8, 0x1e, 0x45, 0x40, 0xec, 0x51, 0xb8, 0x1e, 0x85, 0x6b, 0x38, 0x40])

    obj.accuracy_radius = 456123
    assert obj.write() == bytes([0xaf, 0x2f, 0x22, 0x48, 0x01, 0x0, 0x0, 0x0, 0x1f, 0x85, 0xeb, 0x51, 0xb8, 0x1e, 0x45, 0x40, 0xec, 0x51, 0xb8, 0x1e, 0x85, 0x6b, 0x38, 0x40, 0xbb, 0xf5, 0x06, 0x00])


def test_decode_object() -> None:
    cls = pyutl.parse_tl("inputGeoPoint#48222faf flags:# lat:double long:double accuracy_radius:flags.0?int = InputGeoPoint;", 177, pyutl.TLSection.TYPES)
    assert cls

    bytes1 = bytes([0x0, 0x0, 0x0, 0x0, 0x1f, 0x85, 0xeb, 0x51, 0xb8, 0x1e, 0x45, 0x40, 0xec, 0x51, 0xb8, 0x1e, 0x85, 0x6b, 0x38, 0x40])
    obj = cls.deserialize_bytes(bytes1)
    assert obj.lat == 42.24
    assert obj.long == 24.42
    assert obj.accuracy_radius is None

    obj_ro = cls.deserialize_bytes(bytes1, True)
    assert obj_ro.lat == 42.24
    assert obj_ro.long == 24.42
    assert obj_ro.accuracy_radius is None

    bytes2 = bytes([0x01, 0x0, 0x0, 0x0, 0x1f, 0x85, 0xeb, 0x51, 0xb8, 0x1e, 0x45, 0x40, 0xec, 0x51, 0xb8, 0x1e, 0x85, 0x6b, 0x38, 0x40, 0xbb, 0xf5, 0x06, 0x00])
    obj = cls.deserialize_bytes(bytes2)
    assert obj.lat == 42.24
    assert obj.long == 24.42
    assert obj.accuracy_radius == 456123

    obj_ro = cls.deserialize_bytes(bytes2, True)
    assert obj_ro.lat == 42.24
    assert obj_ro.long == 24.42
    assert obj_ro.accuracy_radius == 456123

    bytes3 = bytes([0xaf, 0x2f, 0x22, 0x48, 0x0, 0x0, 0x0, 0x0, 0x1f, 0x85, 0xeb, 0x51, 0xb8, 0x1e, 0x45, 0x40, 0xec, 0x51, 0xb8, 0x1e, 0x85, 0x6b, 0x38, 0x40])
    obj = pyutl.TLObject.read_bytes(bytes3)
    assert obj.lat == 42.24
    assert obj.long == 24.42
    assert obj.accuracy_radius is None

    obj_ro = pyutl.TLObject.read_bytes(bytes3, True)
    assert obj_ro.lat == 42.24
    assert obj_ro.long == 24.42
    assert obj_ro.accuracy_radius is None

    bytes4 = bytes([0xaf, 0x2f, 0x22, 0x48, 0x01, 0x0, 0x0, 0x0, 0x1f, 0x85, 0xeb, 0x51, 0xb8, 0x1e, 0x45, 0x40, 0xec, 0x51, 0xb8, 0x1e, 0x85, 0x6b, 0x38, 0x40, 0xbb, 0xf5, 0x06, 0x00])
    obj = pyutl.TLObject.read_bytes(bytes4)
    assert obj.lat == 42.24
    assert obj.long == 24.42
    assert obj.accuracy_radius == 456123

    obj_ro = pyutl.TLObject.read_bytes(bytes4, True)
    assert obj_ro.lat == 42.24
    assert obj_ro.long == 24.42
    assert obj_ro.accuracy_radius == 456123


def test_nested_message() -> None:
    inputPeerUser = pyutl.parse_tl("inputPeerUser#dde8a54c user_id:long access_hash:long = InputPeer;", 177, pyutl.TLSection.TYPES)
    assert inputPeerUser

    inputUserFromMessage = pyutl.parse_tl("inputUserFromMessage#1da448e2 peer:InputPeer msg_id:int user_id:long = InputUser;", 177, pyutl.TLSection.TYPES)
    assert inputUserFromMessage

    obj = inputUserFromMessage(peer=inputPeerUser(user_id=123, access_hash=456), msg_id=789, user_id=123123)
    assert obj.msg_id == 789
    assert obj.user_id == 123123
    assert obj.peer.user_id == 123
    assert obj.peer.access_hash == 456

    serialized = b'\xe2H\xa4\x1dL\xa5\xe8\xdd{\x00\x00\x00\x00\x00\x00\x00\xc8\x01\x00\x00\x00\x00\x00\x00\x15\x03\x00\x00\xf3\xe0\x01\x00\x00\x00\x00\x00'
    assert obj.write() == serialized

    obj2 = inputUserFromMessage.read_bytes(serialized)
    assert obj2.msg_id == obj.msg_id
    assert obj2.user_id == obj.user_id
    assert obj2.peer.user_id == obj.peer.user_id
    assert obj2.peer.access_hash == obj.peer.access_hash

    obj2 = pyutl.TLObject.read_bytes(serialized)
    assert obj2.msg_id == obj.msg_id
    assert obj2.user_id == obj.user_id
    assert obj2.peer.user_id == obj.peer.user_id
    assert obj2.peer.access_hash == obj.peer.access_hash


def test_equals() -> None:
    inputPeerUser = pyutl.parse_tl("inputPeerUser#dde8a54c user_id:long access_hash:long = InputPeer;", 177, pyutl.TLSection.TYPES)
    assert inputPeerUser

    inputUserFromMessage = pyutl.parse_tl("inputUserFromMessage#1da448e2 peer:InputPeer msg_id:int user_id:long = InputUser;", 177, pyutl.TLSection.TYPES)
    assert inputUserFromMessage

    obj = inputUserFromMessage(peer=inputPeerUser(user_id=123, access_hash=456), msg_id=789, user_id=123123)
    assert obj.msg_id == 789
    assert obj.user_id == 123123
    assert obj.peer.user_id == 123
    assert obj.peer.access_hash == 456

    obj2 = pyutl.TLObject.read_bytes(obj.write())
    assert obj2.msg_id == obj.msg_id
    assert obj2.user_id == obj.user_id
    assert obj2.peer.user_id == obj.peer.user_id
    assert obj2.peer.access_hash == obj.peer.access_hash

    assert obj2 == obj
    assert obj2.peer == obj.peer
    assert obj2 != obj.peer
    assert obj2.peer != obj
    assert obj2 is not obj
    assert obj2.peer is not obj.peer
    assert obj2 is not obj.peer
    assert obj2.peer is not obj


def test_vector() -> None:
    photoSizeProgressive = pyutl.parse_tl("photoSizeProgressive#fa3efb95 type:string w:int h:int sizes:Vector<int> = PhotoSize;", 177, pyutl.TLSection.TYPES)
    assert photoSizeProgressive

    obj = photoSizeProgressive(type="test", w=123, h=456, sizes=[1, 2, 3, 4, 5])
    assert len(obj.sizes) == 5
    assert list(obj.sizes) == [1, 2, 3, 4, 5]
    assert obj.sizes[0] == 1
    assert obj.sizes[1] == 2
    assert obj.sizes[-1] == 5
    obj.sizes.append(6)
    obj.sizes[2] = 9
    assert len(obj.sizes) == 6
    assert list(obj.sizes) == [1, 2, 9, 4, 5, 6]
    assert obj.sizes[5] == 6
    assert obj.sizes[2] == 9

    serialized = b'\x95\xfb>\xfa\x04test\x00\x00\x00{\x00\x00\x00\xc8\x01\x00\x00\x15\xc4\xb5\x1c\x06\x00\x00\x00\x01\x00\x00\x00\x02\x00\x00\x00\t\x00\x00\x00\x04\x00\x00\x00\x05\x00\x00\x00\x06\x00\x00\x00'
    assert obj.write() == serialized

    bio = BytesIO(serialized[4:])
    obj2 = photoSizeProgressive.deserialize(bio)
    assert obj2.type == obj.type
    assert obj2.w == obj.w
    assert obj2.h == obj.h
    assert len(obj2.sizes) == 6
    assert list(obj2.sizes) == [1, 2, 9, 4, 5, 6]
    assert obj2.sizes[0] == obj.sizes[0]
    assert obj2.sizes[4] == obj.sizes[4]
    assert obj2.sizes == obj.sizes
    assert obj2.sizes is not obj.sizes
    assert bio.tell() == len(bio.getvalue())
    assert bio.read() == b""


def test_vector_nested() -> None:
    nested = pyutl.parse_tl("testNestedVector#00000024 xs:Vector<Vector<int>> = TestNestedVector;", 177, pyutl.TLSection.TYPES)
    assert nested

    obj_nested = nested(xs=[[1, 2, 3], [4, 5]])
    assert len(obj_nested.xs) == 2
    assert list(obj_nested.xs[0]) == [1, 2, 3]
    assert list(obj_nested.xs[1]) == [4, 5]
    assert obj_nested.xs[0][0] == 1
    assert obj_nested.xs[1][1] == 5

    obj_nested.xs.append([6, 7])
    assert len(obj_nested.xs) == 3
    assert isinstance(obj_nested.xs[2], type(obj_nested.xs))
    assert obj_nested.xs[2] is obj_nested.xs[2]
    assert len(obj_nested.xs[2]) == 2
    assert list(obj_nested.xs[2]) == [6, 7]
    assert obj_nested.xs[2][1] == 7

    obj_nested2 = nested.deserialize_bytes(obj_nested.write()[4:])
    assert len(obj_nested2.xs) == 3


def test_creation_from_python_type_annotated_class() -> None:
    idk = pyutl.parse_tl("idk#123456 qwe:string = IdkBase;", 177, pyutl.TLSection.TYPES)

    SomethingBase = pyutl.create_type("SomethingBase")
    IdkBase = pyutl.get_type("IdkBase")

    # TL type inside AnnotatedTLObject[...] may be string
    class Something(pyutl.AnnotatedTLObject[SomethingBase]):
        __tl_id__ = 0x12345678
        __layer__ = 177
        __section__ = pyutl.TLSection.TYPES  # Optional, pyutl.TLSection.TYPES by default
        # Optional, may be tl definition to skip annotations parsing,
        # if None - then after parsing it will be set to generated tl definition
        __tl__ = None

        some_int: int = pyutl.TLInt()
        some_long: int = pyutl.TLLong()
        some_int128: int = pyutl.TLInt128()
        some_int256: int = pyutl.TLInt256()
        some_double: float = pyutl.TLFloat()
        some_string: str = pyutl.TLString()
        some_bytes: bytes = pyutl.TLBytes()
        some_bool: bool = pyutl.TLBool()
        some_object: IdkBase = pyutl.TLObj("IdkBase")
        some_primitive_vector: list[pyutl.TLInt] = pyutl.TLVec(pyutl.TLInt())
        some_object_vector: list[IdkBase] = pyutl.TLVec(pyutl.TLObj("IdkBase"))

        flags: int = pyutl.TLFlags()
        some_optional_int: Optional[int] = pyutl.TLOpt(pyutl.TLInt(), 1)
        some_optional_long: Optional[int] = pyutl.TLOpt(pyutl.TLLong(), 2)
        some_optional_int128: Optional[int] = pyutl.TLOpt(pyutl.TLInt128(), 3)
        some_optional_int256: Optional[int] = pyutl.TLOpt(pyutl.TLInt256(), 4)
        some_optional_double: Optional[float] = pyutl.TLOpt(pyutl.TLFloat(), 5)
        some_optional_string: Optional[str] = pyutl.TLOpt(pyutl.TLString(), 6)
        some_optional_bytes: Optional[bytes] = pyutl.TLOpt(pyutl.TLBytes(), 7)
        some_optional_object: Optional[IdkBase] = pyutl.TLOpt(pyutl.TLObj("IdkBase"), 8)
        some_optional_primitive_vector: Optional[list[int]] = pyutl.TLOpt(pyutl.TLVec(pyutl.TLInt()), 9)
        some_optional_object_vector: Optional[list[IdkBase]] = pyutl.TLOpt(pyutl.TLVec(pyutl.TLObj("IdkBase")), 10)
        some_optional_bool: Optional[bool] = pyutl.TLOpt(pyutl.TLBool(), 11)
        some_optional_true: Optional[bool] = pyutl.TLOpt(pyutl.TLTrue(), 12)

        flags2: int = pyutl.TLFlags()
        some_another_optional_int: Optional[int] = pyutl.TLOpt(pyutl.TLInt(), 1)
        some_another_optional_long: Optional[int] = pyutl.TLOpt(pyutl.TLLong(), 2)
        some_another_optional_int128: Optional[int] = pyutl.TLOpt(pyutl.TLInt128(), 3)
        some_another_optional_int256: Optional[int] = pyutl.TLOpt(pyutl.TLInt256(), 4)
        some_another_optional_double: Optional[float] = pyutl.TLOpt(pyutl.TLFloat(), 5)
        some_another_optional_string: Optional[str] = pyutl.TLOpt(pyutl.TLString(), 6)
        some_another_optional_bytes: Optional[bytes] = pyutl.TLOpt(pyutl.TLBytes(), 7)
        some_another_optional_object: Optional[IdkBase] = pyutl.TLOpt(pyutl.TLObj("IdkBase"), 8)
        some_another_optional_primitive_vector: Optional[list[int]] = pyutl.TLOpt(pyutl.TLVec(pyutl.TLInt()), 9)
        some_another_optional_object_vector: Optional[list[IdkBase]] = pyutl.TLOpt(pyutl.TLVec(pyutl.TLObj("IdkBase")), 10)
        some_another_optional_bool: Optional[bool] = pyutl.TLOpt(pyutl.TLBool(), 11)
        some_another_optional_true: Optional[bool] = pyutl.TLOpt(pyutl.TLTrue(), 12)

    assert issubclass(Something, pyutl.TLObject)
    assert Something.__tl__ == "Something#12345678 some_int:int some_long:long some_int128:int128 some_int256:int256 some_double:double some_string:string some_bytes:bytes some_bool:Bool some_object:IdkBase some_primitive_vector:vector<int> some_object_vector:vector<IdkBase> flags:# some_optional_int:flags.1?int some_optional_long:flags.2?long some_optional_int128:flags.3?int128 some_optional_int256:flags.4?int256 some_optional_double:flags.5?double some_optional_string:flags.6?string some_optional_bytes:flags.7?bytes some_optional_object:flags.8?IdkBase some_optional_primitive_vector:flags.9?vector<int> some_optional_object_vector:flags.10?vector<IdkBase> some_optional_bool:flags.11?Bool some_optional_true:flags.12?true flags2:# some_another_optional_int:flags2.1?int some_another_optional_long:flags2.2?long some_another_optional_int128:flags2.3?int128 some_another_optional_int256:flags2.4?int256 some_another_optional_double:flags2.5?double some_another_optional_string:flags2.6?string some_another_optional_bytes:flags2.7?bytes some_another_optional_object:flags2.8?IdkBase some_another_optional_primitive_vector:flags2.9?vector<int> some_another_optional_object_vector:flags2.10?vector<IdkBase> some_another_optional_bool:flags2.11?Bool some_another_optional_true:flags2.12?true = SomethingBase;"

    obj = Something(
        some_int=123,
        some_long=456,
        some_int128=789,
        some_int256=111,
        some_double=12.23,
        some_string="test some string",
        some_bytes=b"test some bytes",
        some_bool=False,
        some_object=idk(qwe="qwe1"),
        some_primitive_vector=[1, 2, 3, 4, 5],
        some_object_vector=[idk(qwe="qwe1l"), idk(qwe="qwe2l"), idk(qwe="qwe3l"), idk(qwe="qwe4l")],
        some_optional_int=222,
        some_optional_long=None,
        some_optional_int128=333,
        some_optional_int256=None,
        some_optional_double=44.4,
        some_optional_string=None,
        some_optional_bytes=b"some optional bytes",
        some_optional_object=None,
        some_optional_primitive_vector=[6, 7, 8, 9, 10],
        some_optional_object_vector=None,
        some_optional_bool=True,
        some_optional_true=False,
        some_another_optional_int=None,
        some_another_optional_long=555,
        some_another_optional_int128=None,
        some_another_optional_int256=666,
        some_another_optional_double=None,
        some_another_optional_string="some optional string",
        some_another_optional_bytes=None,
        some_another_optional_object=idk(qwe="qwe1o"),
        some_another_optional_primitive_vector=None,
        some_another_optional_object_vector=[idk(qwe="qwe1lo"), idk(qwe="qwe2lo"), idk(qwe="qwe3lo"), idk(qwe="qwe4lo")],
        some_another_optional_bool=None,
        some_another_optional_true=True,
    )

    def _check_obj(obj_: Something) -> None:
        assert obj_.some_int == 123
        assert obj_.some_long == 456
        assert obj_.some_int128 == 789
        assert obj_.some_int256 == 111
        assert obj_.some_double == 12.23
        assert obj_.some_string == "test some string"
        assert obj_.some_bytes == b"test some bytes"
        assert obj_.some_bool is False
        assert obj_.some_object == idk(qwe="qwe1")
        assert obj_.some_primitive_vector[0] == 1
        assert obj_.some_primitive_vector[1] == 2
        assert obj_.some_primitive_vector[2] == 3
        assert obj_.some_primitive_vector[3] == 4
        assert obj_.some_primitive_vector[4] == 5
        assert obj_.some_object_vector[0] == idk(qwe="qwe1l")
        assert obj_.some_object_vector[1] == idk(qwe="qwe2l")
        assert obj_.some_object_vector[2] == idk(qwe="qwe3l")
        assert obj_.some_object_vector[3] == idk(qwe="qwe4l")
        assert obj_.some_optional_int == 222
        assert obj_.some_optional_long is None
        assert obj_.some_optional_int128 == 333
        assert obj_.some_optional_int256 is None
        assert obj_.some_optional_double == 44.4
        assert obj_.some_optional_string is None
        assert obj_.some_optional_bytes == b"some optional bytes"
        assert obj_.some_optional_object is None
        assert obj_.some_optional_primitive_vector[0] == 6
        assert obj_.some_optional_primitive_vector[1] == 7
        assert obj_.some_optional_primitive_vector[2] == 8
        assert obj_.some_optional_primitive_vector[3] == 9
        assert obj_.some_optional_primitive_vector[4] == 10
        assert obj_.some_optional_object_vector is None
        assert obj_.some_optional_bool is True
        assert obj_.some_optional_true is False
        assert obj_.some_another_optional_int is None
        assert obj_.some_another_optional_long == 555
        assert obj_.some_another_optional_int128 is None
        assert obj_.some_another_optional_int256 == 666
        assert obj_.some_another_optional_double is None
        assert obj_.some_another_optional_string == "some optional string"
        assert obj_.some_another_optional_bytes is None
        assert obj_.some_another_optional_object == idk(qwe="qwe1o")
        assert obj_.some_another_optional_primitive_vector is None
        assert obj_.some_another_optional_object_vector[0] == idk(qwe="qwe1lo")
        assert obj_.some_another_optional_object_vector[1] == idk(qwe="qwe2lo")
        assert obj_.some_another_optional_object_vector[2] == idk(qwe="qwe3lo")
        assert obj_.some_another_optional_object_vector[3] == idk(qwe="qwe4lo")
        assert obj_.some_another_optional_bool is None
        assert obj_.some_another_optional_true is True

    _check_obj(obj)

    obj2 = cast(Something, pyutl.TLObject.read_bytes(obj.write()))
    _check_obj(obj2)
    assert obj2 == obj

    obj3 = Something.deserialize_bytes(obj.write()[4:])
    _check_obj(obj3)
    assert obj3 == obj


def test_long_string() -> None:
    cls = pyutl.parse_tl("testLongString#00000001 some_string:string = TestLongString;", 177, pyutl.TLSection.TYPES)
    assert cls

    obj = cls(some_string="a" * (1024 * 1024 - 1))
    obj2 = pyutl.TLObject.read_bytes(obj.write())
    assert obj == obj2

    obj = cls(some_string="a" * 1024 * 1024)
    obj2 = pyutl.TLObject.read_bytes(obj.write())
    assert obj == obj2

    with pytest.raises(ValueError):
        cls(some_string="a" * (1024 * 1024 + 1))


def test_read_deserialize() -> None:
    inputPeerUser = pyutl.parse_tl("inputPeerUser#dde8a54c user_id:long access_hash:long = InputPeer;", 177, pyutl.TLSection.TYPES)
    assert inputPeerUser

    inputPeerUser2 = pyutl.parse_tl("inputPeerUser#dde8a54d user_id:long access_hash:long = InputPeer;", 177, pyutl.TLSection.TYPES)
    assert inputPeerUser2

    obj = inputPeerUser(user_id=123, access_hash=456)

    serialized = obj.write()
    obj2 = inputPeerUser.read(BytesIO(serialized))
    assert obj2 == obj

    obj3 = inputPeerUser.read_bytes(serialized)
    assert obj3 == obj

    obj4 = inputPeerUser.deserialize(BytesIO(serialized[4:]))
    assert obj4 == obj

    obj5 = inputPeerUser.deserialize_bytes(serialized[4:])
    assert obj5 == obj

    with pytest.raises(ValueError, match="Invalid object id"):
        inputPeerUser2.read(BytesIO(serialized))

    with pytest.raises(ValueError, match="Invalid object id"):
        inputPeerUser2.read_bytes(serialized)

    other_obj1 = inputPeerUser2.deserialize(BytesIO(serialized[4:]))
    assert other_obj1.user_id == obj.user_id
    assert other_obj1.access_hash == obj.access_hash

    other_obj2 = inputPeerUser2.deserialize_bytes(serialized[4:])
    assert other_obj2.user_id == obj.user_id
    assert other_obj2.access_hash == obj.access_hash


def test_empty_constructor_with_required_fields() -> None:
    cls = pyutl.parse_tl("testIdk#00000002 some_string:string = TestIdk;", 177, pyutl.TLSection.TYPES)
    assert cls

    with pytest.raises(TypeError):
        cls()


def test_read_multiple_objects_from_bytesio() -> None:
    inputPeerUser = pyutl.parse_tl("inputPeerUser#dde8a54c user_id:long access_hash:long = InputPeer;", 177, pyutl.TLSection.TYPES)
    assert inputPeerUser

    inputUserFromMessage = pyutl.parse_tl("inputUserFromMessage#1da448e2 peer:InputPeer msg_id:int user_id:long = InputUser;", 177, pyutl.TLSection.TYPES)
    assert inputUserFromMessage

    obj = inputUserFromMessage(peer=inputPeerUser(user_id=123, access_hash=456), msg_id=789, user_id=123123)

    buf = BytesIO(obj.peer.write() + obj.write())
    read_obj1 = pyutl.TLObject.read(buf)
    read_obj2 = pyutl.TLObject.read(buf)

    assert read_obj1 == obj.peer
    assert read_obj2 == obj


def test_read_empty_buffer() -> None:
    cls = pyutl.parse_tl("testIdk#00000002 some_string:string = TestIdk;", 177, pyutl.TLSection.TYPES)
    assert cls

    with pytest.raises(ValueError, match="EOF"):
        cls.read_bytes(b"")
    with pytest.raises(ValueError, match="EOF"):
        cls.read(BytesIO())


def test_readonly_vector_element_access() -> None:
    inputPeerUser = pyutl.parse_tl("inputPeerUser#dde8a54c user_id:long access_hash:long = InputPeer;", 177, pyutl.TLSection.TYPES)
    assert inputPeerUser

    container = pyutl.parse_tl("testReadonlyVec#0000f001 peers:Vector<InputPeer> = TestReadonlyVec;", 177, pyutl.TLSection.TYPES)
    assert container

    obj = container(peers=[inputPeerUser(user_id=1, access_hash=2), inputPeerUser(user_id=3, access_hash=4)])
    ro = pyutl.TLObject.read_bytes(obj.write(), read_only=True)
    assert ro is not None

    peers = ro.peers
    assert peers is not None
    assert peers[0] is not None
    assert peers[1] is not None
    assert peers[0].user_id == 1
    assert peers[0].access_hash == 2
    assert peers[1].user_id == 3
    assert peers[1].access_hash == 4
    assert ro.peers is peers
    assert peers[0] is peers[0]

    nested_cls = pyutl.parse_tl("testReadonlyNestedVec#0000f002 xs:Vector<Vector<int>> = TestReadonlyNestedVec;", 177, pyutl.TLSection.TYPES)
    assert nested_cls

    nested = nested_cls(xs=[[1, 2, 3], [4, 5]])
    ro_nested = pyutl.TLObject.read_bytes(nested.write(), read_only=True)
    assert ro_nested is not None

    inner = ro_nested.xs[0]
    assert inner is not None
    assert inner[0] == 1
    assert inner[1] == 2
    assert inner[2] == 3
    assert ro_nested.xs[1][0] == 4
    assert ro_nested.xs[0] is inner


def test_vector_negative_length() -> None:
    cls = pyutl.parse_tl("testVector#00000003 values:Vector<int> = TestVector;", 177, pyutl.TLSection.TYPES)
    assert cls

    with pytest.raises(ValueError):
        cls.deserialize_bytes(b'\x15\xc4\xb5\x1c\xff\xff\xff\xff')

    with pytest.raises(ValueError):
        cls.deserialize_bytes(b'\x15\xc4\xb5\x1c\x02\x00\x00\x00\x01\x00\x00\x00')


@pytest.mark.parametrize("read_only", [False, True])
def test_failed_read_releases_bytesio_buffer(read_only: bool) -> None:
    cls = pyutl.parse_tl("inputPeerUser#dde8a54c user_id:long access_hash:long = InputPeer;", 177, pyutl.TLSection.TYPES)
    assert cls

    serialized = cls(user_id=123, access_hash=456).write()
    bio = BytesIO(serialized[:10])

    with pytest.raises((ValueError, TypeError)):
        cls.read(bio)

    # A leaked memoryview would keep the BytesIO buffer exported and make any resize fail with BufferError.
    bio.write(b"x" * 4096)


def test_integer_fields_regular() -> None:
    cls = pyutl.parse_tl("testNumbers#00000005 i:int l:long i128:int128 i256:int256 = TestNumbers;", 177, pyutl.TLSection.TYPES)
    assert cls

    int64_max = 2**63 - 1
    int64_min = -(2**63)
    int128_max = 2**127 - 1
    int128_min = -(2**127)
    int256_max = 2**255 - 1
    int256_min = -(2**255)

    obj = cls(i=123, l=(1 << 40) + 123, i128=(1 << 100) + 123, i256=(1 << 200) + 123)
    assert obj.i == 123
    assert obj.l == (1 << 40) + 123
    assert obj.i128 == (1 << 100) + 123
    assert obj.i256 == (1 << 200) + 123

    obj2 = cast("pyutl.TLObject", pyutl.TLObject.read_bytes(obj.write()))
    assert obj2.l == obj.l
    assert obj2.i128 == obj.i128
    assert obj2.i256 == obj.i256

    obj.l = int64_max
    assert obj.l == int64_max
    obj.l = int64_min
    assert obj.l == int64_min
    obj.i128 = int128_max
    assert obj.i128 == int128_max
    obj.i128 = int128_min
    assert obj.i128 == int128_min
    obj.i256 = int256_max
    assert obj.i256 == int256_max
    obj.i256 = int256_min
    assert obj.i256 == int256_min


def test_integer_field_out_of_range() -> None:
    cls = pyutl.parse_tl("testNumbers#00000005 i:int l:long i128:int128 i256:int256 = TestNumbers;", 177, pyutl.TLSection.TYPES)
    assert cls

    obj = cls(i=123, l=(1 << 40) + 123, i128=(1 << 100) + 123, i256=(1 << 200) + 123)

    obj.i = 5
    with pytest.raises(TypeError):
        obj.i = 2**31
    with pytest.raises(TypeError):
        obj.i = -(2**31) - 1
    assert obj.i == 5

    obj.l = 6
    with pytest.raises(OverflowError):
        obj.l = 2**63
    with pytest.raises(OverflowError):
        obj.l = -(2**63) - 1
    assert obj.l == 6

    obj.i128 = 7
    with pytest.raises(OverflowError):
        obj.i128 = 2**127
    with pytest.raises(OverflowError):
        obj.i128 = -(2**127) - 1
    assert obj.i128 == 7

    obj.i256 = 8
    with pytest.raises(OverflowError):
        obj.i256 = 2**255
    with pytest.raises(OverflowError):
        obj.i256 = -(2**255) - 1
    assert obj.i256 == 8


def test_integer_vector_regular() -> None:
    cls = pyutl.parse_tl(
        "testNumberVectors#00000004 ints:Vector<int> longs:Vector<long> i128s:Vector<int128> i256s:Vector<int256> = TestNumberVectors;",
        177,
        pyutl.TLSection.TYPES,
    )
    assert cls

    obj = cls(ints=[1], longs=[(1 << 40) + 1], i128s=[(1 << 100) + 1], i256s=[(1 << 200) + 1])
    assert obj.longs[0] == (1 << 40) + 1
    assert obj.i128s[0] == (1 << 100) + 1
    assert obj.i256s[0] == (1 << 200) + 1

    obj.longs.append(2**50)
    assert obj.longs[-1] == 2**50
    obj.longs[0] = 2**60
    assert obj.longs[0] == 2**60

    int64_max = 2**63 - 1
    int64_min = -(2**63)
    obj.longs.append(int64_max)
    assert obj.longs[-1] == int64_max
    obj.longs.append(int64_min)
    assert obj.longs[-1] == int64_min

    ro = pyutl.TLObject.read_bytes(obj.write(), read_only=True)
    assert ro.longs[-2] == int64_max
    assert ro.longs[-1] == int64_min


def test_integer_vector_out_of_range() -> None:
    cls = pyutl.parse_tl(
        "testNumberVectors#00000004 ints:Vector<int> longs:Vector<long> i128s:Vector<int128> i256s:Vector<int256> = TestNumberVectors;",
        177,
        pyutl.TLSection.TYPES,
    )
    assert cls

    obj = cls(ints=[1], longs=[(1 << 40) + 1], i128s=[(1 << 100) + 1], i256s=[(1 << 200) + 1])

    with pytest.raises(TypeError):
        obj.ints.append(2**31)
    with pytest.raises(OverflowError):
        obj.longs.append(2**63)
    with pytest.raises(OverflowError):
        obj.i128s.append(2**127)
    with pytest.raises(OverflowError):
        obj.i256s.append(2**255)

    assert obj.ints[0] == 1
    assert obj.longs[0] == (1 << 40) + 1
    assert len(obj.ints) == 1
    assert len(obj.longs) == 1
    assert len(obj.i128s) == 1
    assert len(obj.i256s) == 1


def test_set_unknown_attribute_raises_attribute_error() -> None:
    cls = pyutl.parse_tl("inputGeoPoint#48222faf flags:# lat:double long:double = InputGeoPoint;", 177, pyutl.TLSection.TYPES)
    assert cls

    obj = cls(lat=1.0, long=2.0)

    with pytest.raises(AttributeError):
        obj.unknown_field = 123

    obj.lat = 3.0
    assert obj.lat == 3.0


def test_dynamic_type_name_lifetime() -> None:
    cls = pyutl.parse_tl("testTypeNameLifetime#00000013 some_string:string = TestTypeNameLifetime;", 177, pyutl.TLSection.TYPES)
    assert cls

    obj = cls(some_string="x")

    with pytest.raises(AttributeError, match=r"_pyutl\.testTypeNameLifetime"):
        obj.nonexistent_attribute

    assert cls.__name__ == "testTypeNameLifetime"
    assert cls.__module__ == "_pyutl"


def test_integer_fields_readonly() -> None:
    cls = pyutl.parse_tl("testNumbers#00000005 i:int l:long i128:int128 i256:int256 = TestNumbers;", 177, pyutl.TLSection.TYPES)
    assert cls

    int128_min = -(2**127)
    int256_max = 2**255 - 1

    obj = cls(i=-1, l=-(1 << 40), i128=int128_min, i256=int256_max)
    ro = pyutl.TLObject.read_bytes(obj.write(), read_only=True)
    assert ro is not None
    assert ro.i == -1
    assert ro.l == -(1 << 40)
    assert ro.i128 == int128_min
    assert ro.i256 == int256_max


def test_integer_vector_readonly() -> None:
    cls = pyutl.parse_tl(
        "testNumberVectors#00000004 ints:Vector<int> longs:Vector<long> i128s:Vector<int128> i256s:Vector<int256> = TestNumberVectors;",
        177,
        pyutl.TLSection.TYPES,
    )
    assert cls

    int128_max = 2**127 - 1
    int256_min = -(2**255)

    obj = cls(ints=[1], longs=[(1 << 40) + 1], i128s=[int128_max], i256s=[int256_min])
    ro = pyutl.TLObject.read_bytes(obj.write(), read_only=True)
    assert ro is not None
    assert ro.ints[0] == 1
    assert ro.longs[0] == (1 << 40) + 1
    assert ro.i128s[0] == int128_max
    assert ro.i256s[0] == int256_min


def test_bool_vector_append_grows_out_refs() -> None:
    cls = pyutl.parse_tl("boolvec#00000031 v:Vector<Bool> = BoolVec;", 177, pyutl.TLSection.TYPES)
    assert cls

    obj = cls(v=[])
    vec = obj.v
    for i in range(300):
        vec.append(i % 2 == 0)
    assert len(vec) == 300
    values = [vec[i] for i in range(300)]
    assert all(isinstance(value, bool) for value in values)
    assert all(vec[i] is values[i] for i in range(300))

    obj2 = cls(v=[])
    for _ in range(300):
        obj2.v.append(True)
    assert len(obj2.v) == 300
    del obj2
    gc.collect()


def test_vector_index_bounds() -> None:
    cls = pyutl.parse_tl("testVector#00000003 values:Vector<int> = TestVector;", 177, pyutl.TLSection.TYPES)
    assert cls

    obj = cls(values=[1, 2, 3])
    vec = obj.values

    assert vec[0] == 1
    assert vec[2] == 3
    assert vec[-1] == 3
    assert vec[-3] == 1

    for index in (3, 4):
        with pytest.raises(IndexError):
            vec[index]

    for index in (-4, -5):
        with pytest.raises(IndexError):
            vec[index]

    vec[-1] = 30
    assert list(vec) == [1, 2, 30]
    with pytest.raises(IndexError):
        vec[-4] = 0
    with pytest.raises(IndexError):
        vec[3] = 0
    assert list(vec) == [1, 2, 30]

    del vec[-1]
    assert list(vec) == [1, 2]
    with pytest.raises(IndexError):
        del vec[-3]
    with pytest.raises(IndexError):
        del vec[2]
    assert list(vec) == [1, 2]

    empty = cls(values=[]).values
    with pytest.raises(IndexError):
        empty[-1]
    with pytest.raises(IndexError):
        empty[0]

    ro = pyutl.TLObject.read_bytes(cls(values=[1, 2, 3]).write(), read_only=True)
    assert ro is not None
    ro_vec = ro.values
    assert ro_vec[-1] == 3
    assert ro_vec[-3] == 1
    for index in (-4, 3):
        with pytest.raises(IndexError):
            ro_vec[index]


def test_repr_object_with_absent_optional_field() -> None:
    cls = pyutl.parse_tl("inputGeoPoint#48222faf flags:# lat:double long:double accuracy_radius:flags.0?int = InputGeoPoint;", 177, pyutl.TLSection.TYPES)
    assert cls

    obj = cls(lat=1.5, long=2.5)
    expected = "inputGeoPoint(flags=None, lat=1.5, long=2.5, accuracy_radius=None)"
    assert repr(obj) == expected

    assert obj.lat == 1.5
    assert obj.long == 2.5
    assert obj.accuracy_radius is None

    obj_ro = cls.deserialize_bytes(obj.write()[4:], True)
    assert repr(obj_ro) == expected

    del obj, obj_ro
    gc.collect()


def test_repr_vector() -> None:
    photoSizeProgressive = pyutl.parse_tl("photoSizeProgressive#fa3efb95 type:string w:int h:int sizes:Vector<int> = PhotoSize;", 177, pyutl.TLSection.TYPES)
    assert photoSizeProgressive

    obj = photoSizeProgressive(type="test", w=1, h=2, sizes=[1, 2, 3])
    assert repr(obj) == "photoSizeProgressive(type='test', w=1, h=2, sizes=[1, 2, 3])"

    for _ in range(100):
        assert repr(obj.sizes) == "[1, 2, 3]"


def test_nested_vector_ownership() -> None:
    nestedVecThing = pyutl.parse_tl("nestedVecThing#0b000061 x:int = NestedVecThing;", 177, pyutl.TLSection.TYPES)
    assert nestedVecThing
    nestedVecHolder = pyutl.parse_tl("nestedVecHolder#0b000062 things:vector<vector<NestedVecThing>> = NestedVecHolder;", 177, pyutl.TLSection.TYPES)
    assert nestedVecHolder
    nestedVecIntHolder = pyutl.parse_tl("nestedVecIntHolder#0b000063 things:vector<vector<int>> = NestedVecIntHolder;", 177, pyutl.TLSection.TYPES)
    assert nestedVecIntHolder

    obj = nestedVecHolder(things=[[nestedVecThing(x=1), nestedVecThing(x=2)], [nestedVecThing(x=3)]])
    assert repr(obj) == "nestedVecHolder(things=[[nestedVecThing(x=1), nestedVecThing(x=2)], [nestedVecThing(x=3)]])"
    assert repr(obj.things) == "[[nestedVecThing(x=1), nestedVecThing(x=2)], [nestedVecThing(x=3)]]"
    assert obj.things[0][1].x == 2

    serialized = obj.write()
    assert nestedVecHolder.read_bytes(serialized) == obj

    obj_int = nestedVecIntHolder(things=[[1, 2], [3], []])
    assert repr(obj_int) == "nestedVecIntHolder(things=[[1, 2], [3], []])"
    assert nestedVecIntHolder.read_bytes(obj_int.write()) == obj_int


@pytest.mark.skipif(not pyutl.UTF_CHECKING_ENABLED, reason="utf8 checking was not enabled")
@pytest.mark.parametrize("readonly", [True, False])
def test_utf8_checking_in_deserialization(readonly: bool) -> None:
    bytesObj = pyutl.parse_tl("bytesObj#e5df0ac data:bytes = SomeObj;", 177, pyutl.TLSection.TYPES)
    stringObj = pyutl.parse_tl("stringObj#16111d49 date:string = SomeObj;", 177, pyutl.TLSection.TYPES)

    bytes_obj = bytesObj(data=b"\xf0\x90\x8c\xbc\xc3\x28\xa0\xa1\xf0\x28\x8c\xbc")
    serialized = bytes_obj.write()[4:]

    with pytest.raises(UnicodeDecodeError):
        bytes_obj.data.decode("utf8")

    assert bytesObj.deserialize_bytes(serialized, readonly).data == bytes_obj.data

    with pytest.raises(ValueError, match="Failed to read" if readonly else "Invalid utf8"):
        stringObj.deserialize_bytes(serialized, readonly)


def test_equals_early_out() -> None:
    eqPoint = pyutl.parse_tl(
        "eqPoint#00000077 flags:# lat:double long:double accuracy_radius:flags.0?int "
        "name:string tags:Vector<int> = EqPoint;",
        177,
        pyutl.TLSection.TYPES,
    )
    assert eqPoint

    a = eqPoint(lat=1.5, long=2.5, name="hello", tags=[1, 2, 3])
    b = eqPoint(lat=1.5, long=2.5, name="hello", tags=[1, 2, 3])
    assert a == b
    assert not (a != b)

    assert a != eqPoint(lat=1.6, long=2.5, name="hello", tags=[1, 2, 3])
    assert a != eqPoint(lat=1.5, long=2.5, name="hellp", tags=[1, 2, 3])
    assert a != eqPoint(lat=1.5, long=2.5, name="hello", tags=[1, 2, 4])
    assert a != eqPoint(lat=1.5, long=2.5, name="hello", tags=[1, 2])
    assert a != eqPoint(lat=1.5, long=2.5, name="hello", tags=[1, 2, 3], accuracy_radius=7)

    p1 = eqPoint(lat=1.5, long=2.5, name="hello", tags=[1, 2, 3], accuracy_radius=7)
    p2 = eqPoint(lat=1.5, long=2.5, name="hello", tags=[1, 2, 3], accuracy_radius=7)
    assert p1 == p2


def test_vector_remove() -> None:
    photoSizeProgressive = pyutl.parse_tl("photoSizeProgressive#fa3efb95 type:string w:int h:int sizes:Vector<int> = PhotoSize;", 177, pyutl.TLSection.TYPES)
    obj = photoSizeProgressive(type="test", w=1, h=2, sizes=[1, 2, 3, 4, 5])

    del obj.sizes[1]
    assert obj.sizes[0] == 1
    assert obj.sizes[1] == 3
    assert obj.sizes[2] == 4
    assert obj.sizes[3] == 5
    with pytest.raises(IndexError):
        obj.sizes[4]

    del obj.sizes[-1]
    assert obj.sizes[0] == 1
    assert obj.sizes[1] == 3
    assert obj.sizes[2] == 4
    with pytest.raises(IndexError):
        obj.sizes[3]

    obj.sizes.append(9)
    assert obj.sizes[3] == 9

    TestStrVec = pyutl.parse_tl("testStrVec#994234aa items:Vector<string> = TestStrVec;", 177, pyutl.TLSection.TYPES)
    sv = TestStrVec(items=["a", "b", "c", "d"])
    del sv.items[1]
    assert sv.items[0] == "a"
    assert sv.items[1] == "c"
    assert sv.items[2] == "d"
    with pytest.raises(IndexError):
        sv.items[3]

    sv.items.append("e")
    assert sv.items[0] == "a"
    assert sv.items[1] == "c"
    assert sv.items[2] == "d"
    assert sv.items[3] == "e"
