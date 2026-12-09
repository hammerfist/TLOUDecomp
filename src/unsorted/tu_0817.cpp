// tu_0817.cpp
//
// TU 817, 3 functions (0x007dbf90 .. 0x007dbfb5).  No source path in the image.
// A polymorphic object with no fields of its own (vtable 0x14e1468): constructor, empty
// destructor, deleting destructor.  Constructed by 0x32dc0, 0x33590 and 0x33770.

void operator delete(void* p) noexcept;

class Unk_Tu817Obj
{
public:
    Unk_Tu817Obj();
    virtual ~Unk_Tu817Obj();
};

// @func 0x007dbf90
// Out-of-line constructor: stores the vtable pointer only.
Unk_Tu817Obj::Unk_Tu817Obj()
{
}

// @func 0x007dbfa0
// @func 0x007dbfb0 sym=_ZN12Unk_Tu817ObjD0Ev
Unk_Tu817Obj::~Unk_Tu817Obj()
{
}
