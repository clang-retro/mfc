// atlcomcli.h - the ATL COM helpers MFC's own classes show in their
// interfaces: CComPtr and CComQIPtr (interface pointers that release
// themselves), CComBSTR and CComVariant.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __ATLCOMCLI_H__
#define __ATLCOMCLI_H__

#include <ole2.h>
#include <oleauto.h>
#include <ocidl.h>

#include "afxbyteorder.h"

#include <new>

#ifndef _WINPORT
// The image that holds the code (CComBSTR::LoadString).
extern "C" IMAGE_DOS_HEADER __ImageBase;
#endif

namespace ATL {

// What CComPtr<IDispatch> adds: calls through IDispatch by DISPID or by
// name (CComDispatchDriver is the same, asking for IDispatch when given
// another interface).
template <class T, class Derived>
class _CComPtrDispatch {};

template <class Derived>
class _CComPtrDispatch<IDispatch, Derived> {
  IDispatch* _Disp() const { return static_cast<const Derived*>(this)->p; }

public:
  HRESULT GetIDOfName(LPCOLESTR lpsz, DISPID* pdispid) {
    return _Disp()->GetIDsOfNames(IID_NULL, const_cast<LPOLESTR*>(&lpsz), 1, LOCALE_USER_DEFAULT,
                                  pdispid);
  }
  HRESULT GetProperty(DISPID dwDispID, VARIANT* pVar) { return GetProperty(_Disp(), dwDispID, pVar); }
  HRESULT GetPropertyByName(LPCOLESTR lpsz, VARIANT* pVar) {
    DISPID dispid;
    HRESULT hr = GetIDOfName(lpsz, &dispid);
    return SUCCEEDED(hr) ? GetProperty(dispid, pVar) : hr;
  }
  HRESULT PutProperty(DISPID dwDispID, VARIANT* pVar) { return PutProperty(_Disp(), dwDispID, pVar); }
  HRESULT PutPropertyByName(LPCOLESTR lpsz, VARIANT* pVar) {
    DISPID dispid;
    HRESULT hr = GetIDOfName(lpsz, &dispid);
    return SUCCEEDED(hr) ? PutProperty(dispid, pVar) : hr;
  }
  HRESULT Invoke0(DISPID dispid, VARIANT* pvarRet = NULL) { return InvokeN(dispid, NULL, 0, pvarRet); }
  HRESULT Invoke0(LPCOLESTR lpszName, VARIANT* pvarRet = NULL) {
    return InvokeN(lpszName, NULL, 0, pvarRet);
  }
  HRESULT Invoke1(DISPID dispid, VARIANT* pvarParam1, VARIANT* pvarRet = NULL) {
    return InvokeN(dispid, pvarParam1, 1, pvarRet);
  }
  HRESULT Invoke1(LPCOLESTR lpszName, VARIANT* pvarParam1, VARIANT* pvarRet = NULL) {
    return InvokeN(lpszName, pvarParam1, 1, pvarRet);
  }
  // The arguments go last first, as IDispatch takes them.
  HRESULT Invoke2(DISPID dispid, VARIANT* pvarParam1, VARIANT* pvarParam2, VARIANT* pvarRet = NULL) {
    if (pvarParam1 == NULL || pvarParam2 == NULL) return E_INVALIDARG;
    VARIANT args[2];
    args[0] = *pvarParam2;
    args[1] = *pvarParam1;
    return InvokeN(dispid, args, 2, pvarRet);
  }
  HRESULT Invoke2(LPCOLESTR lpszName, VARIANT* pvarParam1, VARIANT* pvarParam2,
                  VARIANT* pvarRet = NULL) {
    DISPID dispid;
    HRESULT hr = GetIDOfName(lpszName, &dispid);
    return SUCCEEDED(hr) ? Invoke2(dispid, pvarParam1, pvarParam2, pvarRet) : hr;
  }
  // pvarParams in IDispatch's order: the last argument first.
  HRESULT InvokeN(DISPID dispid, VARIANT* pvarParams, int nParams, VARIANT* pvarRet = NULL) {
    DISPPARAMS dp = {pvarParams, NULL, (UINT)nParams, 0};
    return _Disp()->Invoke(dispid, IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_METHOD, &dp, pvarRet,
                           NULL, NULL);
  }
  HRESULT InvokeN(LPCOLESTR lpszName, VARIANT* pvarParams, int nParams, VARIANT* pvarRet = NULL) {
    DISPID dispid;
    HRESULT hr = GetIDOfName(lpszName, &dispid);
    return SUCCEEDED(hr) ? InvokeN(dispid, pvarParams, nParams, pvarRet) : hr;
  }

