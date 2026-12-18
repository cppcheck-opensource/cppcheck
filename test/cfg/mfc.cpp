
// Test library configuration for mfc.cfg

#include <afxwin.h>


class MyClass1 : public CObject {
    DECLARE_DYNAMIC(MyClass1)
public:
    MyClass1() {}
};
IMPLEMENT_DYNAMIC(MyClass1, CObject)

class MyClass2 : public CObject {
    DECLARE_DYNCREATE(MyClass2)
public:
    MyClass2() {}
};
IMPLEMENT_DYNCREATE(MyClass2, CObject)

class MyClass3 : public CObject {
    DECLARE_SERIAL(MyClass3)
public:
    MyClass3() {}
};
IMPLEMENT_SERIAL(MyClass3, CObject, 42)

class MyOleObject : public CCmdTarget {
public:
    unsigned long m_refCount = 0;

    DECLARE_INTERFACE_MAP()
    BEGIN_INTERFACE_PART(MyInterface, IUnknown)
    INIT_INTERFACE_PART(MyOleObject, MyInterface)
    END_INTERFACE_PART(MyInterface)
};

BEGIN_INTERFACE_MAP(MyOleObject, CCmdTarget)
INTERFACE_PART(MyOleObject, IID_IUnknown, MyInterface)
END_INTERFACE_MAP()

unsigned long __stdcall MyOleObject::XMyInterface::AddRef()
{
    METHOD_PROLOGUE(MyOleObject, MyInterface)
    return ++pThis->m_refCount;
}

unsigned long __stdcall MyOleObject::XMyInterface::Release()
{
    METHOD_PROLOGUE_EX(MyOleObject, MyInterface)
    return --pThis->m_refCount;
}

long __stdcall MyOleObject::XMyInterface::QueryInterface(REFIID iid, LPVOID* ppvObj)
{
    METHOD_PROLOGUE_EX_(MyOleObject, MyInterface)
    (void)iid;
    void* p;
    // cppcheck-suppress uninitvar
    *ppvObj = p;
    pThis->m_xMyInterface.AddRef();
    return 0;
}

class MyOleObject2 : public CCmdTarget {
public:
    MyOleObject2() {
        // only for parts declared with END_INTERFACE_PART_OPTIONAL
        USE_INTERFACE_PART(MyInterface3)
        USE_INTERFACE_PART_STD(MyInterface3)
    }
    unsigned long m_refCount = 0;
    IUnknown* m_pAggregate = nullptr;

    DECLARE_INTERFACE_MAP()
    BEGIN_INTERFACE_PART_DERIVE(MyInterface2, IUnknown)
    INIT_INTERFACE_PART_DERIVE(MyOleObject2, MyInterface2)
    END_INTERFACE_PART_STATIC(MyInterface2)
    BEGIN_INTERFACE_PART(MyInterface3, IUnknown)
    END_INTERFACE_PART_OPTIONAL(MyInterface3)
};

BEGIN_INTERFACE_MAP(MyOleObject2, CCmdTarget)
INTERFACE_PART(MyOleObject2, IID_IUnknown, MyInterface2)
INTERFACE_AGGREGATE(MyOleObject2, m_pAggregate)
END_INTERFACE_MAP()

unsigned long __stdcall MyOleObject2::XMyInterface2::AddRef()
{
    // pThis is only read: no constVariablePointer, it is declared by the macro
    METHOD_PROLOGUE_(MyOleObject2, MyInterface2)
    return pThis->m_refCount + 1;
}

unsigned long __stdcall MyOleObject2::XMyInterface2::Release()
{
    METHOD_MANAGE_STATE(MyOleObject2, MyInterface2)
    return 1;
}
