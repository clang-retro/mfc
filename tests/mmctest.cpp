// mmctest.cpp - the management console (apps/mmc) hosting a snap-in made
// with atlsnap.h, in a frame of the test's own:
//   - the snap-in registered (SnapIns, its node type's extensions) and its
//     class objects registered, then added by class ID: its static node
//     under the console root, named from CCF_DISPLAY_NAME;
//   - expanding: MMCN_EXPAND, the children it inserts through
//     IConsoleNameSpace2 (one named by callback, one first with
//     SDI_FIRST), and the namespace extension's child;
//   - selecting: MMCN_ADD_IMAGES, MMCN_SHOW, the columns and the items it
//     inserts through IHeaderCtrl2 and IResultData, the list's text from
//     GetDisplayInfo, MMCN_SELECT and the verbs it enables;
//   - the context menu: its items with their insertion points, the
//     extension's, the verbs; a command run; a result item's own menu;
//   - the toolbar attached on selection, its buttons and a click;
//   - verbs: refresh, delete (the item removed), rename, sorting by a
//     column, a double click opening a node;
//   - the property sheet, applied, and MMCPropertyChangeNotify reaching
//     the snap-in as MMCN_PROPERTY_CHANGE;
//   - the console saved and loaded again, with the snap-in's own state.
// Exits with 1 on a failure.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <atlbase.h>
#include <atlcom.h>
#include <atlstr.h>
#include <atlsnap.h>
#include <prsht.h>
#include <shellapi.h>
#include <stdio.h>
#include <string>
#include <vector>
#include "mmctest.h"
#include "../apps/mmc/console.h"

CComModule _Module;