  static HRESULT GetProperty(IDispatch* pDisp, DISPID dwDispID, VARIANT* pVar) {
    if (pDisp == NULL || pVar == NULL) return E_POINTER;
    DISPPARAMS dp = {NULL, NULL, 0, 0};
    return pDisp->Invoke(dwDispID, IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_PROPERTYGET, &dp, pVar,
                         NULL, NULL);
  }
  // An object, an array or a reference is put by reference first.
  static HRESULT PutProperty(IDispatch* pDisp, DISPID dwDispID, VARIANT* pVar) {
    if (pDisp == NULL || pVar == NULL) return E_POINTER;
    DISPID dispidPut = DISPID_PROPERTYPUT;
    DISPPARAMS dp = {pVar, &dispidPut, 1, 1};
    if (pVar->vt == VT_UNKNOWN || pVar->vt == VT_DISPATCH || (pVar->vt & VT_ARRAY) != 0 ||
        (pVar->vt & VT_BYREF) != 0) {
      HRESULT hr = pDisp->Invoke(dwDispID, IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_PROPERTYPUTREF,
                                 &dp, NULL, NULL, NULL);
      if (SUCCEEDED(hr)) return hr;
    }
    return pDisp->Invoke(dwDispID, IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_PROPERTYPUT, &dp, NULL,
                         NULL, NULL);
  }
};

template <class T>
class CComPtr : public _CComPtrDispatch<T, CComPtr<T>> {
public:
  T* p;

  CComPtr() : p(NULL) {}
  CComPtr(T* lp) : p(lp) {
    if (p != NULL) p->AddRef();
  }
  CComPtr(const CComPtr<T>& lp) : p(lp.p) {
    if (p != NULL) p->AddRef();
  }
  ~CComPtr() {
    if (p != NULL) p->Release();
  }

  T* operator=(T* lp) {
    if (lp != NULL) lp->AddRef();
    if (p != NULL) p->Release();
    p = lp;
    return p;
  }
  T* operator=(const CComPtr<T>& lp) { return *this = lp.p; }

  operator T*() const { return p; }
  T& operator*() const { return *p; }
  // The address, to receive a pointer; the pointer must be NULL.
  T** operator&() { return &p; }
  T* operator->() const { return p; }
  bool operator!() const { return p == NULL; }
  bool operator==(T* pT) const { return p == pT; }
  bool operator!=(T* pT) const { return p != pT; }

  void Release() {
    T* pTemp = p;
    if (pTemp != NULL) {
      p = NULL;
      pTemp->Release();
    }
  }
  void Attach(T* p2) {
    if (p != NULL) p->Release();
    p = p2;
  }
  T* Detach() {
    T* pt = p;
    p = NULL;
    return pt;
  }
  HRESULT CopyTo(T** ppT) {
    if (ppT == NULL) return E_POINTER;
    *ppT = p;
    if (p != NULL) p->AddRef();
    return S_OK;
  }
  template <class Q>
  HRESULT QueryInterface(Q** pp) const {
    return p->QueryInterface(__uuidof(Q), (void**)pp);
  }
  HRESULT CoCreateInstance(REFCLSID rclsid, LPUNKNOWN pUnkOuter = NULL,
                           DWORD dwClsContext = CLSCTX_ALL) {
    return ::CoCreateInstance(rclsid, pUnkOuter, dwClsContext, __uuidof(T), (void**)&p);
  }
  HRESULT CoCreateInstance(LPCOLESTR szProgID, LPUNKNOWN pUnkOuter = NULL,
                           DWORD dwClsContext = CLSCTX_ALL) {
    CLSID clsid;
    HRESULT hr = ::CLSIDFromProgID(szProgID, &clsid);
    if (SUCCEEDED(hr)) hr = ::CoCreateInstance(clsid, pUnkOuter, dwClsContext, __uuidof(T), (void**)&p);
    return hr;
  }
  bool operator<(T* pT) const { return p < pT; }
  // Connects pUnk to the object's connection point for iid.
  HRESULT Advise(IUnknown* pUnk, const IID& iid, LPDWORD pdw);
  HRESULT SetSite(IUnknown* punkParent) {
    IObjectWithSite* pSite = NULL;
    HRESULT hr = p->QueryInterface(IID_IObjectWithSite, (void**)&pSite);
    if (SUCCEEDED(hr)) {
      hr = pSite->SetSite(punkParent);
      pSite->Release();
    }
    return hr;
  }
  // Two pointers name the same object when their IUnknowns match.
  bool IsEqualObject(IUnknown* pOther) {
    if (p == NULL && pOther == NULL) return true;
    if (p == NULL || pOther == NULL) return false;
    IUnknown* pUnk1 = NULL;
    IUnknown* pUnk2 = NULL;
    p->QueryInterface(IID_IUnknown, (void**)&pUnk1);
    pOther->QueryInterface(IID_IUnknown, (void**)&pUnk2);
    bool b = pUnk1 == pUnk2;
    if (pUnk1 != NULL) pUnk1->Release();
    if (pUnk2 != NULL) pUnk2->Release();
    return b;
  }
};

// A CComPtr that asks for its interface when it is given another.
template <class T, const IID* piid = &__uuidof(T)>
class CComQIPtr : public CComPtr<T> {
public:
  CComQIPtr() {}
  CComQIPtr(T* lp) : CComPtr<T>(lp) {}
  CComQIPtr(const CComQIPtr<T, piid>& lp) : CComPtr<T>(lp.p) {}
  CComQIPtr(IUnknown* lp) {
    if (lp != NULL) lp->QueryInterface(*piid, (void**)&this->p);
  }
  T* operator=(T* lp) { return CComPtr<T>::operator=(lp); }
  T* operator=(const CComQIPtr<T, piid>& lp) { return CComPtr<T>::operator=(lp.p); }
  T* operator=(IUnknown* lp) {
    T* pNew = NULL;
    if (lp != NULL) lp->QueryInterface(*piid, (void**)&pNew);
    if (this->p != NULL) this->p->Release();
    this->p = pNew;
    return this->p;
  }
};

// CComQIPtr<IUnknown>: any pointer is already an IUnknown.
template <>
class CComQIPtr<IUnknown, &__uuidof(IUnknown)> : public CComPtr<IUnknown> {
public:
  CComQIPtr() {}
  CComQIPtr(IUnknown* lp) : CComPtr<IUnknown>(lp) {}
  CComQIPtr(const CComQIPtr<IUnknown, &__uuidof(IUnknown)>& lp) : CComPtr<IUnknown>(lp.p) {}
  IUnknown* operator=(IUnknown* lp) { return CComPtr<IUnknown>::operator=(lp); }
  IUnknown* operator=(const CComQIPtr<IUnknown, &__uuidof(IUnknown)>& lp) {
    return CComPtr<IUnknown>::operator=(lp.p);
  }
};

// IDispatch's helpers on any interface pointer it is given.
typedef CComQIPtr<IDispatch, &__uuidof(IDispatch)> CComDispatchDriver;

// The base ATL 7 gives CComPtr; here CComPtr is the whole of it.
template <class T>
using CComPtrBase = CComPtr<T>;

// What CComPtr's and CComQIPtr's assignments do, for a raw pointer: the
// new one AddRef'd (or asked for by QueryInterface) before the old one
// goes.
inline IUnknown* WINAPI AtlComPtrAssign(IUnknown** pp, IUnknown* lp) {
  if (pp == NULL) return NULL;
  if (lp != NULL) lp->AddRef();
  if (*pp != NULL) (*pp)->Release();
  *pp = lp;
  return lp;
}
inline IUnknown* WINAPI AtlComQIPtrAssign(IUnknown** pp, IUnknown* lp, REFIID riid) {
  if (pp == NULL) return NULL;
  IUnknown* pTemp = *pp;
  *pp = NULL;
  if (lp != NULL) lp->QueryInterface(riid, (void**)pp);
  if (pTemp != NULL) pTemp->Release();
  return *pp;
}

class CComBSTR {
public:
  BSTR m_str;

