// propidl.h - property values (PROPVARIANT) and property names
// (PROPSPEC), as search filters and property handlers give them.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef _WINPORT_PROPIDL_H
#define _WINPORT_PROPIDL_H

#include <oaidl.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef ULONG PROPID;

// A property value: a VARIANT that can also hold the types of property
// sets (VT_LPSTR, VT_LPWSTR, VT_FILETIME, VT_CLSID, VT_BLOB ...).
typedef struct tagPROPVARIANT {
  VARTYPE vt;
  WORD wReserved1;
  WORD wReserved2;
  WORD wReserved3;
  union {
    CHAR cVal;
    UCHAR bVal;
    SHORT iVal;
    USHORT uiVal;
    LONG lVal;
    ULONG ulVal;
    INT intVal;
    UINT uintVal;
    LARGE_INTEGER hVal;
    ULARGE_INTEGER uhVal;
    FLOAT fltVal;
    DOUBLE dblVal;
    VARIANT_BOOL boolVal;
    SCODE scode;
    CY cyVal;
    DATE date;
    FILETIME filetime;
    CLSID* puuid;
    BLOB blob;
    BSTR bstrVal;
    LPSTR pszVal;
    LPWSTR pwszVal;
    IUnknown* punkVal;
    IDispatch* pdispVal;
  };
} PROPVARIANT, *LPPROPVARIANT;
typedef const PROPVARIANT* REFPROPVARIANT;

#define PRSPEC_LPWSTR 0
#define PRSPEC_PROPID 1

// A property's name: a number or a string.
typedef struct tagPROPSPEC {
  ULONG ulKind;
  union {
    PROPID propid;
    LPOLESTR lpwstr;
  };
} PROPSPEC;

#define PropVariantInit(p) memset((p), 0, sizeof(PROPVARIANT))

HRESULT WINAPI PropVariantClear(PROPVARIANT* pvar);
HRESULT WINAPI PropVariantCopy(PROPVARIANT* pvarDest, const PROPVARIANT* pvarSrc);
HRESULT WINAPI FreePropVariantArray(ULONG cVariants, PROPVARIANT* rgvars);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif
