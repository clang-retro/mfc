// msdasc.h - the OLE DB service components: IDataInitialize, which makes
// a data source from an initialization string, and IDBPromptInitialize,
// which asks the user for one.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef _WINPORT_MSDASC_H
#define _WINPORT_MSDASC_H

#include <oledb.h>

enum DBPROMPTOPTIONSENUM {
  DBPROMPTOPTIONS_NONE = 0,
  DBPROMPTOPTIONS_WIZARDSHEET = 0x1,
  DBPROMPTOPTIONS_PROPERTYSHEET = 0x2,
  DBPROMPTOPTIONS_BROWSEONLY = 0x8,
  DBPROMPTOPTIONS_DISABLE_PROVIDER_SELECTION = 0x10,
  DBPROMPTOPTIONS_DISABLESAVEPASSWORD = 0x20
};

__WINPORT_EXTERN_C const IID IID_IDataInitialize, IID_IDBPromptInitialize;
__WINPORT_EXTERN_C const CLSID CLSID_MSDAINITIALIZE, CLSID_DataLinks;

#ifdef __cplusplus
interface IDataInitialize : public IUnknown {
  STDMETHOD(GetDataSource)(IUnknown* pUnkOuter, DWORD dwClsCtx, LPCOLESTR pwszInitializationString, REFIID riid,
                           IUnknown** ppDataSource) = 0;
  STDMETHOD(GetInitializationString)(IUnknown* pDataSource, boolean fIncludePassword,
                                     LPOLESTR* ppwszInitString) = 0;
  STDMETHOD(CreateDBInstance)(REFCLSID clsidProvider, IUnknown* pUnkOuter, DWORD dwClsCtx, LPOLESTR pwszReserved,
                              REFIID riid, IUnknown** ppDataSource) = 0;
  STDMETHOD(CreateDBInstanceEx)(REFCLSID clsidProvider, IUnknown* pUnkOuter, DWORD dwClsCtx, LPOLESTR pwszReserved,
                                COSERVERINFO* pServerInfo, ULONG cmq, MULTI_QI* rgmqResults) = 0;
  STDMETHOD(LoadStringFromStorage)(LPCOLESTR pwszFileName, LPOLESTR* ppwszInitializationString) = 0;
  STDMETHOD(WriteStringToStorage)(LPCOLESTR pwszFileName, LPCOLESTR pwszInitializationString,
                                  DWORD dwCreationDisposition) = 0;
};

interface IDBPromptInitialize : public IUnknown {
  STDMETHOD(PromptDataSource)(IUnknown* pUnkOuter, HWND hWndParent, DBPROMPTOPTIONS dwPromptOptions,
                              ULONG cSourceTypeFilter, DBSOURCETYPE* rgSourceTypeFilter,
                              LPCOLESTR pwszszzProviderFilter, REFIID riid, IUnknown** ppDataSource) = 0;
  STDMETHOD(PromptFileName)(HWND hWndParent, DBPROMPTOPTIONS dwPromptOptions, LPCOLESTR pwszInitialDirectory,
                            LPCOLESTR pwszInitialFile, LPOLESTR* ppwszSelectedFile) = 0;
};
#else
typedef struct IDataInitialize IDataInitialize;
typedef struct IDBPromptInitialize IDBPromptInitialize;
#endif

WINPORT_UUIDOF(IDataInitialize)
WINPORT_UUIDOF(IDBPromptInitialize)

#endif