  CComBSTR() : m_str(NULL) {}
  CComBSTR(LPCOLESTR pSrc) : m_str(pSrc != NULL ? ::SysAllocString(pSrc) : NULL) {}
  CComBSTR(int nSize, LPCOLESTR sz) : m_str(::SysAllocStringLen(sz, (UINT)nSize)) {}
  CComBSTR(LPCSTR pSrc) : m_str(NULL) {
    if (pSrc == NULL) return;
    int n = ::MultiByteToWideChar(CP_ACP, 0, pSrc, -1, NULL, 0);
    m_str = ::SysAllocStringLen(NULL, (UINT)(n > 0 ? n - 1 : 0));
    if (m_str != NULL && n > 0) ::MultiByteToWideChar(CP_ACP, 0, pSrc, -1, m_str, n);
  }
  CComBSTR(const CComBSTR& src) : m_str(src.Copy()) {}
  ~CComBSTR() { ::SysFreeString(m_str); }

  CComBSTR& operator=(const CComBSTR& src) {
    if (m_str != src.m_str) {
      ::SysFreeString(m_str);
      m_str = src.Copy();
    }
    return *this;
  }
  CComBSTR& operator=(LPCOLESTR pSrc) {
    if (pSrc != m_str) {
      ::SysFreeString(m_str);
      m_str = pSrc != NULL ? ::SysAllocString(pSrc) : NULL;
    }
    return *this;
  }
  operator BSTR() const { return m_str; }
  BSTR* operator&() { return &m_str; }
  bool operator!() const { return m_str == NULL; }

  unsigned int Length() const { return ::SysStringLen(m_str); }
  BSTR Copy() const {
    return m_str != NULL ? ::SysAllocStringLen(m_str, ::SysStringLen(m_str)) : NULL;
  }
  HRESULT CopyTo(BSTR* pbstr) const {
    if (pbstr == NULL) return E_POINTER;
    *pbstr = Copy();
    return (*pbstr == NULL && m_str != NULL) ? E_OUTOFMEMORY : S_OK;
  }
  void Attach(BSTR src) {
    if (m_str != src) {
      ::SysFreeString(m_str);
      m_str = src;
    }
  }
  BSTR Detach() {
    BSTR s = m_str;
    m_str = NULL;
    return s;
  }
  void Empty() {
    ::SysFreeString(m_str);
    m_str = NULL;
  }
  HRESULT Append(LPCOLESTR lpsz, int nLen) {
    if (lpsz == NULL || nLen == 0) return S_OK;
    UINT n1 = Length();
    BSTR b = ::SysAllocStringLen(NULL, n1 + (UINT)nLen);
    if (b == NULL) return E_OUTOFMEMORY;
    if (n1 != 0) memcpy(b, m_str, n1 * sizeof(OLECHAR));
    memcpy(b + n1, lpsz, (size_t)nLen * sizeof(OLECHAR));
    b[n1 + (UINT)nLen] = 0;
    ::SysFreeString(m_str);
    m_str = b;
    return S_OK;
  }
  HRESULT Append(LPCOLESTR lpsz) { return lpsz != NULL ? Append(lpsz, (int)wcslen(lpsz)) : S_OK; }
  HRESULT Append(const CComBSTR& bstrSrc) { return Append(bstrSrc.m_str, (int)bstrSrc.Length()); }
  CComBSTR& operator+=(LPCOLESTR lpsz) {
    Append(lpsz);
    return *this;
  }
  CComBSTR& operator+=(const CComBSTR& bstrSrc) {
    Append(bstrSrc);
    return *this;
  }
  bool operator==(LPCOLESTR lpsz) const {
    if (m_str == NULL || lpsz == NULL) return (m_str == NULL || *m_str == 0) && (lpsz == NULL || *lpsz == 0);
    return wcscmp(m_str, lpsz) == 0;
  }
  bool operator!=(LPCOLESTR lpsz) const { return !(*this == lpsz); }
  bool operator==(const CComBSTR& src) const {
    UINT n = Length();
    return n == src.Length() && (n == 0 || memcmp(m_str, src.m_str, n * sizeof(OLECHAR)) == 0);
  }
  bool operator!=(const CComBSTR& src) const { return !(*this == src); }
  bool operator<(const CComBSTR& src) const {
    if (m_str == NULL) return src.m_str != NULL;
    if (src.m_str == NULL) return false;
    return wcscmp(m_str, src.m_str) < 0;
  }