static int g_nFailures;
#define CHECK(cond)                                  \
  do {                                               \
    if (!(cond)) {                                   \
      printf("FAIL line %d: %s\n", __LINE__, #cond); \
      g_nFailures++;                                 \
    }                                                \
  } while (0)

static const GUID kFolderType = {0x5e0c1a10, 0x7d2b, 0x4c55, {0x9a, 0x61, 0x2b, 0x8e, 0x44, 0x10, 0x3c, 0x01}};
static const GUID kFileType = {0x5e0c1a11, 0x7d2b, 0x4c55, {0x9a, 0x61, 0x2b, 0x8e, 0x44, 0x10, 0x3c, 0x01}};
static const CLSID kSnapinClsid = {0x5e0c1a12, 0x7d2b, 0x4c55, {0x9a, 0x61, 0x2b, 0x8e, 0x44, 0x10, 0x3c, 0x01}};
static const CLSID kExtClsid = {0x5e0c1a13, 0x7d2b, 0x4c55, {0x9a, 0x61, 0x2b, 0x8e, 0x44, 0x10, 0x3c, 0x01}};
static const WCHAR kSnapinKey[] = L"Software\\Microsoft\\MMC\\SnapIns\\{5E0C1A12-7D2B-4C55-9A61-2B8E44103C01}";
static const WCHAR kExtSnapinKey[] = L"Software\\Microsoft\\MMC\\SnapIns\\{5E0C1A13-7D2B-4C55-9A61-2B8E44103C01}";
static const WCHAR kNodeTypeKey[] = L"Software\\Microsoft\\MMC\\NodeTypes\\{5E0C1A10-7D2B-4C55-9A61-2B8E44103C01}";

static std::vector<std::string> g_events;
static void Event(const std::string& s) { g_events.push_back(s); }
static bool Saw(const std::string& s) {
  for (const std::string& e : g_events)
    if (e == s) return true;
  return false;
}
static std::string Name(MMC_NOTIFY_TYPE e) {
  switch (e) {
    case MMCN_EXPAND: return "expand";
    case MMCN_SHOW: return "show";
    case MMCN_SELECT: return "select";
    case MMCN_ADD_IMAGES: return "add images";
    case MMCN_REFRESH: return "refresh";
    case MMCN_DELETE: return "delete";
    case MMCN_RENAME: return "rename";
    case MMCN_DBLCLICK: return "dblclick";
    case MMCN_COLUMN_CLICK: return "column click";
    case MMCN_PROPERTY_CHANGE: return "property change";
    case MMCN_VIEW_CHANGE: return "view change";
    default: {
      char sz[16];
      snprintf(sz, sizeof(sz), "%x", (unsigned)e);
      return sz;
    }
  }
}

// ---------------------------------------------------------------------
// The property page: it tells the console when it is applied.

class CNamePage : public CSnapInPropertyPageImpl<CNamePage> {
public:
  enum { IDD = IDD_PAGE };
  LONG_PTR m_handle;
  static int s_nApplied;
  explicit CNamePage(LONG_PTR handle) : CSnapInPropertyPageImpl<CNamePage>(_T("Name")), m_handle(handle) {}
  ~CNamePage() { MMCFreeNotifyHandle(m_handle); }
  BEGIN_MSG_MAP(CNamePage)
    MESSAGE_HANDLER(WM_INITDIALOG, OnInitDialog)
    CHAIN_MSG_MAP(CSnapInPropertyPageImpl<CNamePage>)
  END_MSG_MAP()
  LRESULT OnInitDialog(UINT, WPARAM, LPARAM, BOOL&) {
    SetDlgItemText(IDC_NAME, _T("Files"));
    SetModified(TRUE);
    return TRUE;
  }
  BOOL OnApply() {
    s_nApplied++;
    MMCPropertyChangeNotify(m_handle, 42);
    return TRUE;
  }
};
int CNamePage::s_nApplied;

// ---------------------------------------------------------------------
// The nodes: folders in the scope tree, files in the result list.

class CMmcSnapin;
class CMmcComponent;

class CFileNode : public CSnapInItemImpl<CFileNode> {
public:
  static const GUID* m_NODETYPE;
  static const OLECHAR* m_SZNODETYPE;
  static const OLECHAR* m_SZDISPLAY_NAME;
  static const CLSID* m_SNAPIN_CLASSID;
  CStringW m_strSize;
  CFileNode(LPCWSTR pszName, LPCWSTR pszSize) : m_strSize(pszSize) {
    m_bstrDisplayName = pszName;
    m_resultDataItem.nImage = 3;
    m_resultDataItem.lParam = (LPARAM)this;
  }
  LPOLESTR GetResultPaneColInfo(int nCol) {
    return nCol == 0 ? (LPOLESTR)m_bstrDisplayName : (LPOLESTR)(LPCWSTR)m_strSize;
  }
  STDMETHOD(Notify)(MMC_NOTIFY_TYPE event, LPARAM arg, LPARAM param, IComponentData* pComponentData,
                    IComponent* pComponent, DATA_OBJECT_TYPES type) override;
};
const GUID* CFileNode::m_NODETYPE = &kFileType;
const OLECHAR* CFileNode::m_SZNODETYPE = L"{5E0C1A11-7D2B-4C55-9A61-2B8E44103C01}";
const OLECHAR* CFileNode::m_SZDISPLAY_NAME = L"File";
const CLSID* CFileNode::m_SNAPIN_CLASSID = &kSnapinClsid;

class CFolderNode : public CSnapInItemImpl<CFolderNode> {
public:
  static const GUID* m_NODETYPE;
  static const OLECHAR* m_SZNODETYPE;
  static const OLECHAR* m_SZDISPLAY_NAME;
  static const CLSID* m_SNAPIN_CLASSID;
  std::vector<CFolderNode*> m_folders;
  std::vector<CFileNode*> m_files;
  bool m_bLeaf;
  CMmcSnapin* m_pSnapin;

  CFolderNode(LPCWSTR pszName, bool bLeaf, CMmcSnapin* pSnapin) : m_bLeaf(bLeaf), m_pSnapin(pSnapin) {
    m_bstrDisplayName = pszName;
    m_scopeDataItem.nImage = 1;
    m_scopeDataItem.nOpenImage = 2;
    m_scopeDataItem.cChildren = bLeaf ? 0 : 1;
    m_scopeDataItem.lParam = (LPARAM)this;
  }
  ~CFolderNode() {
    for (CFolderNode* p : m_folders) delete p;
    for (CFileNode* p : m_files) delete p;
  }
  SNAPINMENUID(IDR_FOLDERMENU)
  BEGIN_SNAPINTOOLBARID_MAP(CFolderNode)
    SNAPINTOOLBARID_ENTRY(IDR_FOLDERTOOLBAR)
  END_SNAPINTOOLBARID_MAP()
  BEGIN_SNAPINCOMMAND_MAP(CFolderNode, FALSE)
    SNAPINCOMMAND_ENTRY(ID_NEWFILE, OnNewFile)
    SNAPINCOMMAND_ENTRY(ID_TASK, OnTask)
    SNAPINCOMMAND_ENTRY(ID_SORT, OnSort)
  END_SNAPINCOMMAND_MAP()
  HRESULT OnNewFile(bool&, CSnapInObjectRootBase* pObj);
  HRESULT OnTask(bool&, CSnapInObjectRootBase*) {
    Event("task");
    return S_OK;
  }
  HRESULT OnSort(bool&, CSnapInObjectRootBase* pObj);
  BOOL UpdateToolbarButton(UINT, BYTE fsState) { return fsState == ENABLED; }
  void AddFile(IResultData* pResult, CFileNode* pFile) {
    RESULTDATAITEM rdi = {};
    rdi.mask = RDI_STR | RDI_PARAM | RDI_IMAGE;
    rdi.str = MMC_CALLBACK;
    rdi.nImage = 3;
    rdi.lParam = (LPARAM)pFile;
    pResult->InsertItem(&rdi);
  }
  STDMETHOD(Notify)(MMC_NOTIFY_TYPE event, LPARAM arg, LPARAM param, IComponentData* pComponentData,
                    IComponent* pComponent, DATA_OBJECT_TYPES type) override;
  STDMETHOD(QueryPagesFor)(DATA_OBJECT_TYPES type) override { return type == CCT_SCOPE ? S_OK : S_FALSE; }
  STDMETHOD(CreatePropertyPages)(LPPROPERTYSHEETCALLBACK lpProvider, LONG_PTR handle, IUnknown*,
                                 DATA_OBJECT_TYPES) override {
    CNamePage* pPage = new CNamePage(handle);
    return lpProvider->AddPage(pPage->Create());
  }
};
const GUID* CFolderNode::m_NODETYPE = &kFolderType;
const OLECHAR* CFolderNode::m_SZNODETYPE = L"{5E0C1A10-7D2B-4C55-9A61-2B8E44103C01}";
const OLECHAR* CFolderNode::m_SZDISPLAY_NAME = L"Files";
const CLSID* CFolderNode::m_SNAPIN_CLASSID = &kSnapinClsid;

class ATL_NO_VTABLE CMmcComponent : public CComObjectRootEx<CComSingleThreadModel>,
                                    public CSnapInObjectRoot<2, CMmcSnapin>,
                                    public IComponentImpl<CMmcComponent>,
                                    public IExtendContextMenuImpl<CMmcComponent>,
                                    public IExtendControlbarImpl<CMmcComponent>,
                                    public IExtendPropertySheetImpl<CMmcComponent> {
public:
  BEGIN_COM_MAP(CMmcComponent)
    COM_INTERFACE_ENTRY(IComponent)
    COM_INTERFACE_ENTRY(IExtendContextMenu)
    COM_INTERFACE_ENTRY(IExtendControlbar)
    COM_INTERFACE_ENTRY(IExtendPropertySheet)
  END_COM_MAP()
  // The property change a page reported (MMCN_PROPERTY_CHANGE comes with
  // no data object).
  STDMETHOD(Notify)(LPDATAOBJECT lpDataObject, MMC_NOTIFY_TYPE event, LPARAM arg, LPARAM param) override {
    if (event == MMCN_PROPERTY_CHANGE) {
      Event("component property change " + std::to_string((long)param));
      return S_OK;
    }
    return IComponentImpl<CMmcComponent>::Notify(lpDataObject, event, arg, param);
  }
};

static int g_nSnapins;

class ATL_NO_VTABLE CMmcSnapin : public CComObjectRootEx<CComSingleThreadModel>,
                                 public CSnapInObjectRoot<1, CMmcSnapin>,
                                 public IComponentDataImpl<CMmcSnapin, CMmcComponent>,
                                 public IExtendContextMenuImpl<CMmcSnapin>,
                                 public IExtendPropertySheetImpl<CMmcSnapin>,
                                 public IPersistStream {
public:
  CFolderNode m_root;
  DWORD m_nCounter;
  bool m_bDirty;
  CMmcSnapin() : m_root(L"Files", false, this), m_nCounter(0), m_bDirty(false) {
    m_pNode = &m_root;
    g_nSnapins++;
  }
  ~CMmcSnapin() { g_nSnapins--; }
  BEGIN_COM_MAP(CMmcSnapin)
    COM_INTERFACE_ENTRY(IComponentData)
    COM_INTERFACE_ENTRY(IExtendContextMenu)
    COM_INTERFACE_ENTRY(IExtendPropertySheet)
    COM_INTERFACE_ENTRY(IPersistStream)
  END_COM_MAP()
  STDMETHOD(Notify)(LPDATAOBJECT lpDataObject, MMC_NOTIFY_TYPE event, LPARAM arg, LPARAM param) override {
    if (event == MMCN_PROPERTY_CHANGE) {
      Event("data property change " + std::to_string((long)param));
      return S_OK;
    }
    return IComponentDataImpl<CMmcSnapin, CMmcComponent>::Notify(lpDataObject, event, arg, param);
  }
  STDMETHOD(GetClassID)(CLSID* p) override {
    *p = kSnapinClsid;
    return S_OK;
  }
  STDMETHOD(IsDirty)() override { return m_bDirty ? S_OK : S_FALSE; }
  STDMETHOD(Load)(IStream* p) override {
    Event("load");
    return p->Read(&m_nCounter, sizeof(m_nCounter), NULL);
  }
  STDMETHOD(Save)(IStream* p, BOOL bClear) override {
    if (bClear) m_bDirty = false;
    return p->Write(&m_nCounter, sizeof(m_nCounter), NULL);
  }
  STDMETHOD(GetSizeMax)(ULARGE_INTEGER* p) override {
    p->QuadPart = sizeof(m_nCounter);
    return S_OK;
  }
};

// The scope pane's IConsoleNameSpace, from the component data's console.
static CComQIPtr<IConsoleNameSpace2> NameSpace(IComponentData* pData) {
  CMmcSnapin* p = static_cast<CMmcSnapin*>(pData);
  return CComQIPtr<IConsoleNameSpace2>(p->m_spConsole);
}

STDMETHODIMP CFolderNode::Notify(MMC_NOTIFY_TYPE event, LPARAM arg, LPARAM param, IComponentData* pComponentData,
                             IComponent* pComponent, DATA_OBJECT_TYPES) {
  Event(Name(event) + " " + CStringA(m_bstrDisplayName).GetString() + (pComponent ? " component" : " data"));
  switch (event) {
    case MMCN_EXPAND: {
      if (!arg || m_bLeaf || !pComponentData) return S_OK;
      CComQIPtr<IConsoleNameSpace2> spNs = NameSpace(pComponentData);
      if (!spNs) return E_UNEXPECTED;
      if (m_folders.empty()) {
        m_folders.push_back(new CFolderNode(L"Alpha", true, m_pSnapin));
        m_folders.push_back(new CFolderNode(L"Beta", true, m_pSnapin));
        m_folders[0]->m_files.push_back(new CFileNode(L"zeta.txt", L"30"));
        m_folders[0]->m_files.push_back(new CFileNode(L"eta.txt", L"10"));
        m_folders[0]->m_files.push_back(new CFileNode(L"theta.txt", L"20"));
      }
      // Beta first, then Alpha before it with SDI_FIRST; Alpha's name
      // comes by callback.
      SCOPEDATAITEM sdi = {};
      sdi.mask = SDI_STR | SDI_PARAM | SDI_IMAGE | SDI_OPENIMAGE | SDI_CHILDREN;
      sdi.displayname = (LPOLESTR)L"Beta";
      sdi.nImage = 1;
      sdi.nOpenImage = 2;
      sdi.cChildren = 0;
      sdi.lParam = (LPARAM)m_folders[1];
      sdi.relativeID = (HSCOPEITEM)param;
      HRESULT hr = spNs->InsertItem(&sdi);
      CHECK(hr == S_OK && sdi.ID != 0);
      sdi.mask |= SDI_FIRST;
      sdi.displayname = MMC_CALLBACK;
      sdi.lParam = (LPARAM)m_folders[0];
      hr = spNs->InsertItem(&sdi);
      CHECK(hr == S_OK && sdi.ID != 0);
      return S_OK;
    }
    case MMCN_SHOW: {
      if (!arg || !pComponent) return S_OK;
      CMmcComponent* pC = static_cast<CMmcComponent*>(pComponent);
      CComQIPtr<IHeaderCtrl2> spHeader(pC->m_spConsole);
      CComQIPtr<IResultData> spResult(pC->m_spConsole);
      if (!spHeader || !spResult) return E_UNEXPECTED;
      spHeader->InsertColumn(0, L"Name", LVCFMT_LEFT, 160);
      spHeader->InsertColumn(1, L"Size", LVCFMT_RIGHT, 60);
      for (CFileNode* f : m_files) AddFile(spResult, f);
      spResult->SetDescBarText((LPOLESTR)L"The files");
      return S_OK;
    }
    case MMCN_SELECT: {
      if (!pComponent || !HIWORD(arg)) return S_OK;
      CComPtr<IConsoleVerb> spVerb;
      static_cast<CMmcComponent*>(pComponent)->m_spConsole->QueryConsoleVerb(&spVerb);
      if (!spVerb) return E_UNEXPECTED;
      spVerb->SetVerbState(MMC_VERB_REFRESH, ENABLED, TRUE);
      spVerb->SetVerbState(MMC_VERB_PROPERTIES, ENABLED, TRUE);
      spVerb->SetVerbState(MMC_VERB_RENAME, ENABLED, TRUE);
      spVerb->SetDefaultVerb(MMC_VERB_OPEN);
      return S_OK;
    }
    case MMCN_RENAME:
      if (param) m_bstrDisplayName = (LPCOLESTR)param;
      return S_OK;
    case MMCN_DBLCLICK: return S_FALSE;  // the console opens the node
    case MMCN_REFRESH:
    case MMCN_ADD_IMAGES:
    default: return S_OK;
  }
}

HRESULT CFolderNode::OnNewFile(bool&, CSnapInObjectRootBase* pObj) {
  Event("new file");
  CFileNode* pFile = new CFileNode(L"new.txt", L"0");
  m_files.push_back(pFile);
  if (pObj->m_nType == 2) {
    CComQIPtr<IResultData> spResult(static_cast<CMmcComponent*>(pObj)->m_spConsole);
    if (spResult) AddFile(spResult, pFile);
  } else {
    CComQIPtr<IResultData> spResult(static_cast<CMmcSnapin*>(pObj)->m_spConsole);
    if (spResult) AddFile(spResult, pFile);
  }
  return S_OK;
}

HRESULT CFolderNode::OnSort(bool&, CSnapInObjectRootBase* pObj) {
  Event("sort");
  CComPtr<IConsole> spConsole = pObj->m_nType == 2 ? static_cast<CMmcComponent*>(pObj)->m_spConsole
                                                   : static_cast<CMmcSnapin*>(pObj)->m_spConsole;
  CComQIPtr<IResultData> spResult(spConsole);
  return spResult ? spResult->Sort(1, 0, 0) : E_UNEXPECTED;
}

// A file: deleted from its folder (and the list) on MMCN_DELETE.
static CFolderNode* g_pShown;
STDMETHODIMP CFileNode::Notify(MMC_NOTIFY_TYPE event, LPARAM arg, LPARAM param, IComponentData*, IComponent* pComponent,
                           DATA_OBJECT_TYPES) {
  Event(Name(event) + " " + CStringA(m_bstrDisplayName).GetString());
  if (event == MMCN_SELECT && HIWORD(arg) && pComponent) {
    CComPtr<IConsoleVerb> spVerb;
    static_cast<CMmcComponent*>(pComponent)->m_spConsole->QueryConsoleVerb(&spVerb);
    spVerb->SetVerbState(MMC_VERB_DELETE, ENABLED, TRUE);
    spVerb->SetVerbState(MMC_VERB_RENAME, ENABLED, TRUE);
    spVerb->SetVerbState(MMC_VERB_REFRESH, ENABLED, TRUE);
  }
  if (event == MMCN_DELETE && pComponent) {
    CComQIPtr<IResultData> spResult(static_cast<CMmcComponent*>(pComponent)->m_spConsole);
    HRESULTITEM id = 0;
    if (spResult && SUCCEEDED(spResult->FindItemByLParam((LPARAM)this, &id))) spResult->DeleteItem(id, 0);
    if (g_pShown) {
      auto& v = g_pShown->m_files;
      for (size_t i = 0; i < v.size(); i++)
        if (v[i] == this) {
          v.erase(v.begin() + i);
          delete this;
          break;
        }
    }
  }
  if (event == MMCN_RENAME && arg == 0) {
    // (arg is TRUE when MMC asks first; the console renames at once.)
    Event("rename file");
    m_bstrDisplayName = (LPOLESTR)param;
  }
  return S_OK;
}

// ---------------------------------------------------------------------
// The namespace extension: a child of its own under each folder.

class CExtFolder : public CSnapInItemImpl<CExtFolder> {
public:
  static const GUID* m_NODETYPE;
  static const OLECHAR* m_SZNODETYPE;
  static const OLECHAR* m_SZDISPLAY_NAME;
  static const CLSID* m_SNAPIN_CLASSID;
  CExtFolder() {
    m_bstrDisplayName = L"Extra";
    m_scopeDataItem.cChildren = 0;
    m_scopeDataItem.lParam = (LPARAM)this;
  }
};
static const GUID kExtFolderType = {0x5e0c1a14, 0x7d2b, 0x4c55, {0x9a, 0x61, 0x2b, 0x8e, 0x44, 0x10, 0x3c, 0x01}};
const GUID* CExtFolder::m_NODETYPE = &kExtFolderType;
const OLECHAR* CExtFolder::m_SZNODETYPE = L"{5E0C1A14-7D2B-4C55-9A61-2B8E44103C01}";
const OLECHAR* CExtFolder::m_SZDISPLAY_NAME = L"Extra";
const CLSID* CExtFolder::m_SNAPIN_CLASSID = &kExtClsid;

class CExtOfFolder : public CSnapInItemImpl<CExtOfFolder, TRUE> {
public:
  static const GUID* m_NODETYPE;
  static const OLECHAR* m_SZNODETYPE;
  static const OLECHAR* m_SZDISPLAY_NAME;
  static const CLSID* m_SNAPIN_CLASSID;
  CExtFolder m_extra;
  STDMETHOD(Notify)(MMC_NOTIFY_TYPE event, LPARAM arg, LPARAM param, IComponentData* pComponentData,
                    IComponent*, DATA_OBJECT_TYPES) override;
};
const GUID* CExtOfFolder::m_NODETYPE = &kFolderType;
const OLECHAR* CExtOfFolder::m_SZNODETYPE = L"{5E0C1A10-7D2B-4C55-9A61-2B8E44103C01}";
const OLECHAR* CExtOfFolder::m_SZDISPLAY_NAME = L"Files";
const CLSID* CExtOfFolder::m_SNAPIN_CLASSID = &kExtClsid;

class CMmcExtension;
class ATL_NO_VTABLE CMmcExtComponent : public CComObjectRootEx<CComSingleThreadModel>,
                                       public CSnapInObjectRoot<2, CMmcExtension>,
                                       public IComponentImpl<CMmcExtComponent> {
public:
  BEGIN_COM_MAP(CMmcExtComponent)
    COM_INTERFACE_ENTRY(IComponent)
  END_COM_MAP()
};

class ATL_NO_VTABLE CMmcExtension : public CComObjectRootEx<CComSingleThreadModel>,
                                    public CSnapInObjectRoot<1, CMmcExtension>,
                                    public IComponentDataImpl<CMmcExtension, CMmcExtComponent> {
public:
  CExtFolder m_none;
  CMmcExtension() { m_pNode = &m_none; }
  EXTENSION_SNAPIN_DATACLASS(CExtOfFolder)
  BEGIN_EXTENSION_SNAPIN_NODEINFO_MAP(CMmcExtension)
    EXTENSION_SNAPIN_NODEINFO_ENTRY(CExtOfFolder)
  END_EXTENSION_SNAPIN_NODEINFO_MAP()
  BEGIN_COM_MAP(CMmcExtension)
    COM_INTERFACE_ENTRY(IComponentData)
  END_COM_MAP()
};

STDMETHODIMP CExtOfFolder::Notify(MMC_NOTIFY_TYPE event, LPARAM arg, LPARAM param, IComponentData* pComponentData,
                                  IComponent*, DATA_OBJECT_TYPES) {
  Event("extension " + Name(event));
  if (event != MMCN_EXPAND || !arg || !pComponentData) return S_OK;
  CComQIPtr<IConsoleNameSpace> spNs(static_cast<CMmcExtension*>(pComponentData)->m_spConsole);
  if (!spNs) return E_UNEXPECTED;
  SCOPEDATAITEM sdi = {};
  sdi.mask = SDI_STR | SDI_PARAM | SDI_CHILDREN;
  sdi.displayname = (LPOLESTR)L"Extra";
  sdi.lParam = (LPARAM)&m_extra;
  sdi.relativeID = (HSCOPEITEM)param;
  return spNs->InsertItem(&sdi);
}

// ---------------------------------------------------------------------
// Class objects, so that the console makes the snap-ins by class ID.

template <class T>
class ATL_NO_VTABLE CFactory : public CComObjectRootEx<CComSingleThreadModel>, public IClassFactory {
public:
  BEGIN_COM_MAP(CFactory)
    COM_INTERFACE_ENTRY(IClassFactory)
  END_COM_MAP()
  STDMETHOD(CreateInstance)(IUnknown* pOuter, REFIID riid, void** ppv) override {
    if (pOuter) return CLASS_E_NOAGGREGATION;
    CComObject<T>* p = NULL;
    HRESULT hr = CComObject<T>::CreateInstance(&p);
    if (FAILED(hr)) return hr;
    p->AddRef();
    hr = p->QueryInterface(riid, ppv);
    p->Release();
    return hr;
  }
  STDMETHOD(LockServer)(BOOL) override { return S_OK; }
};

template <class T>
static DWORD RegisterFactory(REFCLSID clsid) {
  CComObject<CFactory<T> >* p = NULL;
  CComObject<CFactory<T> >::CreateInstance(&p);
  CComPtr<IUnknown> sp(p->GetUnknown());
  DWORD dw = 0;
  HRESULT hr = CoRegisterClassObject(clsid, sp, CLSCTX_INPROC_SERVER, REGCLS_MULTIPLEUSE, &dw);
  CHECK(hr == S_OK);
  return dw;
}

static void SetKey(LPCWSTR pszKey, LPCWSTR pszValue, LPCWSTR pszData) {
  HKEY h = NULL;
  CHECK(RegCreateKeyExW(HKEY_LOCAL_MACHINE, pszKey, 0, NULL, 0, KEY_WRITE, NULL, &h, NULL) == ERROR_SUCCESS);
  if (pszData)
    RegSetValueExW(h, pszValue, 0, REG_SZ, (const BYTE*)pszData, (DWORD)((wcslen(pszData) + 1) * sizeof(WCHAR)));
  RegCloseKey(h);
}

// ---------------------------------------------------------------------
// The frame: its messages go to the console.

static void DeleteTree(HKEY hRoot, LPCWSTR pszKey) {
  HKEY h;
  if (RegOpenKeyExW(hRoot, pszKey, 0, KEY_ALL_ACCESS, &h) != ERROR_SUCCESS) return;
  WCHAR sz[256];
  while (RegEnumKeyW(h, 0, sz, 256) == ERROR_SUCCESS) DeleteTree(h, sz);
  RegCloseKey(h);
  RegDeleteKeyW(hRoot, pszKey);
}

static mmc::Console* g_pConsole;
static LRESULT CALLBACK FrameProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
  LRESULT lr = 0;
  if (g_pConsole && g_pConsole->Main()) {
    if (msg == WM_NOTIFY && g_pConsole->OnNotify((NMHDR*)lp, &lr)) return lr;
    if (g_pConsole->OnMessage(msg, wp, lp, &lr)) return lr;
  }
  return DefWindowProcW(hwnd, msg, wp, lp);
}