  unsigned int ByteLength() const { return m_str != NULL ? ::SysStringByteLen(m_str) : 0; }
  HRESULT AppendBSTR(BSTR p) { return Append(p, (int)::SysStringLen(p)); }
  HRESULT Append(OLECHAR ch) { return Append(&ch, 1); }
  HRESULT Append(char ch) {
    OLECHAR w = (OLECHAR)(unsigned char)ch;
    return Append(&w, 1);
  }
  HRESULT Append(LPCSTR lpsz) {
    CComBSTR s(lpsz);
    return Append(s);
  }
  HRESULT AppendBytes(const char* lpsz, int nLen) {
    if (lpsz == NULL || nLen == 0) return S_OK;
    UINT n1 = ByteLength();
    BSTR b = ::SysAllocStringByteLen(NULL, n1 + (UINT)nLen);
    if (b == NULL) return E_OUTOFMEMORY;
    if (n1 != 0) memcpy(b, m_str, n1);
    memcpy((char*)b + n1, lpsz, (size_t)nLen);
    ::SysFreeString(m_str);
    m_str = b;
    return S_OK;
  }
  CComBSTR& operator+=(LPCSTR lpsz) {
    Append(lpsz);
    return *this;
  }
  HRESULT ToLower() {
    if (m_str != NULL) ::CharLowerBuffW(m_str, Length());
    return S_OK;
  }
  HRESULT ToUpper() {
    if (m_str != NULL) ::CharUpperBuffW(m_str, Length());
    return S_OK;
  }
  // A string resource of the module (or of hInst).
  bool LoadString(HINSTANCE hInst, UINT nID) {
    Empty();
    WCHAR sz[1024];
    int n = ::LoadStringW(hInst, nID, sz, 1024);
    if (n <= 0) return false;
    m_str = ::SysAllocStringLen(sz, (UINT)n);
    return m_str != NULL;
  }
  bool LoadString(UINT nID) { return LoadString(_AtlComCliResourceInstance(), nID); }

  // The string in a stream: its size in bytes with the terminating nul
  // (0 for no string), then its characters and the nul, in UTF-16 (which
  // OLECHAR is on Windows; it has 32 bits on Linux and macOS).
  HRESULT WriteToStream(IStream* pStream) {
    if (pStream == NULL) return E_INVALIDARG;
    if (sizeof(OLECHAR) == 2 || m_str == NULL) {
      ULONG cb = m_str != NULL ? ::SysStringByteLen(m_str) + (ULONG)sizeof(OLECHAR) : 0;
      ULONG cbLe = _AfxLeOrder(cb);
      HRESULT hr = pStream->Write(&cbLe, sizeof(cbLe), NULL);
      if (SUCCEEDED(hr) && cb != 0) hr = pStream->Write(m_str, cb, NULL);
      return hr;
    }
    UINT n = ::SysStringLen(m_str);
    BYTE* p = new (std::nothrow) BYTE[(n + 1) * 4];
    if (p == NULL) return E_OUTOFMEMORY;
    ULONG cb = 0;
    for (UINT i = 0; i <= n; i++) {
      unsigned int c = i < n ? (unsigned int)m_str[i] : 0;
      unsigned int u[2] = {c, 0};
      int k = 1;
      if (c >= 0x10000) {
        u[0] = 0xD800 + ((c - 0x10000) >> 10);
        u[1] = 0xDC00 + ((c - 0x10000) & 0x3FF);
        k = 2;
      }
      for (int j = 0; j < k; j++) {
        p[cb++] = (BYTE)u[j];
        p[cb++] = (BYTE)(u[j] >> 8);
      }
    }
    ULONG cbLe = _AfxLeOrder(cb);
    HRESULT hr = pStream->Write(&cbLe, sizeof(cbLe), NULL);
    if (SUCCEEDED(hr)) hr = pStream->Write(p, cb, NULL);
    delete[] p;
    return hr;
  }
  HRESULT ReadFromStream(IStream* pStream) {
    if (pStream == NULL) return E_INVALIDARG;
    Empty();
    ULONG cb = 0, cbRead = 0;
    HRESULT hr = pStream->Read(&cb, sizeof(cb), &cbRead);
    if (FAILED(hr)) return hr;
    if (cbRead != sizeof(cb)) return E_FAIL;
    cb = _AfxLeOrder(cb);
    if (cb == 0) return S_OK;
    if (cb < 2) return E_FAIL;
    if (sizeof(OLECHAR) == 2) {
      m_str = ::SysAllocStringByteLen(NULL, cb - (ULONG)sizeof(OLECHAR));
      if (m_str == NULL) return E_OUTOFMEMORY;
      hr = pStream->Read(m_str, cb, &cbRead);
      if (SUCCEEDED(hr) && cbRead != cb) hr = E_FAIL;
      if (FAILED(hr)) Empty();
      return hr;
    }
    BYTE* p = new (std::nothrow) BYTE[cb];
    if (p == NULL) return E_OUTOFMEMORY;
    hr = pStream->Read(p, cb, &cbRead);
    if (SUCCEEDED(hr) && cbRead != cb) hr = E_FAIL;
    if (SUCCEEDED(hr)) {
      m_str = ::SysAllocStringLen(NULL, cb / 2);
      if (m_str == NULL) hr = E_OUTOFMEMORY;
    }
    if (SUCCEEDED(hr)) {
      UINT n = 0;
      for (ULONG i = 0; i + 1 < cb; i += 2) {
        unsigned int c = p[i] | (p[i + 1] << 8);
        if (c >= 0xD800 && c < 0xDC00 && i + 3 < cb) {
          unsigned int lo = p[i + 2] | (p[i + 3] << 8);
          if (lo >= 0xDC00 && lo < 0xE000) {
            c = 0x10000 + ((c - 0xD800) << 10) + (lo - 0xDC00);
            i += 2;
          }
        }
        if (c == 0 && i + 2 >= cb) break;  // the nul
        m_str[n++] = (OLECHAR)c;
      }
      // Its length is what was read.
      BSTR b = ::SysAllocStringLen(m_str, n);
      ::SysFreeString(m_str);
      m_str = b;
      if (m_str == NULL) hr = E_OUTOFMEMORY;
    }
    delete[] p;
    if (FAILED(hr)) Empty();
    return hr;
  }

private:
  // The image that holds this code: the portable layer finds it from an
  // address in it.
  static HINSTANCE _AtlComCliResourceInstance() {
#ifdef _WINPORT
    static const char marker = 0;
    HMODULE h = NULL;
    ::GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                             GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                         &marker, &h);
    return (HINSTANCE)h;
#else
    return (HINSTANCE)&__ImageBase;
#endif
  }
};

class CComVariant : public tagVARIANT {
public:
  CComVariant() { ::VariantInit(this); }
  CComVariant(const VARIANT& varSrc) {
    ::VariantInit(this);
    ::VariantCopy(this, const_cast<VARIANT*>(&varSrc));
  }
  CComVariant(const CComVariant& varSrc) {
    ::VariantInit(this);
    ::VariantCopy(this, const_cast<CComVariant*>(&varSrc));
  }
  CComVariant(LPCOLESTR lpszSrc) {
    vt = VT_BSTR;
    bstrVal = ::SysAllocString(lpszSrc);
  }
  CComVariant(bool bSrc) {
    vt = VT_BOOL;
    boolVal = bSrc ? VARIANT_TRUE : VARIANT_FALSE;
  }
  CComVariant(int nSrc) {
    vt = VT_I4;
    lVal = nSrc;
  }
  CComVariant(long nSrc) {
    vt = VT_I4;
    lVal = (LONG)nSrc;
  }
  CComVariant(short nSrc) {
    vt = VT_I2;
    iVal = nSrc;
  }
  CComVariant(double dblSrc) {
    vt = VT_R8;
    dblVal = dblSrc;
  }
  CComVariant(IDispatch* pSrc) {
    vt = VT_DISPATCH;
    pdispVal = pSrc;
    if (pSrc != NULL) pSrc->AddRef();
  }
  CComVariant(IUnknown* pSrc) {
    vt = VT_UNKNOWN;
    punkVal = pSrc;
    if (pSrc != NULL) pSrc->AddRef();
  }
  CComVariant(LPCSTR lpszSrc) {
    ::VariantInit(this);
    CComBSTR s(lpszSrc);
    vt = VT_BSTR;
    bstrVal = s.Detach();
  }
  CComVariant(const CComBSTR& bstrSrc) {
    vt = VT_BSTR;
    bstrVal = bstrSrc.Copy();
  }
  CComVariant(long nSrc, VARTYPE vtSrc) {
    vt = vtSrc == VT_ERROR ? VT_ERROR : VT_I4;
    lVal = (LONG)nSrc;
  }
  CComVariant(BYTE nSrc) {
    vt = VT_UI1;
    bVal = nSrc;
  }
  CComVariant(char cSrc) {
    vt = VT_I1;
    cVal = cSrc;
  }
  CComVariant(unsigned short nSrc) {
    vt = VT_UI2;
    uiVal = nSrc;
  }
  CComVariant(unsigned int nSrc, VARTYPE vtSrc = VT_UI4) {
    vt = vtSrc == VT_UINT ? VT_UINT : VT_UI4;
    ulVal = nSrc;
  }
  CComVariant(unsigned long nSrc) {
    vt = VT_UI4;
    ulVal = (ULONG)nSrc;
  }
  CComVariant(LONGLONG nSrc) {
    vt = VT_I8;
    llVal = nSrc;
  }
  CComVariant(ULONGLONG nSrc) {
    vt = VT_UI8;
    ullVal = nSrc;
  }
  CComVariant(float fltSrc) {
    vt = VT_R4;
    fltVal = fltSrc;
  }
  CComVariant(double dblSrc, VARTYPE vtSrc) {
    vt = vtSrc == VT_DATE ? VT_DATE : VT_R8;
    dblVal = dblSrc;
  }
  CComVariant(CY cySrc) {
    vt = VT_CY;
    cyVal = cySrc;
  }
  ~CComVariant() { ::VariantClear(this); }