static void Pump() {
  MSG msg;
  while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
}

static std::wstring TreeText(HWND hTree, HTREEITEM h) {
  WCHAR sz[128] = L"";
  TVITEMW it = {};
  it.mask = TVIF_TEXT;
  it.hItem = h;
  it.pszText = sz;
  it.cchTextMax = 128;
  SendMessageW(hTree, TVM_GETITEMW, 0, (LPARAM)&it);
  return sz;
}

static std::wstring ListText(HWND hList, int i, int col) {
  WCHAR sz[128] = L"";
  LVITEMW it = {};
  it.iSubItem = col;
  it.pszText = sz;
  it.cchTextMax = 128;
  SendMessageW(hList, LVM_GETITEMTEXTW, i, (LPARAM)&it);
  return sz;
}

static const mmc::MenuItem* FindItem(const std::vector<mmc::MenuItem>& v, LPCWSTR psz) {
  for (const mmc::MenuItem& m : v)
    if (m.name == psz) return &m;
  return NULL;
}

int main() {
  // The console's command line, split as on Windows.
  int argc = 0;
  LPWSTR* argv = CommandLineToArgvW(L"\"C:\\Program Files\\mmc.exe\" a\\\\\"b c\" \\\"q\\x \"\"", &argc);
  CHECK(argv && argc == 4);
  if (argv && argc == 4) {
    CHECK(wcscmp(argv[0], L"C:\\Program Files\\mmc.exe") == 0);
    CHECK(wcscmp(argv[1], L"a\\b c") == 0);
    CHECK(wcscmp(argv[2], L"\"q\\x") == 0);
    CHECK(wcscmp(argv[3], L"") == 0 && argv[4] == NULL);
  }
  LocalFree(argv);
  argv = CommandLineToArgvW(L"", &argc);
  CHECK(argv && argc == 1 && argv[0][0] != 0);
  LocalFree(argv);
  CHECK(SUCCEEDED(CoInitialize(NULL)));
  _Module.Init(NULL, GetModuleHandle(NULL));
  INITCOMMONCONTROLSEX icc = {sizeof(icc), ICC_TREEVIEW_CLASSES | ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES};
  InitCommonControlsEx(&icc);

  // The registration a snap-in's DllRegisterServer writes.
  SetKey(kSnapinKey, L"NameString", L"Test Files");
  SetKey((std::wstring(kSnapinKey) + L"\\StandAlone").c_str(), NULL, NULL);
  SetKey(kExtSnapinKey, L"NameString", L"Test Extension");
  SetKey((std::wstring(kNodeTypeKey) + L"\\Extensions\\NameSpace").c_str(),
         L"{5E0C1A13-7D2B-4C55-9A61-2B8E44103C01}", L"Test Extension");
  DWORD dwSnapin = RegisterFactory<CMmcSnapin>(kSnapinClsid);
  DWORD dwExt = RegisterFactory<CMmcExtension>(kExtClsid);
  bool bFound = false, bExtStandalone = true;
  for (const mmc::Console::Registered& r : mmc::Console::RegisteredSnapins()) {
    if (InlineIsEqualGUID(r.clsid, kSnapinClsid)) bFound = r.name == L"Test Files" && r.standalone;
    if (InlineIsEqualGUID(r.clsid, kExtClsid)) bExtStandalone = r.standalone;
  }
  CHECK(bFound && !bExtStandalone);

  WNDCLASSW wc = {};
  wc.lpfnWndProc = FrameProc;
  wc.hInstance = GetModuleHandle(NULL);
  wc.lpszClassName = L"MmcTestFrame";
  RegisterClassW(&wc);
  HWND hFrame = CreateWindowExW(0, L"MmcTestFrame", L"mmctest", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, 0, 0, 640,
                                480, NULL, NULL, wc.hInstance, NULL);
  HWND hBars = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE, 0, 0, 640, 28, hFrame, NULL, NULL, NULL);
  HWND hTree = CreateWindowExW(0, WC_TREEVIEWW, L"", WS_CHILD | WS_VISIBLE | TVS_HASBUTTONS | TVS_EDITLABELS, 0, 28,
                               200, 400, hFrame, (HMENU)10, NULL, NULL);
  HWND hList = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_EDITLABELS, 204, 28,
                               430, 400, hFrame, (HMENU)11, NULL, NULL);
  HWND hStatus = CreateWindowExW(0, STATUSCLASSNAMEW, L"", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hFrame, NULL, NULL, NULL);
  ShowWindow(hFrame, SW_SHOW);
  {
    mmc::Console console;
    g_pConsole = &console;
    console.Attach(hFrame, hTree, hList, hBars, hStatus);
    console.Select(console.Root());
    CHECK(TreeText(hTree, console.Root()->hti) == L"Console Root");

    // Added by class ID: its static node under the root.
    mmc::Snapin* pSnapin = NULL;
    CHECK(console.AddSnapin(kSnapinClsid, &pSnapin) == S_OK && pSnapin != NULL);
    CHECK(g_nSnapins == 1);
    CHECK(console.Root()->children.size() == 1);
    mmc::ScopeItem* pRoot = console.Root()->children.empty() ? NULL : console.Root()->children[0].get();
    CHECK(pRoot && pRoot->isStatic && pRoot->owner == pSnapin && pRoot->name == L"Files");
    CHECK(pSnapin && pSnapin->name == L"Test Files");
    CHECK(pRoot && TreeText(hTree, pRoot->hti) == L"Files");
    // The root's list shows its child.
    CHECK(ListView_GetItemCount(hList) == 1 && ListText(hList, 0, 0) == L"Files");
    if (!pRoot) return 1;

    // Expanded: Alpha (first, by callback) and Beta, and the extension's
    // Extra.
    g_events.clear();
    CHECK(console.Expand(pRoot) == S_OK);
    CHECK(Saw("expand Files data"));
    CHECK(Saw("extension expand"));
    CHECK(pRoot->children.size() == 3);
    if (pRoot->children.size() == 3) {
      CHECK(pRoot->children[0]->nameCallback && console.DisplayName(pRoot->children[0].get()) == L"Alpha");
      CHECK(pRoot->children[1]->name == L"Beta");
      CHECK(pRoot->children[2]->name == L"Extra" && pRoot->children[2]->owner != pSnapin &&
            pRoot->children[2]->owner->extension);
      HTREEITEM h = TreeView_GetChild(hTree, pRoot->hti);
      CHECK(TreeText(hTree, h) == L"Alpha");
      CHECK(TreeText(hTree, TreeView_GetNextSibling(hTree, h)) == L"Beta");
    }
    CHECK(console.Expand(pRoot) == S_OK);  // once only
    g_events.clear();

    // Selected: its children and its files in the list.
    mmc::ScopeItem* pAlpha = pRoot->children[0].get();
    g_pShown = (CFolderNode*)pAlpha->lParam;
    CHECK(console.Select(pAlpha) == S_OK && console.Selected() == pAlpha);
    CHECK(Saw("add images Alpha component"));
    CHECK(Saw("show Alpha component"));
    CHECK(Saw("select Alpha component"));
    // (The extension extends every folder: its node, listed first.)
    CHECK(pAlpha->children.size() == 1 && pAlpha->children[0]->name == L"Extra");
    CHECK(ListView_GetItemCount(hList) == 4 && ListText(hList, 0, 0) == L"Extra");
    CHECK(Header_GetItemCount(ListView_GetHeader(hList)) == 2);
    CHECK(ListText(hList, 1, 0) == L"zeta.txt" && ListText(hList, 1, 1) == L"30");
    CHECK(ListText(hList, 3, 0) == L"theta.txt");
    CHECK(console.DescBarText() == L"The files");
    CHECK(console.VerbEnabled(MMC_VERB_REFRESH) && console.VerbEnabled(MMC_VERB_PROPERTIES));
    CHECK(!console.VerbEnabled(MMC_VERB_DELETE));
    CHECK((HTREEITEM)SendMessageW(hTree, TVM_GETNEXTITEM, TVGN_CARET, 0) == pAlpha->hti);

    // The toolbar, attached as the node is selected.
    CHECK(console.AttachedToolbars().size() == 1);
    if (console.AttachedToolbars().size() == 1) {
      mmc::ToolbarSite* pBar = console.AttachedToolbars()[0];
      CHECK(pBar->m_buttons.size() == 2 && pBar->m_buttons[0].idCommand == ID_NEWFILE);
      CHECK(pBar->m_hwnd != NULL && IsWindowVisible(pBar->m_hwnd));
      CHECK(SendMessageW(pBar->m_hwnd, TB_BUTTONCOUNT, 0, 0) == 2);
      CHECK(pBar->m_buttons.size() == 2 && pBar->m_buttons[1].tip == L"Do the task");
      g_events.clear();
      CHECK(console.ToolbarCommand(pBar, ID_TASK) == S_OK && Saw("task"));
    }

    // The context menu of the node: its items where they go, the verbs.
    mmc::Console::Target t = console.Current();
    CHECK(t.scope == pAlpha && t.type == CCT_SCOPE);
    std::vector<mmc::MenuItem> items = console.MenuItems(t);
    const mmc::MenuItem* pSort = FindItem(items, L"&Sort");
    const mmc::MenuItem* pNew = FindItem(items, L"&File");
    const mmc::MenuItem* pProps = FindItem(items, L"P&roperties");
    CHECK(pSort && pSort->lInsertionPointID == CCM_INSERTIONPOINTID_PRIMARY_TOP && pSort->status == L"Sorts the files");
    CHECK(pNew && pNew->lInsertionPointID == CCM_INSERTIONPOINTID_PRIMARY_NEW);
    CHECK(FindItem(items, L"&Task") != NULL && FindItem(items, L"Re&fresh") != NULL);
    CHECK(pProps && pProps->owner == NULL);
    CHECK(FindItem(items, L"&Delete") == NULL);
    g_events.clear();
    if (pNew) CHECK(console.MenuCommand(t, *pNew) == S_OK && Saw("new file"));
    CHECK(ListView_GetItemCount(hList) == 5 && ListText(hList, 4, 0) == L"new.txt");
    if (pSort) CHECK(console.MenuCommand(t, *pSort) == S_OK && Saw("sort"));
    // By the size column: 0, 10, 20, 30, after the node.
    CHECK(ListText(hList, 0, 0) == L"Extra");
    CHECK(ListText(hList, 1, 0) == L"new.txt" && ListText(hList, 2, 0) == L"eta.txt");
    CHECK(ListText(hList, 4, 0) == L"zeta.txt");
    const mmc::MenuItem* pRefresh = FindItem(items, L"Re&fresh");
    g_events.clear();
    if (pRefresh) CHECK(console.MenuCommand(t, *pRefresh) == S_OK && Saw("refresh Alpha component"));

    // A file selected: its verbs; deleted.
    g_events.clear();
    mmc::ResultItem* pEta = console.ResultAt(2);
    CHECK(pEta && console.SelectResult(pEta) == S_OK);
    CHECK(Saw("select eta.txt"));
    CHECK(console.VerbEnabled(MMC_VERB_DELETE) && !console.VerbEnabled(MMC_VERB_PROPERTIES));
    t = console.Current();
    CHECK(t.result == pEta && t.type == CCT_RESULT);
    // The file's menu has the component's items (none) and its verbs.
    items = console.MenuItems(t);
    CHECK(FindItem(items, L"&Delete") != NULL && FindItem(items, L"&Sort") == NULL);
    CHECK(console.RunVerb(t, MMC_VERB_DELETE) == S_OK);
    CHECK(Saw("delete eta.txt"));
    CHECK(ListView_GetItemCount(hList) == 4 && ListText(hList, 2, 0) == L"theta.txt");
    // Renamed.
    mmc::ResultItem* pZeta = console.ResultAt(3);
    CHECK(pZeta && console.SelectResult(pZeta) == S_OK);
    CHECK(console.Rename(console.Current(), L"omega.txt") == S_OK);
    CHECK(ListText(hList, 3, 0) == L"omega.txt");
    // Sorted by a column click (the snap-in leaves it to the console).
    NMLISTVIEW nm = {};
    nm.hdr.hwndFrom = hList;
    nm.hdr.code = LVN_COLUMNCLICK;
    nm.iSubItem = 0;
    SendMessageW(hFrame, WM_NOTIFY, 11, (LPARAM)&nm);
    CHECK(ListText(hList, 1, 0) == L"new.txt" && ListText(hList, 2, 0) == L"omega.txt");
    // Again: the other way (the scope node still first).
    SendMessageW(hFrame, WM_NOTIFY, 11, (LPARAM)&nm);
    CHECK(ListText(hList, 0, 0) == L"Extra" && ListText(hList, 1, 0) == L"theta.txt");
    CHECK(ListText(hList, 3, 0) == L"new.txt");

    // The root's property sheet, applied: the change reaches the snap-in.
    CHECK(console.Select(pRoot) == S_OK);
    // (The root's list: its three children.)
    CHECK(ListView_GetItemCount(hList) == 3 && ListText(hList, 0, 0) == L"Alpha");
    HWND hSheet = NULL;
    g_events.clear();
    CHECK(console.Properties(console.Current(), &hSheet) == S_OK && hSheet != NULL);
    if (hSheet) {
      HWND hPage = PropSheet_GetCurrentPageHwnd(hSheet);
      WCHAR sz[32] = L"";
      GetDlgItemTextW(hPage, IDC_NAME, sz, 32);
      CHECK(wcscmp(sz, L"Files") == 0);
      PropSheet_PressButton(hSheet, PSBTN_OK);
      for (int i = 0; i < 50 && !Saw("component property change 42"); i++) {
        Pump();
        Sleep(10);
      }
      CHECK(CNamePage::s_nApplied == 1);
      CHECK(Saw("component property change 42") && Saw("data property change 42"));
      DestroyWindow(hSheet);
      Pump();
    }

    // A double click on a child in the root's list opens it.
    mmc::ResultItem* pBeta = console.ResultAt(1);
    CHECK(pBeta && pBeta->bScopeItem);
    CHECK(console.OpenResult(pBeta) == S_OK && console.Selected() == pRoot->children[1].get());

    // Saved and loaded again: the snap-in's state comes back.
    static_cast<CMmcSnapin*>(pSnapin->data.p)->m_nCounter = 1234;
    static_cast<CMmcSnapin*>(pSnapin->data.p)->m_bDirty = true;
    CHECK(console.Dirty());
    WCHAR szTemp[MAX_PATH], szFile[MAX_PATH];
    GetTempPathW(MAX_PATH, szTemp);
    GetTempFileNameW(szTemp, L"msc", 0, szFile);
    CHECK(console.Save(szFile) == S_OK);
    CHECK(!console.Dirty());
    g_events.clear();
    CHECK(console.Load(szFile) == S_OK);
    CHECK(Saw("load"));
    CHECK(g_nSnapins == 1 && console.Snapins().size() == 1);
    CHECK(console.Snapins().size() == 1 &&
          static_cast<CMmcSnapin*>(console.Snapins()[0]->data.p)->m_nCounter == 1234);
    CHECK(console.Root()->children.size() == 1 && TreeText(hTree, console.Root()->children[0]->hti) == L"Files");
    DeleteFileW(szFile);
    CHECK(console.Load(L"/nonexistent/console.msc") != S_OK);

    // Removed: its node goes.
    CHECK(console.RemoveSnapin(console.Snapins()[0].get()) == S_OK);
    CHECK(console.Root()->children.empty() && TreeView_GetChild(hTree, console.Root()->hti) == NULL);
    {
      // (No button left on the root.)
      TVITEMW it = {};
      it.mask = TVIF_CHILDREN;
      it.hItem = console.Root()->hti;
      CHECK(TreeView_GetItem(hTree, &it) && it.cChildren == 0);
    }
    console.RemoveAll();
    console.Detach();
    g_pConsole = NULL;
  }
  Pump();
  CHECK(g_nSnapins == 0);
  DestroyWindow(hFrame);
  CoRevokeClassObject(dwSnapin);
  CoRevokeClassObject(dwExt);
  DeleteTree(HKEY_LOCAL_MACHINE, kSnapinKey);
  DeleteTree(HKEY_LOCAL_MACHINE, kExtSnapinKey);
  DeleteTree(HKEY_LOCAL_MACHINE, kNodeTypeKey);
  CoUninitialize();
  if (g_nFailures) {
    printf("FAIL: %d failure(s)\n", g_nFailures);
    return 1;
  }
  printf("ok\n");
  return 0;
}