  CComVariant& operator=(LPCOLESTR lpszSrc) {
    Clear();
    vt = VT_BSTR;
    bstrVal = ::SysAllocString(lpszSrc);
    return *this;
  }
  CComVariant& operator=(LPCSTR lpszSrc) {
    Clear();
    CComBSTR s(lpszSrc);
    vt = VT_BSTR;
    bstrVal = s.Detach();
    return *this;
  }
  CComVariant& operator=(const CComBSTR& bstrSrc) {
    Clear();
    vt = VT_BSTR;
    bstrVal = bstrSrc.Copy();
    return *this;
  }
  CComVariant& operator=(bool bSrc) {
    Clear();
    vt = VT_BOOL;
    boolVal = bSrc ? VARIANT_TRUE : VARIANT_FALSE;
    return *this;
  }
  CComVariant& operator=(int nSrc) {
    Clear();
    vt = VT_I4;
    lVal = nSrc;
    return *this;
  }
  CComVariant& operator=(long nSrc) {
    Clear();
    vt = VT_I4;
    lVal = (LONG)nSrc;
    return *this;
  }
  CComVariant& operator=(short nSrc) {
    Clear();
    vt = VT_I2;
    iVal = nSrc;
    return *this;
  }
  CComVariant& operator=(BYTE nSrc) {
    Clear();
    vt = VT_UI1;
    bVal = nSrc;
    return *this;
  }
  CComVariant& operator=(unsigned long nSrc) {
    Clear();
    vt = VT_UI4;
    ulVal = (ULONG)nSrc;
    return *this;
  }
  CComVariant& operator=(float fltSrc) {
    Clear();
    vt = VT_R4;
    fltVal = fltSrc;
    return *this;
  }
  CComVariant& operator=(double dblSrc) {
    Clear();
    vt = VT_R8;
    dblVal = dblSrc;
    return *this;
  }
  CComVariant& operator=(IDispatch* pSrc) {
    if (pSrc != NULL) pSrc->AddRef();
    Clear();
    vt = VT_DISPATCH;
    pdispVal = pSrc;
    return *this;
  }
  CComVariant& operator=(IUnknown* pSrc) {
    if (pSrc != NULL) pSrc->AddRef();
    Clear();
    vt = VT_UNKNOWN;
    punkVal = pSrc;
    return *this;
  }

  // Equal by type and value (VarCmp for those it compares).
  bool operator==(const VARIANT& varSrc) const {
    if (this == &varSrc) return true;
    if (vt != varSrc.vt) return false;
    if (vt == VT_EMPTY || vt == VT_NULL) return true;
    if (vt == VT_UNKNOWN || vt == VT_DISPATCH) return punkVal == varSrc.punkVal;
    return _Cmp(varSrc) == 1;
  }
  bool operator!=(const VARIANT& varSrc) const { return !(*this == varSrc); }
  bool operator<(const VARIANT& varSrc) const { return _Cmp(varSrc) == 0; }
  bool operator>(const VARIANT& varSrc) const { return _Cmp(varSrc) == 2; }

private:
  // VarCmp's answer: 0 less, 1 equal, 2 greater, 3 not comparable.
#ifdef VARCMP_EQ
  int _Cmp(const VARIANT& varSrc) const {
    HRESULT hr = ::VarCmp(const_cast<CComVariant*>(this), const_cast<VARIANT*>(&varSrc),
                          LOCALE_USER_DEFAULT, 0);
    return hr == (HRESULT)VARCMP_LT ? 0 : hr == (HRESULT)VARCMP_EQ ? 1 : hr == (HRESULT)VARCMP_GT ? 2 : 3;
  }
#else
  // Without VarCmp (the portable layer): strings by their characters,
  // the rest as numbers.
  int _Cmp(const VARIANT& varSrc) const {
    if (vt == VT_BSTR && varSrc.vt == VT_BSTR) {
      UINT n1 = ::SysStringLen(bstrVal), n2 = ::SysStringLen(varSrc.bstrVal);
      for (UINT i = 0; i < n1 && i < n2; i++)
        if (bstrVal[i] != varSrc.bstrVal[i]) return bstrVal[i] < varSrc.bstrVal[i] ? 0 : 2;
      return n1 < n2 ? 0 : n1 == n2 ? 1 : 2;
    }
    VARIANT v1, v2;
    ::VariantInit(&v1);
    ::VariantInit(&v2);
    int r = 3;
    if (SUCCEEDED(::VariantChangeType(&v1, const_cast<CComVariant*>(this), 0, VT_R8)) &&
        SUCCEEDED(::VariantChangeType(&v2, const_cast<VARIANT*>(&varSrc), 0, VT_R8)))
      r = v1.dblVal < v2.dblVal ? 0 : v1.dblVal == v2.dblVal ? 1 : 2;
    ::VariantClear(&v1);
    ::VariantClear(&v2);
    return r;
  }
#endif

public:

  HRESULT Attach(VARIANT* pSrc) {
    if (pSrc == NULL) return E_INVALIDARG;
    HRESULT hr = Clear();
    if (SUCCEEDED(hr)) {
      memcpy((VARIANT*)this, pSrc, sizeof(VARIANT));
      pSrc->vt = VT_EMPTY;
    }
    return hr;
  }
  HRESULT CopyTo(BSTR* pstrDest) const {
    if (pstrDest == NULL) return E_POINTER;
    *pstrDest = NULL;
    if (vt == VT_BSTR) {
      *pstrDest = ::SysAllocStringByteLen((const char*)bstrVal, ::SysStringByteLen(bstrVal));
      return *pstrDest != NULL || bstrVal == NULL ? S_OK : E_OUTOFMEMORY;
    }
    CComVariant v;
    HRESULT hr = ::VariantChangeType(&v, const_cast<CComVariant*>(this), 0, VT_BSTR);
    if (SUCCEEDED(hr)) {
      *pstrDest = v.bstrVal;
      v.vt = VT_EMPTY;
    }
    return hr;
  }
  template <typename T>
  void SetByRef(T* pT);

  // The variant in a stream: its type, then its value (a string as
  // CComBSTR writes it, an object by OleSaveToStream: its CLSID and its
  // state). The numbers are little-endian, as on Windows.
  HRESULT WriteToStream(IStream* pStream) {
    if (pStream == NULL) return E_INVALIDARG;
    VARTYPE vtLe = _AfxLeOrder(vt);
    HRESULT hr = pStream->Write(&vtLe, sizeof(vtLe), NULL);
    if (FAILED(hr)) return hr;
    int cb = _FixedSize(vt);
    if (cb > 0) {
      BYTE ab[sizeof(VARIANT)];
      memcpy(ab, &bVal, cb);
      _AfxLeOrderBytes(ab, cb);
      return pStream->Write(ab, (ULONG)cb, NULL);
    }
    switch (vt) {
    case VT_EMPTY:
    case VT_NULL:
      return S_OK;
    case VT_BSTR: {
      CComBSTR s;
      s.m_str = bstrVal;
      hr = s.WriteToStream(pStream);
      s.m_str = NULL;
      return hr;
    }
    case VT_UNKNOWN:
    case VT_DISPATCH: {
      if (punkVal == NULL) return ::WriteClassStm(pStream, _NullClsid());
      IPersistStream* pPersist = NULL;
      hr = punkVal->QueryInterface(IID_IPersistStream, (void**)&pPersist);
      if (FAILED(hr)) {
        IPersistStreamInit* pInit = NULL;
        hr = punkVal->QueryInterface(IID_IPersistStreamInit, (void**)&pInit);
        if (FAILED(hr)) return hr;
        pPersist = (IPersistStream*)pInit;  // the same vtable up to Save
      }
      hr = ::OleSaveToStream(pPersist, pStream);
      pPersist->Release();
      return hr;
    }
    default:
      return DISP_E_BADVARTYPE;
    }
  }
  HRESULT ReadFromStream(IStream* pStream) {
    if (pStream == NULL) return E_INVALIDARG;
    HRESULT hr = Clear();
    if (FAILED(hr)) return hr;
    VARTYPE vtRead = VT_EMPTY;
    ULONG cbRead = 0;
    hr = pStream->Read(&vtRead, sizeof(VARTYPE), &cbRead);
    if (FAILED(hr)) return hr;
    if (cbRead != sizeof(VARTYPE)) return E_FAIL;
    vtRead = _AfxLeOrder(vtRead);
    int cb = _FixedSize(vtRead);
    if (cb > 0) {
      vt = vtRead;
      hr = pStream->Read(&bVal, (ULONG)cb, &cbRead);
      _AfxLeOrderBytes(&bVal, cb);
      if (SUCCEEDED(hr) && cbRead != (ULONG)cb) hr = E_FAIL;
      if (FAILED(hr)) vt = VT_EMPTY;
      return hr;
    }
    switch (vtRead) {
    case VT_EMPTY:
    case VT_NULL:
      vt = vtRead;
      return S_OK;
    case VT_BSTR: {
      CComBSTR s;
      hr = s.ReadFromStream(pStream);
      if (SUCCEEDED(hr)) {
        vt = VT_BSTR;
        bstrVal = s.Detach();
      }
      return hr;
    }
    case VT_UNKNOWN:
    case VT_DISPATCH: {
      CLSID clsid;
      hr = ::ReadClassStm(pStream, &clsid);
      if (FAILED(hr)) return hr;
      vt = vtRead;
      punkVal = NULL;
      if (memcmp(&clsid, &_NullClsid(), sizeof(CLSID)) == 0) return S_OK;
      IUnknown* pUnk = NULL;
      hr = ::CoCreateInstance(clsid, NULL, CLSCTX_ALL, IID_IUnknown, (void**)&pUnk);
      if (FAILED(hr)) {
        vt = VT_EMPTY;
        return hr;
      }
      IPersistStream* pPersist = NULL;
      hr = pUnk->QueryInterface(IID_IPersistStream, (void**)&pPersist);
      if (FAILED(hr)) hr = pUnk->QueryInterface(IID_IPersistStreamInit, (void**)&pPersist);
      if (SUCCEEDED(hr)) {
        hr = pPersist->Load(pStream);
        pPersist->Release();
      }
      if (SUCCEEDED(hr) && vtRead == VT_DISPATCH) {
        IDispatch* pDisp = NULL;
        hr = pUnk->QueryInterface(IID_IDispatch, (void**)&pDisp);
        pUnk->Release();
        pUnk = pDisp;
      }
      if (FAILED(hr)) {
        if (pUnk != NULL) pUnk->Release();
        vt = VT_EMPTY;
        return hr;
      }
      punkVal = pUnk;
      return S_OK;
    }
    default:
      return DISP_E_BADVARTYPE;
    }
  }
  // The size WriteToStream writes.
  ULONG GetSize() const {
    int cb = _FixedSize(vt);
    if (cb > 0) return sizeof(VARTYPE) + (ULONG)cb;
    if (vt == VT_BSTR)
      return sizeof(VARTYPE) + sizeof(ULONG) +
             (bstrVal != NULL ? ::SysStringByteLen(bstrVal) + (ULONG)sizeof(OLECHAR) : 0);
    return sizeof(VARTYPE);
  }

private:
  static int _FixedSize(VARTYPE v) {
    switch (v) {
    case VT_UI1:
    case VT_I1:
      return 1;
    case VT_I2:
    case VT_UI2:
    case VT_BOOL:
      return 2;
    case VT_I4:
    case VT_UI4:
    case VT_R4:
    case VT_INT:
    case VT_UINT:
    case VT_ERROR:
      return 4;
    case VT_R8:
    case VT_CY:
    case VT_DATE:
    case VT_I8:
    case VT_UI8:
      return 8;
    default:
      return 0;
    }
  }
  static const CLSID& _NullClsid() {
    static const CLSID c = {0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}};
    return c;
  }

public:
  CComVariant& operator=(const CComVariant& varSrc) {
    if (this != &varSrc) ::VariantCopy(this, const_cast<CComVariant*>(&varSrc));
    return *this;
  }
  CComVariant& operator=(const VARIANT& varSrc) {
    if (this != &varSrc) ::VariantCopy(this, const_cast<VARIANT*>(&varSrc));
    return *this;
  }

  HRESULT Clear() { return ::VariantClear(this); }
  HRESULT Copy(const VARIANT* pSrc) { return ::VariantCopy(this, const_cast<VARIANT*>(pSrc)); }
  HRESULT Detach(VARIANT* pDest) {
    HRESULT hr = ::VariantClear(pDest);
    if (SUCCEEDED(hr)) {
      *pDest = *this;
      vt = VT_EMPTY;
    }
    return hr;
  }
  HRESULT ChangeType(VARTYPE vtNew, const VARIANT* pSrc = NULL) {
    VARIANT* pVar = const_cast<VARIANT*>(pSrc);
    if (pVar == NULL) pVar = this;
    return ::VariantChangeType(this, pVar, 0, vtNew);
  }
};

// A reference to a value of the caller's: VT_BYREF and the type of *pT.
template <typename T> struct _AtlVarTypeOf;
#define _ATL_VARTYPE_OF(t, v) \
  template <> struct _AtlVarTypeOf<t> { static const VARTYPE vt = v; };
_ATL_VARTYPE_OF(BYTE, VT_UI1)
_ATL_VARTYPE_OF(char, VT_I1)
_ATL_VARTYPE_OF(short, VT_I2)
_ATL_VARTYPE_OF(unsigned short, VT_UI2)
_ATL_VARTYPE_OF(int, VT_INT)
_ATL_VARTYPE_OF(unsigned int, VT_UINT)
_ATL_VARTYPE_OF(long, VT_I4)
_ATL_VARTYPE_OF(unsigned long, VT_UI4)
_ATL_VARTYPE_OF(LONGLONG, VT_I8)
_ATL_VARTYPE_OF(ULONGLONG, VT_UI8)
_ATL_VARTYPE_OF(float, VT_R4)
_ATL_VARTYPE_OF(double, VT_R8)
_ATL_VARTYPE_OF(CY, VT_CY)
_ATL_VARTYPE_OF(BSTR, VT_BSTR)
_ATL_VARTYPE_OF(IUnknown*, VT_UNKNOWN)
_ATL_VARTYPE_OF(IDispatch*, VT_DISPATCH)
_ATL_VARTYPE_OF(VARIANT, VT_VARIANT)
#undef _ATL_VARTYPE_OF

template <typename T>
inline void CComVariant::SetByRef(T* pT) {
  Clear();
  vt = (VARTYPE)(_AtlVarTypeOf<T>::vt | VT_BYREF);
  byref = (void*)pT;
}

}  // namespace ATL

#ifndef _ATL_NO_AUTOMATIC_NAMESPACE
using namespace ATL;
#endif

#endif  // __ATLCOMCLI_H__
