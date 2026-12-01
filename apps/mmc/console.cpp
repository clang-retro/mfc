// console.cpp - the management console's node manager (console.h).
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "console.h"

#include <algorithm>
#include <stdio.h>

namespace mmc {

namespace {

const WCHAR kSnapinsKey[] = L"Software\\Microsoft\\MMC\\SnapIns";
const WCHAR kNodeTypesKey[] = L"Software\\Microsoft\\MMC\\NodeTypes";
const char kFileMagic[] = "clang-retro console 1";

std::wstring GuidString(REFGUID g) {
  WCHAR sz[40] = L"";
  StringFromGUID2(g, sz, 40);
  return sz;
}

CLIPFORMAT Format(LPCWSTR psz) { return (CLIPFORMAT)RegisterClipboardFormatW(psz); }

std::wstring RegString(HKEY hKey, LPCWSTR pszValue) {
  WCHAR sz[512] = L"";
  DWORD cb = sizeof(sz) - sizeof(WCHAR), type = 0;
  if (RegQueryValueExW(hKey, pszValue, NULL, &type, (BYTE*)sz, &cb) != ERROR_SUCCESS || type != REG_SZ) return L"";
  sz[cb / sizeof(WCHAR)] = 0;
  return sz;
}

int VerbIndex(MMC_CONSOLE_VERB v) { return (int)v - (int)MMC_VERB_FIRST; }
bool ValidVerb(MMC_CONSOLE_VERB v) { return v >= MMC_VERB_FIRST && v <= MMC_VERB_LAST; }

const struct {
  MMC_CONSOLE_VERB verb;
  const WCHAR* name;
} kVerbs[] = {
    {MMC_VERB_OPEN, L"&Open"},       {MMC_VERB_CUT, L"Cu&t"},          {MMC_VERB_COPY, L"&Copy"},
    {MMC_VERB_PASTE, L"&Paste"},     {MMC_VERB_DELETE, L"&Delete"},    {MMC_VERB_RENAME, L"Rena&me"},
    {MMC_VERB_REFRESH, L"Re&fresh"}, {MMC_VERB_PRINT, L"P&rint"},      {MMC_VERB_PROPERTIES, L"P&roperties"},
};

}  // namespace

// ---------------------------------------------------------------------
// The console.

Console::Console() {
  m_root.name = L"Console Root";
  m_root.isStatic = true;
  m_root.expandedOnce = true;
  ResetVerbs();
  m_msgChange = RegisterWindowMessageW(WINPORT_MMC_PROPERTY_CHANGE);
  m_msgFree = RegisterWindowMessageW(WINPORT_MMC_FREE_NOTIFY);
  m_msgHelp = RegisterWindowMessageW(WINPORT_MMC_PROPERTY_HELP);
}

Console::~Console() {
  RemoveAll();
  Detach();
}

void Console::Attach(HWND hwndMain, HWND hwndTree, HWND hwndList, HWND hwndToolbarHost, HWND hwndStatus) {
  m_hwndMain = hwndMain;
  m_hwndTree = hwndTree;
  m_hwndList = hwndList;
  m_hwndToolbarHost = hwndToolbarHost;
  m_hwndStatus = hwndStatus;
  int cx = GetSystemMetrics(SM_CXSMICON), cy = GetSystemMetrics(SM_CYSMICON);
  int cxl = GetSystemMetrics(SM_CXICON), cyl = GetSystemMetrics(SM_CYICON);
  m_scopeSmall = ImageList_Create(cx, cy, ILC_COLOR32 | ILC_MASK, 8, 8);
  m_scopeLarge = ImageList_Create(cxl, cyl, ILC_COLOR32 | ILC_MASK, 8, 8);
  m_resultSmall = ImageList_Create(cx, cy, ILC_COLOR32 | ILC_MASK, 8, 8);
  m_resultLarge = ImageList_Create(cxl, cyl, ILC_COLOR32 | ILC_MASK, 8, 8);
  if (m_hwndTree) {
    TreeView_SetImageList(m_hwndTree, m_scopeSmall, TVSIL_NORMAL);
    TVINSERTSTRUCTW tvi = {};
    tvi.hParent = TVI_ROOT;
    tvi.hInsertAfter = TVI_LAST;
    tvi.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_CHILDREN;
    tvi.item.pszText = LPSTR_TEXTCALLBACKW;
    tvi.item.cChildren = 0;  // (one when a snap-in is added)
    tvi.item.lParam = (LPARAM)&m_root;
    m_root.hti = (HTREEITEM)SendMessageW(m_hwndTree, TVM_INSERTITEMW, 0, (LPARAM)&tvi);
  }
  if (m_hwndList) {
    ListView_SetImageList(m_hwndList, m_resultSmall, LVSIL_SMALL);
    ListView_SetImageList(m_hwndList, m_resultLarge, LVSIL_NORMAL);
    ListView_SetExtendedListViewStyle(m_hwndList, LVS_EX_FULLROWSELECT);
  }
  WinportMMCSetHelpWindow(hwndMain);
}

void Console::Detach() {
  WinportMMCSetHelpWindow(NULL);
  if (m_hwndTree && IsWindow(m_hwndTree)) TreeView_SetImageList(m_hwndTree, NULL, TVSIL_NORMAL);
  if (m_hwndList && IsWindow(m_hwndList)) {
    ListView_SetImageList(m_hwndList, NULL, LVSIL_SMALL);
    ListView_SetImageList(m_hwndList, NULL, LVSIL_NORMAL);
  }
  for (HIMAGELIST* p : {&m_scopeSmall, &m_scopeLarge, &m_resultSmall, &m_resultLarge}) {
    if (*p) ImageList_Destroy(*p);
    *p = nullptr;
  }
  m_hwndMain = m_hwndTree = m_hwndList = m_hwndToolbarHost = m_hwndStatus = nullptr;
}

// The snap-in's IComponentData is given the site, then its component is
// made for the one view and given the site as its console, and its
// static node goes under the console root.
HRESULT Console::Init(Snapin* s) {
  CComObject<Site>* pSite = nullptr;
  HRESULT hr = CComObject<Site>::CreateInstance(&pSite);
  if (FAILED(hr)) return hr;
  pSite->m_console = this;
  pSite->m_snapin = s;
  s->site = pSite->GetUnknown();
  s->pSite = pSite;
  hr = s->data->Initialize(s->site);
  if (FAILED(hr)) return hr;
  hr = s->data->CreateComponent(&s->component);
  if (FAILED(hr)) return hr;
  CComQIPtr<IConsole> spConsole(s->site);
  hr = s->component->Initialize(spConsole);
  if (FAILED(hr)) return hr;
  if (s->extension) return S_OK;
  CComPtr<IDataObject> spData;
  hr = s->data->QueryDataObject(0, CCT_SCOPE, &spData);
  if (FAILED(hr)) return hr;
  auto item = std::make_unique<ScopeItem>();
  item->owner = s;
  item->isStatic = true;
  item->cChildren = 1;
  item->name = FormatText(spData, CCF_DISPLAY_NAME);
  if (item->name.empty()) item->name = s->name;
  if (s->name.empty()) s->name = item->name;
  s->root = item.get();
  item->parent = &m_root;
  m_root.children.push_back(std::move(item));
  InsertScope(s->root, nullptr);
  m_dirty = true;
  return S_OK;
}

HRESULT Console::AddSnapin(REFCLSID clsid, Snapin** ppSnapin) {
  CComPtr<IComponentData> spData;
  HRESULT hr = CoCreateInstance(clsid, NULL, CLSCTX_INPROC_SERVER, IID_IComponentData, (void**)&spData);
  if (FAILED(hr)) return hr;
  return AddSnapinObject(spData, clsid, ppSnapin);
}

HRESULT Console::AddSnapinObject(IComponentData* pData, REFCLSID clsid, Snapin** ppSnapin) {
  if (ppSnapin) *ppSnapin = nullptr;
  if (!pData) return E_POINTER;
  auto s = std::make_unique<Snapin>();
  s->clsid = clsid;
  s->data = pData;
  for (const Registered& r : RegisteredSnapins())
    if (InlineIsEqualGUID(r.clsid, clsid)) s->name = r.name;
  Snapin* p = s.get();
  m_snapins.push_back(std::move(s));
  HRESULT hr = Init(p);
  if (FAILED(hr)) {
    RemoveSnapin(p);
    return hr;
  }
  if (ppSnapin) *ppSnapin = p;
  return S_OK;
}

HRESULT Console::RemoveSnapin(Snapin* s) {
  auto it = std::find_if(m_snapins.begin(), m_snapins.end(), [&](const std::unique_ptr<Snapin>& p) { return p.get() == s; });
  if (it == m_snapins.end()) return E_INVALIDARG;
  if (m_selected && m_selected != &m_root) {
    // Moves the selection off the snap-in's nodes first.
    for (ScopeItem* p = m_selected; p; p = p->parent)
      if (p == s->root) {
        Select(&m_root);
        break;
      }
  }
  // Its extensions go with it (they were loaded for its nodes).
  if (s->root) {
    RemoveScopeChildren(s->root, true);
    s->root = nullptr;
  }
  for (ToolbarSite* t : std::vector<ToolbarSite*>(s->toolbars)) Detach(t);
  if (s->controlbarSet) {
    CComQIPtr<IExtendControlbar> spBar(s->component);
    if (spBar) spBar->SetControlbar(NULL);
    s->controlbarSet = false;
  }
  if (s->component) s->component->Destroy(0);
  if (s->data) s->data->Destroy();
  s->component.Release();
  s->data.Release();
  if (s->pSite) s->pSite->m_snapin = nullptr;
  s->site.Release();
  // (Its toolbars are released with the component's references; the
  // ones still alive forget it.)
  for (ToolbarSite* t : s->toolbars) t->m_snapin = nullptr;
  m_snapins.erase(std::find_if(m_snapins.begin(), m_snapins.end(),
                               [&](const std::unique_ptr<Snapin>& p) { return p.get() == s; }));
  m_dirty = true;
  return S_OK;
}

void Console::RemoveAll() {
  while (!m_snapins.empty()) {
    // Extensions last: the snap-ins they extend are removed first.
    Snapin* s = nullptr;
    for (auto& p : m_snapins)
      if (!p->extension) s = p.get();
    if (!s) s = m_snapins.back().get();
    RemoveSnapin(s);
  }
  m_dirty = false;
}

std::vector<Console::Registered> Console::RegisteredSnapins() {
  std::vector<Registered> out;
  HKEY hKey = NULL;
  if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, kSnapinsKey, 0, KEY_READ, &hKey) != ERROR_SUCCESS) return out;
  for (DWORD i = 0;; i++) {
    WCHAR szName[64];
    DWORD cch = 64;
    if (RegEnumKeyExW(hKey, i, szName, &cch, NULL, NULL, NULL, NULL) != ERROR_SUCCESS) break;
    Registered r = {};
    if (FAILED(CLSIDFromString(szName, &r.clsid))) continue;
    HKEY hSnap = NULL;
    if (RegOpenKeyExW(hKey, szName, 0, KEY_READ, &hSnap) != ERROR_SUCCESS) continue;
    r.name = RegString(hSnap, L"NameString");
    r.provider = RegString(hSnap, L"Provider");
    r.version = RegString(hSnap, L"Version");
    HKEY hStand = NULL;
    r.standalone = RegOpenKeyExW(hSnap, L"StandAlone", 0, KEY_READ, &hStand) == ERROR_SUCCESS;
    if (hStand) RegCloseKey(hStand);
    RegCloseKey(hSnap);
    if (r.name.empty()) r.name = szName;
    out.push_back(r);
  }
  RegCloseKey(hKey);
  return out;
}

// The extensions registered for a node type, of one kind (NameSpace,
// ContextMenu, PropertySheet, ToolBar), loaded as they are first needed.
std::vector<Snapin*> Console::Extensions(const GUID& nodeType, LPCWSTR pszKind) {
  std::vector<Snapin*> out;
  if (InlineIsEqualGUID(nodeType, GUID_NULL)) return out;
  std::wstring key = std::wstring(kNodeTypesKey) + L"\\" + GuidString(nodeType) + L"\\Extensions\\" + pszKind;
  HKEY hKey = NULL;
  if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, key.c_str(), 0, KEY_READ, &hKey) != ERROR_SUCCESS) return out;
  for (DWORD i = 0;; i++) {
    WCHAR szName[64];
    DWORD cch = 64;
    if (RegEnumValueW(hKey, i, szName, &cch, NULL, NULL, NULL, NULL) != ERROR_SUCCESS) break;
    CLSID clsid;
    if (FAILED(CLSIDFromString(szName, &clsid))) continue;
    if (Snapin* s = ExtensionFor(clsid)) out.push_back(s);
  }
  RegCloseKey(hKey);
  return out;
}

Snapin* Console::ExtensionFor(REFCLSID clsid) {
  for (auto& p : m_snapins)
    if (InlineIsEqualGUID(p->clsid, clsid)) return p.get();
  CComPtr<IComponentData> spData;
  if (FAILED(CoCreateInstance(clsid, NULL, CLSCTX_INPROC_SERVER, IID_IComponentData, (void**)&spData))) return nullptr;
  auto s = std::make_unique<Snapin>();
  s->clsid = clsid;
  s->data = spData;
  s->extension = true;
  Snapin* p = s.get();
  m_snapins.push_back(std::move(s));
  if (FAILED(Init(p))) {
    RemoveSnapin(p);
    return nullptr;
  }
  return p;
}

// ---------------------------------------------------------------------
// Data objects and what is in them.

HRESULT Console::DataObject(Snapin* s, MMC_COOKIE cookie, DATA_OBJECT_TYPES type, IDataObject** pp) {
  *pp = nullptr;
  if (!s) return E_UNEXPECTED;
  if (type == CCT_RESULT && s->component) return s->component->QueryDataObject(cookie, type, pp);
  if (s->data) return s->data->QueryDataObject(cookie, type, pp);
  return E_UNEXPECTED;
}

// A clipboard format the snap-in writes with GetDataHere into a global
// memory block the console gives it, as MMC does.
static HGLOBAL GetHere(IDataObject* p, CLIPFORMAT cf, SIZE_T cb) {
  if (!p) return NULL;
  FORMATETC fe = {cf, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
  STGMEDIUM stg = {TYMED_HGLOBAL, {NULL}, NULL};
  stg.hGlobal = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, cb);
  if (!stg.hGlobal) return NULL;
  if (FAILED(p->GetDataHere(&fe, &stg))) {
    GlobalFree(stg.hGlobal);
    // Or GetData, for a data object that makes its own.
    STGMEDIUM got = {};
    if (FAILED(p->GetData(&fe, &got))) return NULL;
    if (got.tymed != TYMED_HGLOBAL) {
      ReleaseStgMedium(&got);
      return NULL;
    }
    return got.hGlobal;
  }
  return stg.hGlobal;
}

GUID Console::NodeType(IDataObject* p) {
  GUID g = GUID_NULL;
  HGLOBAL h = GetHere(p, Format(CCF_NODETYPE), sizeof(GUID));
  if (!h) return g;
  if (void* pv = GlobalLock(h)) {
    if (GlobalSize(h) >= sizeof(GUID)) memcpy(&g, pv, sizeof(GUID));
    GlobalUnlock(h);
  }
  GlobalFree(h);
  return g;
}

std::wstring Console::FormatText(IDataObject* p, LPCWSTR pszFormat) {
  std::wstring s;
  HGLOBAL h = GetHere(p, Format(pszFormat), 1024);
  if (!h) return s;
  if (const WCHAR* pw = (const WCHAR*)GlobalLock(h)) {
    size_t n = GlobalSize(h) / sizeof(WCHAR), i = 0;
    while (i < n && pw[i]) i++;
    s.assign(pw, i);
    GlobalUnlock(h);
  }
  GlobalFree(h);
  return s;
}

HRESULT Console::NotifyComponent(Snapin* s, IDataObject* p, MMC_NOTIFY_TYPE e, LPARAM arg, LPARAM param) {
  if (!s || !s->component) return E_UNEXPECTED;
  return s->component->Notify(p, e, arg, param);
}

HRESULT Console::NotifyData(Snapin* s, IDataObject* p, MMC_NOTIFY_TYPE e, LPARAM arg, LPARAM param) {
  if (!s || !s->data) return E_UNEXPECTED;
  return s->data->Notify(p, e, arg, param);
}

// ---------------------------------------------------------------------
// The scope tree.

ScopeItem* Console::FindScope(HSCOPEITEM id) {
  if (id == 0) return nullptr;
  std::vector<ScopeItem*> todo = {&m_root};
  while (!todo.empty()) {
    ScopeItem* p = todo.back();
    todo.pop_back();
    if (p->Id() == id) return p;
    for (auto& c : p->children) todo.push_back(c.get());
  }
  return nullptr;
}

std::wstring Console::DisplayName(ScopeItem* p) {
  if (!p) return L"";
  if (!p->nameCallback || !p->owner || !p->owner->data) return p->name;
  SCOPEDATAITEM sdi = {};
  sdi.mask = SDI_STR;
  sdi.lParam = p->lParam;
  sdi.ID = p->Id();
  if (FAILED(p->owner->data->GetDisplayInfo(&sdi)) || !sdi.displayname || sdi.displayname == MMC_CALLBACK)
    return L"";
  return sdi.displayname;
}

void Console::InsertScope(ScopeItem* p, ScopeItem* pAfter) {
  if (!m_hwndTree || !p->parent || !p->parent->hti) return;
  TVINSERTSTRUCTW tvi = {};
  tvi.hParent = p->parent->hti;
  tvi.hInsertAfter = pAfter && pAfter->hti ? pAfter->hti : TVI_LAST;
  tvi.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_CHILDREN | TVIF_IMAGE | TVIF_SELECTEDIMAGE;
  tvi.item.pszText = LPSTR_TEXTCALLBACKW;
  tvi.item.cChildren = p->cChildren > 0 ? 1 : 0;
  tvi.item.iImage = p->nImage;
  tvi.item.iSelectedImage = p->nOpenImage;
  tvi.item.lParam = (LPARAM)p;
  p->hti = (HTREEITEM)SendMessageW(m_hwndTree, TVM_INSERTITEMW, 0, (LPARAM)&tvi);
  if (p->parent == &m_root || p->parent->expandedOnce) {
    TVITEMW it = {};
    it.mask = TVIF_CHILDREN;
    it.hItem = p->parent->hti;
    it.cChildren = 1;
    SendMessageW(m_hwndTree, TVM_SETITEMW, 0, (LPARAM)&it);
  }
  // The selected node's list shows its children.
  if (p->parent == m_selected && m_hwndList) {
    auto r = std::make_unique<ResultItem>();
    r->owner = p->owner;
    r->bScopeItem = true;
    r->scope = p;
    r->lParam = p->lParam;
    r->strCallback = true;
    r->nImage = p->nImage;
    InsertResult(std::move(r));
  }
}

void Console::RefreshScope(ScopeItem* p) {
  if (!m_hwndTree || !p->hti) return;
  TVITEMW it = {};
  it.mask = TVIF_TEXT | TVIF_CHILDREN | TVIF_IMAGE | TVIF_SELECTEDIMAGE | TVIF_STATE;
  it.hItem = p->hti;
  it.pszText = LPSTR_TEXTCALLBACKW;
  it.cChildren = p->cChildren > 0 || !p->children.empty() ? 1 : 0;
  it.iImage = p->nImage;
  it.iSelectedImage = p->nOpenImage;
  it.stateMask = TVIS_BOLD;
  it.state = (p->nState & MMC_SCOPE_ITEM_STATE_BOLD) ? TVIS_BOLD : 0;
  SendMessageW(m_hwndTree, TVM_SETITEMW, 0, (LPARAM)&it);
  for (auto& r : m_results)
    if (r->scope == p) RefreshResult(r.get());
}

// Removes a node's children (and the node itself with bThis), telling
// nobody: the snap-in asked for it.
void Console::RemoveScopeChildren(ScopeItem* p, bool bThis) {
  for (ScopeItem* s = m_selected; s; s = s->parent)
    if (s == p && (bThis || s != p)) {
      Select(bThis ? p->parent : p);
      break;
    }
  // Each call takes its child out of the list.
  while (!p->children.empty()) RemoveScopeChildren(p->children.back().get(), true);
  for (size_t i = m_results.size(); i-- > 0;)
    if (m_results[i]->scope && m_results[i]->scope->parent == p) RemoveResult(m_results[i].get());
  if (bThis) {
    if (m_hwndTree && p->hti) SendMessageW(m_hwndTree, TVM_DELETEITEM, 0, (LPARAM)p->hti);
    p->hti = nullptr;
    if (ScopeItem* parent = p->parent) {
      auto& v = parent->children;
      for (size_t i = 0; i < v.size(); i++)
        if (v[i].get() == p) {
          v.erase(v.begin() + i);  // deletes p
          break;
        }
      if (v.empty() && m_hwndTree && parent->hti) {
        TVITEMW it = {};
        it.mask = TVIF_CHILDREN;
        it.hItem = parent->hti;
        it.cChildren = 0;
        SendMessageW(m_hwndTree, TVM_SETITEMW, 0, (LPARAM)&it);
      }
    }
  } else {
    p->children.clear();
  }
}

HRESULT Console::Expand(ScopeItem* p) {
  if (!p) return E_INVALIDARG;
  if (p->expandedOnce) return S_OK;
  p->expandedOnce = true;
  if (!p->owner) return S_OK;
  CComPtr<IDataObject> spData;
  HRESULT hr = DataObject(p->owner, p->lParam, CCT_SCOPE, &spData);
  if (FAILED(hr)) return hr;
  hr = NotifyData(p->owner, spData, MMCN_EXPAND, TRUE, p->Id());
  ExpandExtensions(p, spData);
  if (m_hwndTree && p->hti && p->children.empty()) {
    TVITEMW it = {};
    it.mask = TVIF_CHILDREN;
    it.hItem = p->hti;
    it.cChildren = 0;
    SendMessageW(m_hwndTree, TVM_SETITEMW, 0, (LPARAM)&it);
  }
  return hr == S_FALSE ? S_OK : hr;
}

// The snap-ins that extend the node's namespace add their nodes under
// it, given the primary snap-in's data object.
void Console::ExpandExtensions(ScopeItem* p, IDataObject* pData) {
  GUID type = NodeType(pData);
  for (Snapin* s : Extensions(type, L"NameSpace"))
    if (s != p->owner) NotifyData(s, pData, MMCN_EXPAND, TRUE, p->Id());
}

void Console::ResetVerbs() {
  memset(m_verbs.states, 0, sizeof(m_verbs.states));
  m_verbs.def = MMC_VERB_NONE;
}

void Console::ClearResults() {
  m_sortColumn = -1;
  m_sortDescending = false;
  m_selectedResult = nullptr;
  if (m_hwndList) {
    ListView_DeleteAllItems(m_hwndList);
    while (ListView_DeleteColumn(m_hwndList, 0)) {
    }
  }
  m_results.clear();
  m_descBar.clear();
}

void Console::ShowScopeChildren(ScopeItem* p) {
  for (auto& c : p->children) {
    // (Expanding the selected node has listed the ones it inserted.)
    bool listed = false;
    for (auto& r : m_results)
      if (r->scope == c.get()) listed = true;
    if (listed) continue;
    auto r = std::make_unique<ResultItem>();
    r->owner = c->owner;
    r->bScopeItem = true;
    r->scope = c.get();
    r->lParam = c->lParam;
    r->strCallback = true;
    r->nImage = c->nImage;
    InsertResult(std::move(r));
  }
}

void Console::ControlbarSelect(const Target& t, bool bSelect) {
  if (!t.snapin || !t.snapin->component) return;
  CComQIPtr<IExtendControlbar> spBar(t.snapin->component);
  if (!spBar) return;
  if (!t.snapin->controlbarSet) {
    CComQIPtr<IControlbar> spCb(t.snapin->site);
    if (FAILED(spBar->SetControlbar(spCb))) return;
    t.snapin->controlbarSet = true;
  }
  CComPtr<IDataObject> spData;
  if (FAILED(DataObject(t.snapin, t.cookie, t.type, &spData))) return;
  spBar->ControlbarNotify(MMCN_SELECT, MAKELONG(t.type == CCT_SCOPE, bSelect), (LPARAM)(IDataObject*)spData);
}

void Console::Deselect() {
  Target old = Current();
  if (old.snapin) {
    CComPtr<IDataObject> spData;
    if (SUCCEEDED(DataObject(old.snapin, old.cookie, old.type, &spData)))
      NotifyComponent(old.snapin, spData, MMCN_SELECT, MAKELONG(old.type == CCT_SCOPE, FALSE), 0);
    ControlbarSelect(old, false);
  }
  for (ToolbarSite* t : std::vector<ToolbarSite*>(m_attached)) Detach(t);
  ResetVerbs();
}

// A node is selected: the old one is told it is no longer shown, the
// list is emptied of its items and columns, and the new one's snap-in
// fills them (MMCN_ADD_IMAGES, MMCN_SHOW) and enables its verbs
// (MMCN_SELECT).
HRESULT Console::Select(ScopeItem* p) {
  if (!p) return E_INVALIDARG;
  if (m_selecting) return S_FALSE;
  m_selecting = true;
  if (p != m_selected) {
    Deselect();
    if (m_selected && m_selected->owner) {
      CComPtr<IDataObject> spOld;
      if (SUCCEEDED(DataObject(m_selected->owner, m_selected->lParam, CCT_SCOPE, &spOld)))
        NotifyComponent(m_selected->owner, spOld, MMCN_SHOW, FALSE, m_selected->Id());
    }
    ClearResults();
    m_selected = p;
    if (m_hwndTree && p->hti && (HTREEITEM)SendMessageW(m_hwndTree, TVM_GETNEXTITEM, TVGN_CARET, 0) != p->hti)
      SendMessageW(m_hwndTree, TVM_SELECTITEM, TVGN_CARET, (LPARAM)p->hti);
    Expand(p);
    if (!p->owner) {
      if (m_hwndList) {
        LVCOLUMNW col = {};
        col.mask = LVCF_TEXT | LVCF_WIDTH;
        col.pszText = (LPWSTR)L"Name";
        col.cx = 200;
        SendMessageW(m_hwndList, LVM_INSERTCOLUMNW, 0, (LPARAM)&col);
      }
      ShowScopeChildren(p);
    } else {
      Snapin* s = p->owner;
      LPOLESTR pszView = NULL;
      long options = MMC_VIEW_OPTIONS_NONE;
      if (s->component && SUCCEEDED(s->component->GetResultViewType(p->lParam, &pszView, &options)) && pszView)
        CoTaskMemFree(pszView);  // (a web page or a control: the list is shown instead)
      CComPtr<IDataObject> spData;
      if (SUCCEEDED(DataObject(s, p->lParam, CCT_SCOPE, &spData))) {
        CComObject<ImageListSite>* pImages = nullptr;
        if (SUCCEEDED(CComObject<ImageListSite>::CreateInstance(&pImages))) {
          CComPtr<IImageList> spImages(pImages);
          pImages->m_small = m_resultSmall;
          pImages->m_large = m_resultLarge;
          NotifyComponent(s, spData, MMCN_ADD_IMAGES, (LPARAM)(IImageList*)spImages, p->Id());
        }
        if (!(options & MMC_VIEW_OPTIONS_EXCLUDE_SCOPE_ITEMS_FROM_LIST)) ShowScopeChildren(p);
        NotifyComponent(s, spData, MMCN_SHOW, TRUE, p->Id());
        if (m_hwndList && Header_GetItemCount(ListView_GetHeader(m_hwndList)) == 0) {
          LVCOLUMNW col = {};
          col.mask = LVCF_TEXT | LVCF_WIDTH;
          col.pszText = (LPWSTR)L"Name";
          col.cx = 200;
          SendMessageW(m_hwndList, LVM_INSERTCOLUMNW, 0, (LPARAM)&col);
        }
        NotifyComponent(s, spData, MMCN_SELECT, MAKELONG(TRUE, TRUE), 0);
        ControlbarSelect(Current(), true);
      }
    }
  }
  m_selecting = false;
  return S_OK;
}

// ---------------------------------------------------------------------
// The result list.

ResultItem* Console::FindResult(HRESULTITEM id) {
  for (auto& r : m_results)
    if (r->Id() == id) return r.get();
  return nullptr;
}

ResultItem* Console::ResultAt(int n) { return n >= 0 && n < (int)m_results.size() ? m_results[n].get() : nullptr; }

int Console::ResultIndex(ResultItem* p) {
  for (size_t i = 0; i < m_results.size(); i++)
    if (m_results[i].get() == p) return (int)i;
  return -1;
}

std::wstring Console::ResultText(ResultItem* p, int nCol) {
  if (!p) return L"";
  if (p->bScopeItem && nCol == 0) return DisplayName(p->scope);
  if (!p->bScopeItem && nCol == 0 && !p->strCallback) return p->str;
  if (!p->owner || !p->owner->component) return L"";
  RESULTDATAITEM rdi = {};
  rdi.mask = RDI_STR;
  rdi.bScopeItem = p->bScopeItem;
  rdi.itemID = p->Id();
  rdi.nIndex = ResultIndex(p);
  rdi.nCol = nCol;
  rdi.lParam = p->lParam;
  if (FAILED(p->owner->component->GetDisplayInfo(&rdi)) || !rdi.str || rdi.str == MMC_CALLBACK) return L"";
  return rdi.str;
}

// Every column's text comes from the snap-in (the list asks for each
// subitem it was told is a callback).
static void MarkCallbacks(HWND hList, int i) {
  int n = Header_GetItemCount(ListView_GetHeader(hList));
  for (int c = 1; c < n; c++) {
    LVITEMW it = {};
    it.iSubItem = c;
    it.pszText = LPSTR_TEXTCALLBACKW;
    SendMessageW(hList, LVM_SETITEMTEXTW, i, (LPARAM)&it);
  }
}

void Console::InsertResult(std::unique_ptr<ResultItem> p) {
  ResultItem* r = p.get();
  m_results.push_back(std::move(p));
  if (!m_hwndList) return;
  LVITEMW it = {};
  it.mask = LVIF_TEXT | LVIF_IMAGE | LVIF_PARAM;
  it.iItem = (int)m_results.size() - 1;
  it.pszText = LPSTR_TEXTCALLBACKW;
  it.iImage = r->nImage;
  it.lParam = (LPARAM)r;
  int i = (int)SendMessageW(m_hwndList, LVM_INSERTITEMW, 0, (LPARAM)&it);
  if (i >= 0) MarkCallbacks(m_hwndList, i);
}

void Console::RefreshResult(ResultItem* p) {
  int i = ResultIndex(p);
  if (!m_hwndList || i < 0) return;
  LVITEMW it = {};
  it.mask = LVIF_IMAGE | LVIF_STATE;
  it.iItem = i;
  it.iImage = p->nImage;
  it.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
  it.state = p->nState & (LVIS_SELECTED | LVIS_FOCUSED);
  SendMessageW(m_hwndList, LVM_SETITEMW, 0, (LPARAM)&it);
  ListView_RedrawItems(m_hwndList, i, i);
}

void Console::RemoveResult(ResultItem* p) {
  int i = ResultIndex(p);
  if (i < 0) return;
  if (m_selectedResult == p) m_selectedResult = nullptr;
  if (m_hwndList) ListView_DeleteItem(m_hwndList, i);
  m_results.erase(m_results.begin() + i);
}

// By the snap-in's IResultDataCompare where it has one, by the column's
// text where not; the list follows.
void Console::SortResults(Snapin* s, int nColumn, DWORD dwOptions, LPARAM lUser) {
  CComQIPtr<IResultDataCompare> spCompare(s && s->component ? s->component.p : nullptr);
  std::vector<std::wstring> keys(m_results.size());
  for (size_t i = 0; i < m_results.size(); i++) keys[i] = ResultText(m_results[i].get(), nColumn);
  std::vector<size_t> order(m_results.size());
  for (size_t i = 0; i < order.size(); i++) order[i] = i;
  bool desc = (dwOptions & RSI_DESCENDING) != 0;
  std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) {
    ResultItem *ra = m_results[a].get(), *rb = m_results[b].get();
    // Scope items stay first, as in MMC.
    if (ra->bScopeItem != rb->bScopeItem) return ra->bScopeItem;
    int n = 0;
    if (spCompare && !ra->bScopeItem) {
      int r = nColumn;
      if (SUCCEEDED(spCompare->Compare(lUser, ra->lParam, rb->lParam, &r))) n = r;
    } else {
      n = _wcsicmp(keys[a].c_str(), keys[b].c_str());
    }
    return desc ? n > 0 : n < 0;
  });
  std::vector<std::unique_ptr<ResultItem>> sorted;
  for (size_t i : order) sorted.push_back(std::move(m_results[i]));
  m_results = std::move(sorted);
  if (m_hwndList) {
    for (size_t i = 0; i < m_results.size(); i++) {
      LVITEMW it = {};
      it.mask = LVIF_PARAM | LVIF_IMAGE | LVIF_STATE;
      it.iItem = (int)i;
      it.lParam = (LPARAM)m_results[i].get();
      it.iImage = m_results[i]->nImage;
      it.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
      it.state = m_results[i].get() == m_selectedResult ? LVIS_SELECTED | LVIS_FOCUSED : 0;
      SendMessageW(m_hwndList, LVM_SETITEMW, 0, (LPARAM)&it);
    }
    InvalidateRect(m_hwndList, NULL, TRUE);
  }
}

HRESULT Console::SelectResult(ResultItem* p) {
  if (p == m_selectedResult) return S_OK;
  Deselect();
  m_selectedResult = p;
  if (m_hwndList && p) {
    int i = ResultIndex(p);
    if (i >= 0 && !(ListView_GetItemState(m_hwndList, i, LVIS_SELECTED) & LVIS_SELECTED))
      ListView_SetItemState(m_hwndList, i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
  }
  Target t = Current();
  if (t.snapin) {
    CComPtr<IDataObject> spData;
    if (SUCCEEDED(DataObject(t.snapin, t.cookie, t.type, &spData)))
      NotifyComponent(t.snapin, spData, MMCN_SELECT, MAKELONG(t.type == CCT_SCOPE, TRUE), 0);
    ControlbarSelect(t, true);
  }
  return S_OK;
}

// A double click: the snap-in's MMCN_DBLCLICK, and where it leaves the
// default to the console (S_FALSE), a scope item opens.
HRESULT Console::OpenResult(ResultItem* p) {
  if (!p) return E_INVALIDARG;
  Target t = Current();
  HRESULT hr = S_FALSE;
  if (p->owner) {
    CComPtr<IDataObject> spData;
    if (SUCCEEDED(DataObject(p->owner, p->lParam, p->bScopeItem ? CCT_SCOPE : CCT_RESULT, &spData)))
      hr = NotifyComponent(p->owner, spData, MMCN_DBLCLICK, 0, 0);
  }
  if (hr == S_FALSE && p->bScopeItem) return Select(p->scope);
  if (hr == S_FALSE && VerbEnabled(MMC_VERB_PROPERTIES) && DefaultVerb() == MMC_VERB_PROPERTIES)
    return Properties(t);
  return S_OK;
}

Console::Target Console::Current() {
  Target t;
  if (m_selectedResult) {
    t.result = m_selectedResult;
    t.snapin = m_selectedResult->owner;
    t.cookie = m_selectedResult->lParam;
    t.type = m_selectedResult->bScopeItem ? CCT_SCOPE : CCT_RESULT;
    t.scope = m_selectedResult->scope;
  } else if (m_selected) {
    t.scope = m_selected;
    t.snapin = m_selected->owner;
    t.cookie = m_selected->lParam;
    t.type = CCT_SCOPE;
  }
  return t;
}

void Console::SetStatus(LPCWSTR psz) {
  m_status = psz ? psz : L"";
  if (m_hwndStatus) SendMessageW(m_hwndStatus, SB_SETTEXTW, 0, (LPARAM)m_status.c_str());
}

void Console::SetViewMode(LONG mode) {
  m_viewMode = mode;
  if (!m_hwndList) return;
  DWORD view = LV_VIEW_DETAILS;
  switch (mode) {
    case MMCLV_VIEWSTYLE_ICON: view = LV_VIEW_ICON; break;
    case MMCLV_VIEWSTYLE_SMALLICON: view = LV_VIEW_SMALLICON; break;
    case MMCLV_VIEWSTYLE_LIST: view = LV_VIEW_LIST; break;
    default: break;
  }
  DWORD style = (DWORD)GetWindowLongW(m_hwndList, GWL_STYLE) & ~LVS_TYPEMASK;
  static const DWORD kStyles[] = {LVS_ICON, LVS_REPORT, LVS_SMALLICON, LVS_LIST};
  SetWindowLongW(m_hwndList, GWL_STYLE, style | kStyles[view < 4 ? view : 1]);
}

void Console::UpdateAllViews(Snapin* s, IDataObject* p, LPARAM data, LONG_PTR hint) {
  // One view: its component is told.
  if (s && s->component) s->component->Notify(p, MMCN_VIEW_CHANGE, data, hint);
}

// ---------------------------------------------------------------------
// Verbs, menus and property sheets.

bool Console::VerbEnabled(MMC_CONSOLE_VERB v) {
  return ValidVerb(v) && (m_verbs.states[VerbIndex(v)] & ENABLED) && !(m_verbs.states[VerbIndex(v)] & HIDDEN);
}

MMC_CONSOLE_VERB Console::DefaultVerb() { return m_verbs.def; }

HRESULT Console::AddMenuItems(Snapin* s, IUnknown* pExt, IDataObject* p, long allowed, bool fromComponent,
                              std::vector<MenuItem>* pItems) {
  CComQIPtr<IExtendContextMenu> spMenu(pExt);
  if (!spMenu) return S_FALSE;
  CComObject<MenuSite>* pSite = nullptr;
  HRESULT hr = CComObject<MenuSite>::CreateInstance(&pSite);
  if (FAILED(hr)) return hr;
  CComPtr<IContextMenuCallback> spCallback(pSite);
  pSite->m_items = pItems;
  pSite->m_snapin = s;
  pSite->m_fromComponent = fromComponent;
  pSite->m_allowed = allowed;
  long a = allowed;
  return spMenu->AddMenuItems(p, spCallback, &a);
}

// The snap-in's items (its component's for a result item, its component
// data's for a node), its context menu extensions', then the verbs.
std::vector<MenuItem> Console::MenuItems(const Target& t) {
  std::vector<MenuItem> items;
  if (t.snapin) {
    CComPtr<IDataObject> spData;
    if (SUCCEEDED(DataObject(t.snapin, t.cookie, t.type, &spData))) {
      long all = CCM_INSERTIONALLOWED_TOP | CCM_INSERTIONALLOWED_NEW | CCM_INSERTIONALLOWED_TASK |
                 CCM_INSERTIONALLOWED_VIEW;
      if (t.type == CCT_RESULT)
        AddMenuItems(t.snapin, t.snapin->component, spData, all, true, &items);
      else
        AddMenuItems(t.snapin, t.snapin->data, spData, all, false, &items);
      for (Snapin* e : Extensions(NodeType(spData), L"ContextMenu"))
        if (e != t.snapin)
          AddMenuItems(e, e->data, spData, CCM_INSERTIONALLOWED_NEW | CCM_INSERTIONALLOWED_TASK, false, &items);
    }
  }
  bool first = true;
  for (const auto& v : kVerbs) {
    if (!VerbEnabled(v.verb)) continue;
    if (first && !items.empty()) {
      MenuItem sep;
      sep.fFlags = MF_SEPARATOR;
      sep.lInsertionPointID = CCM_INSERTIONPOINTID_PRIMARY_TOP;
      items.push_back(sep);
    }
    first = false;
    MenuItem m;
    m.name = v.name;
    m.lCommandID = ID_MMC_VERB_FIRST + VerbIndex(v.verb);
    m.lInsertionPointID = CCM_INSERTIONPOINTID_PRIMARY_TOP;
    if (v.verb == m_verbs.def) m.fSpecialFlags = CCM_SPECIAL_DEFAULT_ITEM;
    items.push_back(m);
  }
  return items;
}

HRESULT Console::MenuCommand(const Target& t, const MenuItem& item) {
  if (!item.owner) {
    LONG v = item.lCommandID - ID_MMC_VERB_FIRST + MMC_VERB_FIRST;
    if (!ValidVerb((MMC_CONSOLE_VERB)v)) return E_INVALIDARG;
    return RunVerb(t, (MMC_CONSOLE_VERB)v);
  }
  CComPtr<IDataObject> spData;
  HRESULT hr = DataObject(t.snapin, t.cookie, t.type, &spData);
  if (FAILED(hr)) return hr;
  CComQIPtr<IExtendContextMenu> spMenu(item.fromComponent ? (IUnknown*)item.owner->component
                                                          : (IUnknown*)item.owner->data);
  if (!spMenu) return E_UNEXPECTED;
  return spMenu->Command(item.lCommandID, spData);
}

// The menu, with the snap-ins' New and All Tasks items in submenus.
HRESULT Console::ContextMenu(const Target& t, POINT pt) {
  std::vector<MenuItem> items = MenuItems(t);
  if (items.empty()) return S_FALSE;
  HMENU hMenu = CreatePopupMenu(), hNew = NULL, hTask = NULL, hView = NULL;
  std::vector<HMENU> subs;
  for (size_t i = 0; i < items.size(); i++) {
    const MenuItem& m = items[i];
    HMENU h = hMenu;
    LONG ip = m.lInsertionPointID;
    auto sub = [&](HMENU& hs, LPCWSTR name) {
      if (!hs) {
        hs = CreatePopupMenu();
        AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hs, name);
      }
      return hs;
    };
    if (ip == CCM_INSERTIONPOINTID_PRIMARY_NEW || ip == CCM_INSERTIONPOINTID_3RDPARTY_NEW) h = sub(hNew, L"&New");
    if (ip == CCM_INSERTIONPOINTID_PRIMARY_TASK || ip == CCM_INSERTIONPOINTID_3RDPARTY_TASK) h = sub(hTask, L"All Tas&ks");
    if (ip == CCM_INSERTIONPOINTID_PRIMARY_VIEW) h = sub(hView, L"&View");
    if (m.fFlags & MF_SEPARATOR) {
      AppendMenuW(h, MF_SEPARATOR, 0, NULL);
      continue;
    }
    UINT flags = MF_STRING | (m.fFlags & (MF_GRAYED | MF_DISABLED | MF_CHECKED | MF_MENUBREAK | MF_MENUBARBREAK));
    AppendMenuW(h, flags, ID_MMC_MENU_FIRST + i, m.name.c_str());
    if (m.fSpecialFlags & CCM_SPECIAL_DEFAULT_ITEM) SetMenuDefaultItem(h, ID_MMC_MENU_FIRST + (UINT)i, FALSE);
  }
  UINT id = (UINT)TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, m_hwndMain, NULL);
  DestroyMenu(hMenu);
  if (id < ID_MMC_MENU_FIRST || id >= ID_MMC_MENU_FIRST + items.size()) return S_FALSE;
  return MenuCommand(t, items[id - ID_MMC_MENU_FIRST]);
}

HRESULT Console::RunVerb(const Target& t, MMC_CONSOLE_VERB verb) {
  if (!VerbEnabled(verb)) return S_FALSE;
  if (verb == MMC_VERB_PROPERTIES) return Properties(t);
  if (verb == MMC_VERB_OPEN) {
    if (t.result && t.result->bScopeItem) return Select(t.result->scope);
    return t.result ? OpenResult(t.result) : S_OK;
  }
  if (!t.snapin) return E_UNEXPECTED;
  CComPtr<IDataObject> spData;
  HRESULT hr = DataObject(t.snapin, t.cookie, t.type, &spData);
  if (FAILED(hr)) return hr;
  switch (verb) {
    case MMC_VERB_DELETE: return NotifyComponent(t.snapin, spData, MMCN_DELETE, 0, 0);
    case MMC_VERB_REFRESH: return NotifyComponent(t.snapin, spData, MMCN_REFRESH, 0, 0);
    case MMC_VERB_PRINT: return NotifyComponent(t.snapin, spData, MMCN_PRINT, 0, 0);
    case MMC_VERB_RENAME:
      // The frame edits the label; Rename ends it.
      if (m_hwndList && t.result) {
        SetFocus(m_hwndList);
        ListView_EditLabel(m_hwndList, ResultIndex(t.result));
      } else if (m_hwndTree && t.scope && t.scope->hti) {
        SetFocus(m_hwndTree);
        TreeView_EditLabel(m_hwndTree, t.scope->hti);
      }
      return S_OK;
    default: return S_FALSE;  // cut, copy and paste: not between snap-ins here
  }
}

HRESULT Console::Rename(const Target& t, LPCWSTR pszName) {
  if (!t.snapin || !pszName) return E_INVALIDARG;
  CComPtr<IDataObject> spData;
  HRESULT hr = DataObject(t.snapin, t.cookie, t.type, &spData);
  if (FAILED(hr)) return hr;
  hr = NotifyComponent(t.snapin, spData, MMCN_RENAME, 0, (LPARAM)pszName);
  if (hr == S_OK) {
    if (t.result) RefreshResult(t.result);
    if (t.scope && !t.result) RefreshScope(t.scope);
  }
  return hr;
}

// The pages of the snap-in (its component's for a result item) and of
// its property sheet extensions, in one modeless sheet.
HRESULT Console::Properties(const Target& t, HWND* phSheet) {
  if (phSheet) *phSheet = NULL;
  if (!t.snapin) return E_UNEXPECTED;
  CComPtr<IDataObject> spData;
  HRESULT hr = DataObject(t.snapin, t.cookie, t.type, &spData);
  if (FAILED(hr)) return hr;
  CComObject<SheetSite>* pSheet = nullptr;
  hr = CComObject<SheetSite>::CreateInstance(&pSheet);
  if (FAILED(hr)) return hr;
  CComPtr<IPropertySheetCallback> spCallback(pSheet);
  std::vector<IUnknown*> exts;
  if (t.type == CCT_RESULT)
    exts.push_back(t.snapin->component);
  else
    exts.push_back(t.snapin->data);
  for (Snapin* e : Extensions(NodeType(spData), L"PropertySheet"))
    if (e != t.snapin) exts.push_back(e->data);
  auto handle = std::make_unique<WINPORT_MMC_NOTIFY>();
  handle->cbSize = sizeof(WINPORT_MMC_NOTIFY);
  handle->hwnd = m_hwndMain;
  handle->lUser = (LPARAM)t.snapin;
  for (IUnknown* pExt : exts) {
    CComQIPtr<IExtendPropertySheet> spExt(pExt);
    if (!spExt || spExt->QueryPagesFor(spData) != S_OK) continue;
    spExt->CreatePropertyPages(spCallback, (LONG_PTR)handle.get(), spData);
  }
  if (pSheet->m_pages.empty()) return S_FALSE;
  std::wstring title = t.result ? ResultText(t.result, 0) : DisplayName(t.scope);
  title += L" Properties";
  PROPSHEETHEADERW psh = {};
  psh.dwSize = sizeof(psh);
  psh.dwFlags = PSH_MODELESS | PSH_NOAPPLYNOW;
  psh.hwndParent = m_hwndMain;
  psh.pszCaption = title.c_str();
  psh.nPages = (UINT)pSheet->m_pages.size();
  psh.phpage = pSheet->m_pages.data();
  HWND h = (HWND)PropertySheetW(&psh);
  if (!h) return E_FAIL;
  m_handles.push_back(std::move(handle));
  if (phSheet) *phSheet = h;
  return S_OK;
}

HRESULT Console::ToolbarCommand(ToolbarSite* p, int idCommand) {
  if (!p || !p->m_ext) return E_INVALIDARG;
  Target t = Current();
  CComPtr<IDataObject> spData;
  if (t.snapin) DataObject(t.snapin, t.cookie, t.type, &spData);
  return p->m_ext->ControlbarNotify(MMCN_BTN_CLICK, (LPARAM)(IDataObject*)spData, idCommand);
}

void Console::Attach(ToolbarSite* p) {
  if (std::find(m_attached.begin(), m_attached.end(), p) == m_attached.end()) {
    p->AddRef();
    m_attached.push_back(p);
  }
  p->m_attached = true;
  p->Create();
  if (p->m_hwnd) ShowWindow(p->m_hwnd, SW_SHOWNA);
  LayoutToolbars();
}

void Console::Detach(ToolbarSite* p) {
  auto it = std::find(m_attached.begin(), m_attached.end(), p);
  p->m_attached = false;
  if (p->m_hwnd) ShowWindow(p->m_hwnd, SW_HIDE);
  if (it != m_attached.end()) {
    m_attached.erase(it);
    LayoutToolbars();
    p->Release();
  }
}

void Console::Forget(ToolbarSite* p) {
  for (auto& s : m_snapins) {
    auto& v = s->toolbars;
    v.erase(std::remove(v.begin(), v.end(), p), v.end());
  }
}

// The attached toolbars side by side in the frame's toolbar row.
void Console::LayoutToolbars() {
  if (!m_hwndToolbarHost) return;
  RECT rc;
  GetClientRect(m_hwndToolbarHost, &rc);
  int x = 0;
  for (ToolbarSite* p : m_attached) {
    if (!p->m_hwnd) continue;
    SIZE sz = {0, 0};
    SendMessageW(p->m_hwnd, TB_GETMAXSIZE, 0, (LPARAM)&sz);
    if (sz.cx <= 0) sz.cx = 24 * (int)p->m_buttons.size();
    SetWindowPos(p->m_hwnd, NULL, x, 0, sz.cx, rc.bottom - rc.top, SWP_NOZORDER | SWP_NOACTIVATE);
    x += sz.cx + 4;
  }
}

// ---------------------------------------------------------------------
// The frame's messages.

bool Console::OnNotify(NMHDR* pnm, LRESULT* pResult) {
  *pResult = 0;
  if (m_hwndTree && pnm->hwndFrom == m_hwndTree) {
    switch (pnm->code) {
      case TVN_GETDISPINFOW: {
        NMTVDISPINFOW* p = (NMTVDISPINFOW*)pnm;
        ScopeItem* s = (ScopeItem*)p->item.lParam;
        if ((p->item.mask & TVIF_TEXT) && s && p->item.cchTextMax > 0) {
          std::wstring name = s == &m_root ? m_root.name : DisplayName(s);
          lstrcpynW(p->item.pszText, name.c_str(), p->item.cchTextMax);
        }
        return true;
      }
      case TVN_ITEMEXPANDINGW: {
        NMTREEVIEWW* p = (NMTREEVIEWW*)pnm;
        if (p->action & TVE_EXPAND) Expand((ScopeItem*)p->itemNew.lParam);
        return true;
      }
      case TVN_SELCHANGEDW: {
        NMTREEVIEWW* p = (NMTREEVIEWW*)pnm;
        if (p->itemNew.lParam) Select((ScopeItem*)p->itemNew.lParam);
        return true;
      }
      case TVN_BEGINLABELEDITW: *pResult = !VerbEnabled(MMC_VERB_RENAME); return true;
      case TVN_ENDLABELEDITW: {
        NMTVDISPINFOW* p = (NMTVDISPINFOW*)pnm;
        if (p->item.pszText) {
          Target t;
          t.scope = (ScopeItem*)p->item.lParam;
          t.snapin = t.scope ? t.scope->owner : nullptr;
          t.cookie = t.scope ? t.scope->lParam : 0;
          t.type = CCT_SCOPE;
          Rename(t, p->item.pszText);
        }
        *pResult = FALSE;  // the snap-in's display name stays what it says
        return true;
      }
      case NM_RCLICK: {
        POINT pt;
        GetCursorPos(&pt);
        TVHITTESTINFO hit = {};
        hit.pt = pt;
        ScreenToClient(m_hwndTree, &hit.pt);
        HTREEITEM h = TreeView_HitTest(m_hwndTree, &hit);
        if (h) TreeView_SelectItem(m_hwndTree, h);
        m_selectedResult = nullptr;
        ContextMenu(Current(), pt);
        *pResult = TRUE;
        return true;
      }
    }
  }
  if (m_hwndList && pnm->hwndFrom == m_hwndList) {
    switch (pnm->code) {
      case LVN_GETDISPINFOW: {
        NMLVDISPINFOW* p = (NMLVDISPINFOW*)pnm;
        ResultItem* r = ResultAt(p->item.iItem);
        if ((p->item.mask & LVIF_TEXT) && r && p->item.cchTextMax > 0)
          lstrcpynW(p->item.pszText, ResultText(r, p->item.iSubItem).c_str(), p->item.cchTextMax);
        if ((p->item.mask & LVIF_IMAGE) && r) p->item.iImage = r->nImage;
        return true;
      }
      case LVN_ITEMCHANGED: {
        NMLISTVIEW* p = (NMLISTVIEW*)pnm;
        if ((p->uChanged & LVIF_STATE) && (p->uNewState & LVIS_SELECTED) && !(p->uOldState & LVIS_SELECTED))
          SelectResult(ResultAt(p->iItem));
        return true;
      }
      case NM_DBLCLK: {
        NMITEMACTIVATE* p = (NMITEMACTIVATE*)pnm;
        if (ResultItem* r = ResultAt(p->iItem)) OpenResult(r);
        return true;
      }
      case LVN_COLUMNCLICK: {
        // The console sorts (the snap-in's IResultDataCompare, if it has
        // one, compares); a second click on the column reverses it.
        NMLISTVIEW* p = (NMLISTVIEW*)pnm;
        Snapin* s = m_selected ? m_selected->owner : nullptr;
        m_sortDescending = p->iSubItem == m_sortColumn && !m_sortDescending;
        m_sortColumn = p->iSubItem;
        DWORD dwOptions = m_sortDescending ? RSI_DESCENDING : 0;
        if (s && s->component) {
          CComPtr<IDataObject> spData;
          if (SUCCEEDED(DataObject(s, m_selected->lParam, CCT_SCOPE, &spData)))
            NotifyComponent(s, spData, MMCN_COLUMN_CLICK, p->iSubItem, dwOptions);
        }
        SortResults(s, p->iSubItem, dwOptions, 0);
        return true;
      }
      case LVN_BEGINLABELEDITW: *pResult = !VerbEnabled(MMC_VERB_RENAME); return true;
      case LVN_ENDLABELEDITW: {
        NMLVDISPINFOW* p = (NMLVDISPINFOW*)pnm;
        if (p->item.pszText) {
          Target t = Current();
          Rename(t, p->item.pszText);
        }
        *pResult = FALSE;
        return true;
      }
      case NM_RCLICK: {
        POINT pt;
        GetCursorPos(&pt);
        ContextMenu(Current(), pt);
        *pResult = TRUE;
        return true;
      }
    }
  }
  return false;
}

bool Console::OnMessage(UINT msg, WPARAM wp, LPARAM lp, LRESULT* pResult) {
  *pResult = 0;
  if (msg == m_msgChange) {
    WINPORT_MMC_NOTIFY* h = (WINPORT_MMC_NOTIFY*)wp;
    for (auto& p : m_handles)
      if (p.get() == h) {
        Snapin* s = (Snapin*)h->lUser;
        for (auto& q : m_snapins)
          if (q.get() == s && s->component) {
            // The component data's for a node's pages; MMC tells the
            // component whose data object made them, here the one view's.
            s->component->Notify(NULL, MMCN_PROPERTY_CHANGE, FALSE, lp);
            if (s->data) s->data->Notify(NULL, MMCN_PROPERTY_CHANGE, TRUE, lp);
          }
      }
    return true;
  }
  if (msg == m_msgFree) {
    WINPORT_MMC_NOTIFY* h = (WINPORT_MMC_NOTIFY*)wp;
    for (size_t i = 0; i < m_handles.size(); i++)
      if (m_handles[i].get() == h) {
        m_handles.erase(m_handles.begin() + i);
        break;
      }
    return true;
  }
  if (msg == m_msgHelp) {
    m_helpTopic = lp ? (LPCWSTR)lp : L"";
    return true;
  }
  return false;
}

// ---------------------------------------------------------------------
// The console file: a line of its own, then for each snap-in its class
// ID and what it saved, in hexadecimal.

bool Console::Dirty() {
  if (m_dirty) return true;
  for (auto& s : m_snapins) {
    CComQIPtr<IPersistStream> sp(s->data);
    if (sp && sp->IsDirty() == S_OK) return true;
    CComQIPtr<IPersistStreamInit> spi(s->data);
    if (spi && spi->IsDirty() == S_OK) return true;
  }
  return false;
}

HRESULT Console::Save(LPCWSTR pszPath) {
  std::string out = std::string(kFileMagic) + "\n";
  for (auto& s : m_snapins) {
    if (s->extension) continue;
    char sz[64];
    std::wstring g = GuidString(s->clsid);
    out += "snapin ";
    out += std::string(g.begin(), g.end());
    CComPtr<IStream> spStream;
    if (SUCCEEDED(CreateStreamOnHGlobal(NULL, TRUE, &spStream))) {
      HRESULT hr = E_NOINTERFACE;
      CComQIPtr<IPersistStream> sp(s->data);
      CComQIPtr<IPersistStreamInit> spi(s->data);
      if (sp)
        hr = sp->Save(spStream, TRUE);
      else if (spi)
        hr = spi->Save(spStream, TRUE);
      if (SUCCEEDED(hr)) {
        HGLOBAL h = NULL;
        GetHGlobalFromStream(spStream, &h);
        STATSTG st = {};
        spStream->Stat(&st, STATFLAG_NONAME);
        const BYTE* p = (const BYTE*)GlobalLock(h);
        out += " ";
        for (ULONG i = 0; p && i < st.cbSize.LowPart; i++) {
          snprintf(sz, sizeof(sz), "%02x", p[i]);
          out += sz;
        }
        if (h) GlobalUnlock(h);
      }
    }
    out += "\n";
  }
  HANDLE hFile = CreateFileW(pszPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
  if (hFile == INVALID_HANDLE_VALUE) return HRESULT_FROM_WIN32(GetLastError());
  DWORD n = 0;
  BOOL ok = WriteFile(hFile, out.data(), (DWORD)out.size(), &n, NULL);
  CloseHandle(hFile);
  if (!ok || n != out.size()) return E_FAIL;
  m_dirty = false;
  return S_OK;
}

HRESULT Console::Load(LPCWSTR pszPath) {
  HANDLE hFile = CreateFileW(pszPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
  if (hFile == INVALID_HANDLE_VALUE) return HRESULT_FROM_WIN32(GetLastError());
  std::string text;
  char buf[4096];
  DWORD n = 0;
  while (ReadFile(hFile, buf, sizeof(buf), &n, NULL) && n > 0) text.append(buf, n);
  CloseHandle(hFile);
  size_t eol = text.find('\n');
  if (text.compare(0, eol, kFileMagic) != 0) return E_INVALIDARG;
  Select(&m_root);
  RemoveAll();
  HRESULT result = S_OK;
  for (size_t pos = eol; pos != std::string::npos && pos < text.size();) {
    size_t next = text.find('\n', pos + 1);
    std::string line = text.substr(pos + 1, next == std::string::npos ? std::string::npos : next - pos - 1);
    pos = next;
    if (line.compare(0, 7, "snapin ") != 0) continue;
    size_t sp = line.find(' ', 7);
    std::string g = line.substr(7, sp == std::string::npos ? std::string::npos : sp - 7);
    std::wstring wg(g.begin(), g.end());
    CLSID clsid;
    if (FAILED(CLSIDFromString(wg.c_str(), &clsid))) continue;
    CComPtr<IComponentData> spData;
    HRESULT hr = CoCreateInstance(clsid, NULL, CLSCTX_INPROC_SERVER, IID_IComponentData, (void**)&spData);
    if (FAILED(hr)) {
      result = S_FALSE;  // a snap-in no longer registered: the others load
      continue;
    }
    // Its saved state before Initialize, as MMC loads it.
    if (sp != std::string::npos) {
      std::string hex = line.substr(sp + 1);
      CComPtr<IStream> spStream;
      if (SUCCEEDED(CreateStreamOnHGlobal(NULL, TRUE, &spStream))) {
        for (size_t i = 0; i + 1 < hex.size(); i += 2) {
          BYTE b = (BYTE)strtoul(hex.substr(i, 2).c_str(), NULL, 16);
          spStream->Write(&b, 1, NULL);
        }
        LARGE_INTEGER zero = {};
        spStream->Seek(zero, STREAM_SEEK_SET, NULL);
        CComQIPtr<IPersistStream> spp(spData);
        CComQIPtr<IPersistStreamInit> spi(spData);
        if (spp)
          spp->Load(spStream);
        else if (spi)
          spi->Load(spStream);
      }
    } else {
      CComQIPtr<IPersistStreamInit> spi(spData);
      if (spi) spi->InitNew();
    }
    if (FAILED(AddSnapinObject(spData, clsid))) result = S_FALSE;
  }
  m_dirty = false;
  return result;
}

// ---------------------------------------------------------------------
// The site: IConsole2.

STDMETHODIMP Site::SetHeader(LPHEADERCTRL) { return S_OK; }  // the site is the header
STDMETHODIMP Site::SetToolbar(LPTOOLBAR) { return S_OK; }   // (obsolete in MMC 1.1)

STDMETHODIMP Site::QueryResultView(LPUNKNOWN* pUnknown) {
  if (!pUnknown) return E_POINTER;
  *pUnknown = NULL;
  return E_NOTIMPL;  // the list is the console's, not a control's
}

static HRESULT MakeImages(HIMAGELIST hSmall, HIMAGELIST hLarge, LPIMAGELIST* pp) {
  if (!pp) return E_POINTER;
  *pp = NULL;
  CComObject<ImageListSite>* p = nullptr;
  HRESULT hr = CComObject<ImageListSite>::CreateInstance(&p);
  if (FAILED(hr)) return hr;
  p->m_small = hSmall;
  p->m_large = hLarge;
  return p->QueryInterface(IID_IImageList, (void**)pp);
}

STDMETHODIMP Site::QueryScopeImageList(LPIMAGELIST* pp) {
  return MakeImages(m_console->ScopeImages(false), m_console->ScopeImages(true), pp);
}

STDMETHODIMP Site::QueryResultImageList(LPIMAGELIST* pp) {
  return MakeImages(m_console->ResultImages(false), m_console->ResultImages(true), pp);
}

STDMETHODIMP Site::UpdateAllViews(LPDATAOBJECT lpDataObject, LPARAM data, LONG_PTR hint) {
  m_console->UpdateAllViews(m_snapin, lpDataObject, data, hint);
  return S_OK;
}

STDMETHODIMP Site::MessageBox(LPCWSTR lpszText, LPCWSTR lpszTitle, UINT fuStyle, int* piRetval) {
  int r = ::MessageBoxW(m_console->Main(), lpszText, lpszTitle, fuStyle);
  if (piRetval) *piRetval = r;
  return r ? S_OK : E_FAIL;
}

STDMETHODIMP Site::QueryConsoleVerb(LPCONSOLEVERB* pp) {
  if (!pp) return E_POINTER;
  return QueryInterface(IID_IConsoleVerb, (void**)pp);
}

STDMETHODIMP Site::SelectScopeItem(HSCOPEITEM hScopeItem) {
  ScopeItem* p = m_console->FindScope(hScopeItem);
  if (!p) return E_INVALIDARG;
  return m_console->Select(p);
}

STDMETHODIMP Site::GetMainWindow(HWND* phwnd) {
  if (!phwnd) return E_POINTER;
  *phwnd = m_console->Main();
  return S_OK;
}

STDMETHODIMP Site::NewWindow(HSCOPEITEM, unsigned long) { return E_NOTIMPL; }  // one view

STDMETHODIMP Site::Expand(HSCOPEITEM hItem, BOOL bExpand) {
  ScopeItem* p = m_console->FindScope(hItem);
  if (!p) return E_INVALIDARG;
  HRESULT hr = m_console->Expand(p);
  if (m_console->Tree() && p->hti) TreeView_Expand(m_console->Tree(), p->hti, bExpand ? TVE_EXPAND : TVE_COLLAPSE);
  return hr;
}

STDMETHODIMP Site::IsTaskpadViewPreferred() { return S_FALSE; }

STDMETHODIMP Site::SetStatusText(LPOLESTR pszStatusText) {
  m_console->SetStatus(pszStatusText);
  return S_OK;
}

// ---------------------------------------------------------------------
// IConsoleNameSpace2.

STDMETHODIMP Site::InsertItem(LPSCOPEDATAITEM item) {
  if (!item) return E_POINTER;
  ScopeItem* rel = m_console->FindScope(item->relativeID);
  if (!rel) return E_INVALIDARG;
  ScopeItem* parent = rel;
  ScopeItem* after = nullptr;
  if (item->mask & (SDI_PREVIOUS | SDI_NEXT | SDI_FIRST)) {
    if (item->mask & SDI_FIRST) {
      after = nullptr;  // (inserted first below)
    } else {
      parent = rel->parent;
      if (!parent) return E_INVALIDARG;
    }
  }
  auto p = std::make_unique<ScopeItem>();
  p->owner = m_snapin;
  p->parent = parent;
  if (item->mask & SDI_STR) {
    if (item->displayname == MMC_CALLBACK)
      p->nameCallback = true;
    else if (item->displayname)
      p->name = item->displayname;
  }
  if (item->mask & SDI_IMAGE) p->nImage = item->nImage;
  p->nOpenImage = (item->mask & SDI_OPENIMAGE) ? item->nOpenImage : p->nImage;
  if (item->mask & SDI_STATE) p->nState = item->nState;
  if (item->mask & SDI_PARAM) p->lParam = item->lParam;
  p->cChildren = (item->mask & SDI_CHILDREN) ? item->cChildren : 1;
  ScopeItem* raw = p.get();
  auto& v = parent->children;
  size_t at = v.size();
  if (item->mask & SDI_FIRST) {
    at = 0;
  } else if (item->mask & (SDI_PREVIOUS | SDI_NEXT)) {
    for (size_t i = 0; i < v.size(); i++)
      if (v[i].get() == rel) at = (item->mask & SDI_PREVIOUS) ? i : i + 1;
    if (at > 0) after = v[at - 1].get();
  }
  v.insert(v.begin() + at, std::move(p));
  if (at == 0 && v.size() > 1) {
    // First: the tree item goes before the old first one.
    m_console->InsertScope(raw, nullptr);
    if (m_console->Tree() && raw->hti) {
      // A tree view inserts after an item or first.
      SendMessageW(m_console->Tree(), TVM_DELETEITEM, 0, (LPARAM)raw->hti);
      TVINSERTSTRUCTW tvi = {};
      tvi.hParent = parent->hti;
      tvi.hInsertAfter = TVI_FIRST;
      tvi.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_CHILDREN | TVIF_IMAGE | TVIF_SELECTEDIMAGE;
      tvi.item.pszText = LPSTR_TEXTCALLBACKW;
      tvi.item.cChildren = raw->cChildren > 0 ? 1 : 0;
      tvi.item.iImage = raw->nImage;
      tvi.item.iSelectedImage = raw->nOpenImage;
      tvi.item.lParam = (LPARAM)raw;
      raw->hti = (HTREEITEM)SendMessageW(m_console->Tree(), TVM_INSERTITEMW, 0, (LPARAM)&tvi);
    }
  } else {
    m_console->InsertScope(raw, after);
  }
  item->ID = raw->Id();
  return S_OK;
}

STDMETHODIMP Site::DeleteItem(HSCOPEITEM hItem, long fDeleteThis) {
  ScopeItem* p = m_console->FindScope(hItem);
  if (!p || p == m_console->Root()) return E_INVALIDARG;
  if (fDeleteThis && p->isStatic) return E_INVALIDARG;  // a static node goes with its snap-in
  m_console->RemoveScopeChildren(p, fDeleteThis != 0);
  if (!fDeleteThis) {
    p->expandedOnce = false;
    m_console->RefreshScope(p);
  }
  return S_OK;
}

STDMETHODIMP Site::SetItem(LPSCOPEDATAITEM item) {
  if (!item) return E_POINTER;
  ScopeItem* p = m_console->FindScope(item->ID);
  if (!p) return E_INVALIDARG;
  if (item->mask & SDI_STR) {
    p->nameCallback = item->displayname == MMC_CALLBACK;
    p->name = !p->nameCallback && item->displayname ? item->displayname : L"";
  }
  if (item->mask & SDI_IMAGE) p->nImage = item->nImage;
  if (item->mask & SDI_OPENIMAGE) p->nOpenImage = item->nOpenImage;
  if (item->mask & SDI_STATE) p->nState = item->nState;
  if (item->mask & SDI_PARAM) p->lParam = item->lParam;
  if (item->mask & SDI_CHILDREN) p->cChildren = item->cChildren;
  m_console->RefreshScope(p);
  return S_OK;
}

STDMETHODIMP Site::GetItem(LPSCOPEDATAITEM item) {
  if (!item) return E_POINTER;
  ScopeItem* p = m_console->FindScope(item->ID);
  if (!p) return E_INVALIDARG;
  if (item->mask & SDI_STR) item->displayname = p->nameCallback ? MMC_CALLBACK : (LPOLESTR)p->name.c_str();
  if (item->mask & SDI_IMAGE) item->nImage = p->nImage;
  if (item->mask & SDI_OPENIMAGE) item->nOpenImage = p->nOpenImage;
  if (item->mask & SDI_STATE) item->nState = p->nState;
  if (item->mask & SDI_PARAM) item->lParam = p->lParam;
  if (item->mask & SDI_CHILDREN) item->cChildren = p->cChildren;
  return S_OK;
}

STDMETHODIMP Site::GetChildItem(HSCOPEITEM item, HSCOPEITEM* pChild, MMC_COOKIE* pCookie) {
  ScopeItem* p = m_console->FindScope(item);
  if (!p || !pChild) return E_INVALIDARG;
  *pChild = p->children.empty() ? 0 : p->children[0]->Id();
  if (pCookie) *pCookie = p->children.empty() ? 0 : p->children[0]->lParam;
  return *pChild ? S_OK : S_FALSE;
}

STDMETHODIMP Site::GetNextItem(HSCOPEITEM item, HSCOPEITEM* pNext, MMC_COOKIE* pCookie) {
  ScopeItem* p = m_console->FindScope(item);
  if (!p || !p->parent || !pNext) return E_INVALIDARG;
  *pNext = 0;
  auto& v = p->parent->children;
  for (size_t i = 0; i + 1 < v.size(); i++)
    if (v[i].get() == p) {
      *pNext = v[i + 1]->Id();
      if (pCookie) *pCookie = v[i + 1]->lParam;
    }
  return *pNext ? S_OK : S_FALSE;
}

STDMETHODIMP Site::GetParentItem(HSCOPEITEM item, HSCOPEITEM* pParent, MMC_COOKIE* pCookie) {
  ScopeItem* p = m_console->FindScope(item);
  if (!p || !pParent) return E_INVALIDARG;
  *pParent = p->parent && p->parent != m_console->Root() ? p->parent->Id() : 0;
  if (pCookie) *pCookie = p->parent ? p->parent->lParam : 0;
  return *pParent ? S_OK : S_FALSE;
}

STDMETHODIMP Site::Expand(HSCOPEITEM hItem) {
  ScopeItem* p = m_console->FindScope(hItem);
  if (!p) return E_INVALIDARG;
  return m_console->Expand(p);
}

STDMETHODIMP Site::AddExtension(HSCOPEITEM hItem, LPCLSID lpClsid) {
  ScopeItem* p = m_console->FindScope(hItem);
  if (!p || !lpClsid || !p->owner) return E_INVALIDARG;
  Snapin* s = nullptr;
  for (auto& q : m_console->Snapins())
    if (InlineIsEqualGUID(q->clsid, *lpClsid)) s = q.get();
  if (!s) {
    CComPtr<IComponentData> spData;
    HRESULT hr = CoCreateInstance(*lpClsid, NULL, CLSCTX_INPROC_SERVER, IID_IComponentData, (void**)&spData);
    if (FAILED(hr)) return hr;
    // (Loaded as a namespace extension of this node.)
    hr = m_console->AddSnapinObject(spData, *lpClsid, &s);
    if (FAILED(hr)) return hr;
  }
  CComPtr<IDataObject> spData;
  HRESULT hr = m_console->DataObject(p->owner, p->lParam, CCT_SCOPE, &spData);
  if (FAILED(hr)) return hr;
  return s->data->Notify(spData, MMCN_EXPAND, TRUE, p->Id());
}

// ---------------------------------------------------------------------
// IResultData.

int Site::Index(HRESULTITEM id) { return m_console->ResultIndex(m_console->FindResult(id)); }

STDMETHODIMP Site::InsertItem(LPRESULTDATAITEM item) {
  if (!item) return E_POINTER;
  if (item->bScopeItem) return E_INVALIDARG;  // the console lists the nodes itself
  auto p = std::make_unique<ResultItem>();
  p->owner = m_snapin;
  if (item->mask & RDI_STR) {
    p->strCallback = item->str == MMC_CALLBACK;
    if (!p->strCallback && item->str) p->str = item->str;
  } else {
    p->strCallback = true;
  }
  if (item->mask & RDI_IMAGE) p->nImage = item->nImage == MMC_IMAGECALLBACK ? 0 : item->nImage;
  if (item->mask & RDI_STATE) p->nState = item->nState;
  if (item->mask & RDI_PARAM) p->lParam = item->lParam;
  if (item->mask & RDI_INDENT) p->iIndent = item->iIndent;
  ResultItem* raw = p.get();
  m_console->InsertResult(std::move(p));
  item->itemID = raw->Id();
  return S_OK;
}

STDMETHODIMP Site::DeleteItem(HRESULTITEM itemID, int nCol) {
  if (nCol != 0) return E_INVALIDARG;
  ResultItem* p = m_console->FindResult(itemID);
  if (!p || p->bScopeItem) return E_INVALIDARG;
  m_console->RemoveResult(p);
  return S_OK;
}

STDMETHODIMP Site::FindItemByLParam(LPARAM lParam, HRESULTITEM* pItemID) {
  if (!pItemID) return E_POINTER;
  *pItemID = 0;
  for (auto& r : m_console->Results())
    if (!r->bScopeItem && r->owner == m_snapin && r->lParam == lParam) {
      *pItemID = r->Id();
      return S_OK;
    }
  return E_FAIL;
}

STDMETHODIMP Site::DeleteAllRsltItems() {
  for (size_t i = m_console->Results().size(); i-- > 0;) {
    ResultItem* r = m_console->Results()[i].get();
    if (!r->bScopeItem) m_console->RemoveResult(r);
  }
  return S_OK;
}

STDMETHODIMP Site::SetItem(LPRESULTDATAITEM item) {
  if (!item) return E_POINTER;
  ResultItem* p = m_console->FindResult(item->itemID);
  if (!p) return E_INVALIDARG;
  if ((item->mask & RDI_STR) && item->nCol == 0 && !p->bScopeItem) {
    p->strCallback = item->str == MMC_CALLBACK;
    p->str = !p->strCallback && item->str ? item->str : L"";
  }
  if (item->mask & RDI_IMAGE) p->nImage = item->nImage;
  if (item->mask & RDI_STATE) p->nState = item->nState;
  if ((item->mask & RDI_PARAM) && !p->bScopeItem) p->lParam = item->lParam;
  m_console->RefreshResult(p);
  return S_OK;
}

STDMETHODIMP Site::GetItem(LPRESULTDATAITEM item) {
  if (!item) return E_POINTER;
  ResultItem* p = item->itemID ? m_console->FindResult(item->itemID) : m_console->ResultAt(item->nIndex);
  if (!p) return E_INVALIDARG;
  item->itemID = p->Id();
  item->bScopeItem = p->bScopeItem;
  item->nIndex = m_console->ResultIndex(p);
  if (item->mask & RDI_STR) item->str = p->strCallback ? MMC_CALLBACK : (LPOLESTR)p->str.c_str();
  if (item->mask & RDI_IMAGE) item->nImage = p->nImage;
  if (item->mask & RDI_PARAM) item->lParam = p->lParam;
  if (item->mask & RDI_INDENT) item->iIndent = p->iIndent;
  if (item->mask & RDI_STATE) {
    UINT st = p->nState;
    HWND hList = m_console->List();
    if (hList) st = ListView_GetItemState(hList, item->nIndex, LVIS_SELECTED | LVIS_FOCUSED);
    item->nState = st;
  }
  return S_OK;
}

// The next item after nIndex (-1: the first) in the state nState asks
// for (LVIS_SELECTED: the selected ones), as in MMC.
STDMETHODIMP Site::GetNextItem(LPRESULTDATAITEM item) {
  if (!item) return E_POINTER;
  const auto& v = m_console->Results();
  HWND hList = m_console->List();
  for (int i = item->nIndex + 1; i < (int)v.size(); i++) {
    UINT st = hList ? ListView_GetItemState(hList, i, LVIS_SELECTED | LVIS_FOCUSED) : v[i]->nState;
    if (item->nState && !(st & item->nState)) continue;
    item->nIndex = i;
    item->itemID = v[i]->Id();
    item->bScopeItem = v[i]->bScopeItem;
    item->lParam = v[i]->lParam;
    item->nState = st;
    if (item->mask & RDI_STR) item->str = v[i]->strCallback ? MMC_CALLBACK : (LPOLESTR)v[i]->str.c_str();
    if (item->mask & RDI_IMAGE) item->nImage = v[i]->nImage;
    return S_OK;
  }
  item->nIndex = -1;
  return S_FALSE;
}

STDMETHODIMP Site::ModifyItemState(int nIndex, HRESULTITEM itemID, UINT uAdd, UINT uRemove) {
  ResultItem* p = itemID ? m_console->FindResult(itemID) : m_console->ResultAt(nIndex);
  if (!p) return E_INVALIDARG;
  p->nState = (p->nState | uAdd) & ~uRemove;
  int i = m_console->ResultIndex(p);
  if (HWND hList = m_console->List()) {
    UINT mask = uAdd | uRemove;
    ListView_SetItemState(hList, i, uAdd, mask);
  }
  if (uAdd & LVIS_SELECTED) m_console->SelectResult(p);
  return S_OK;
}

STDMETHODIMP Site::ModifyViewStyle(MMC_RESULT_VIEW_STYLE add, MMC_RESULT_VIEW_STYLE remove) {
  HWND hList = m_console->List();
  if (!hList) return S_OK;
  LONG style = GetWindowLongW(hList, GWL_STYLE);
  if (add & MMC_SINGLESEL) style |= LVS_SINGLESEL;
  if (remove & MMC_SINGLESEL) style &= ~LVS_SINGLESEL;
  if (add & MMC_SHOWSELALWAYS) style |= LVS_SHOWSELALWAYS;
  if (remove & MMC_SHOWSELALWAYS) style &= ~LVS_SHOWSELALWAYS;
  if (add & MMC_NOSORTHEADER) style |= LVS_NOSORTHEADER;
  if (remove & MMC_NOSORTHEADER) style &= ~LVS_NOSORTHEADER;
  SetWindowLongW(hList, GWL_STYLE, style);
  return S_OK;
}

STDMETHODIMP Site::SetViewMode(long lViewMode) {
  m_console->SetViewMode(lViewMode);
  return S_OK;
}

STDMETHODIMP Site::GetViewMode(long* lViewMode) {
  if (!lViewMode) return E_POINTER;
  *lViewMode = m_console->ViewMode();
  return S_OK;
}

STDMETHODIMP Site::UpdateItem(HRESULTITEM itemID) {
  ResultItem* p = m_console->FindResult(itemID);
  if (!p) return E_INVALIDARG;
  m_console->RefreshResult(p);
  return S_OK;
}

STDMETHODIMP Site::Sort(int nColumn, DWORD dwSortOptions, LPARAM lUserParam) {
  m_console->SortResults(m_snapin, nColumn, dwSortOptions, lUserParam);
  return S_OK;
}

STDMETHODIMP Site::SetDescBarText(LPOLESTR DescText) {
  m_console->SetDescBar(DescText);
  return S_OK;
}

STDMETHODIMP Site::SetItemCount(int, DWORD) { return E_NOTIMPL; }  // no owner-data lists

// ---------------------------------------------------------------------
// IHeaderCtrl2: the list's columns.

STDMETHODIMP Site::InsertColumn(int nCol, LPCWSTR title, int nFormat, int nWidth) {
  HWND hList = m_console->List();
  if (!hList) return S_OK;
  LVCOLUMNW col = {};
  col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT | LVCF_SUBITEM;
  col.pszText = (LPWSTR)(title ? title : L"");
  col.fmt = nFormat;
  col.cx = nWidth == MMCLV_AUTO || nWidth == AUTO_WIDTH ? 120 : nWidth == HIDE_COLUMN ? 0 : nWidth;
  col.iSubItem = nCol;
  if (SendMessageW(hList, LVM_INSERTCOLUMNW, nCol, (LPARAM)&col) < 0) return E_FAIL;
  for (int i = 0, n = ListView_GetItemCount(hList); i < n; i++) MarkCallbacks(hList, i);
  return S_OK;
}

STDMETHODIMP Site::DeleteColumn(int nCol) {
  HWND hList = m_console->List();
  return !hList || ListView_DeleteColumn(hList, nCol) ? S_OK : E_INVALIDARG;
}

STDMETHODIMP Site::SetColumnText(int nCol, LPCWSTR title) {
  HWND hList = m_console->List();
  if (!hList) return S_OK;
  LVCOLUMNW col = {};
  col.mask = LVCF_TEXT;
  col.pszText = (LPWSTR)(title ? title : L"");
  return SendMessageW(hList, LVM_SETCOLUMNW, nCol, (LPARAM)&col) ? S_OK : E_INVALIDARG;
}

STDMETHODIMP Site::GetColumnText(int nCol, LPOLESTR* pText) {
  if (!pText) return E_POINTER;
  *pText = NULL;
  HWND hList = m_console->List();
  if (!hList) return E_UNEXPECTED;
  WCHAR sz[256] = L"";
  LVCOLUMNW col = {};
  col.mask = LVCF_TEXT;
  col.pszText = sz;
  col.cchTextMax = 256;
  if (!SendMessageW(hList, LVM_GETCOLUMNW, nCol, (LPARAM)&col)) return E_INVALIDARG;
  size_t cb = (wcslen(sz) + 1) * sizeof(WCHAR);
  *pText = (LPOLESTR)CoTaskMemAlloc(cb);
  if (!*pText) return E_OUTOFMEMORY;
  memcpy(*pText, sz, cb);
  return S_OK;
}

STDMETHODIMP Site::SetColumnWidth(int nCol, int nWidth) {
  HWND hList = m_console->List();
  if (!hList) return S_OK;
  return ListView_SetColumnWidth(hList, nCol, nWidth == MMCLV_AUTO ? LVSCW_AUTOSIZE : nWidth) ? S_OK : E_INVALIDARG;
}

STDMETHODIMP Site::GetColumnWidth(int nCol, int* pWidth) {
  if (!pWidth) return E_POINTER;
  HWND hList = m_console->List();
  if (!hList) return E_UNEXPECTED;
  LVCOLUMNW col = {};
  col.mask = LVCF_WIDTH;
  if (!SendMessageW(hList, LVM_GETCOLUMNW, nCol, (LPARAM)&col)) return E_INVALIDARG;
  *pWidth = col.cx;
  return S_OK;
}

STDMETHODIMP Site::SetChangeTimeOut(unsigned long) { return S_OK; }
STDMETHODIMP Site::SetColumnFilter(UINT, DWORD, MMC_FILTERDATA*) { return E_NOTIMPL; }
STDMETHODIMP Site::GetColumnFilter(UINT, LPDWORD, MMC_FILTERDATA*) { return E_NOTIMPL; }

// ---------------------------------------------------------------------
// IConsoleVerb.

STDMETHODIMP Site::GetVerbState(MMC_CONSOLE_VERB eCmdID, MMC_BUTTON_STATE nState, BOOL* pState) {
  if (!pState) return E_POINTER;
  if (!ValidVerb(eCmdID)) return E_INVALIDARG;
  *pState = (m_console->m_verbs.states[VerbIndex(eCmdID)] & nState) != 0;
  return S_OK;
}

STDMETHODIMP Site::SetVerbState(MMC_CONSOLE_VERB eCmdID, MMC_BUTTON_STATE nState, BOOL bState) {
  if (!ValidVerb(eCmdID)) return E_INVALIDARG;
  BYTE& b = m_console->m_verbs.states[VerbIndex(eCmdID)];
  b = bState ? (BYTE)(b | nState) : (BYTE)(b & ~nState);
  return S_OK;
}

STDMETHODIMP Site::SetDefaultVerb(MMC_CONSOLE_VERB eCmdID) {
  if (eCmdID != MMC_VERB_NONE && !ValidVerb(eCmdID)) return E_INVALIDARG;
  m_console->m_verbs.def = eCmdID;
  return S_OK;
}

STDMETHODIMP Site::GetDefaultVerb(MMC_CONSOLE_VERB* peCmdID) {
  if (!peCmdID) return E_POINTER;
  *peCmdID = m_console->m_verbs.def;
  return S_OK;
}

// ---------------------------------------------------------------------
// IControlbar.

STDMETHODIMP Site::Create(MMC_CONTROL_TYPE nType, LPEXTENDCONTROLBAR pExtendControlbar, LPUNKNOWN* ppUnknown) {
  if (!ppUnknown) return E_POINTER;
  *ppUnknown = NULL;
  if (nType != TOOLBAR) return E_NOTIMPL;  // menu buttons and combo boxes: not yet
  if (!m_snapin) return E_UNEXPECTED;
  CComObject<ToolbarSite>* p = nullptr;
  HRESULT hr = CComObject<ToolbarSite>::CreateInstance(&p);
  if (FAILED(hr)) return hr;
  p->m_console = m_console;
  p->m_snapin = m_snapin;
  p->m_ext = pExtendControlbar;
  m_snapin->toolbars.push_back(p);
  return p->QueryInterface(IID_IUnknown, (void**)ppUnknown);
}

STDMETHODIMP Site::Attach(MMC_CONTROL_TYPE nType, LPUNKNOWN lpUnknown) {
  if (nType != TOOLBAR || !lpUnknown || !m_snapin) return E_INVALIDARG;
  for (ToolbarSite* p : m_snapin->toolbars)
    if (p->GetUnknown() == lpUnknown || (IUnknown*)static_cast<IToolbar*>(p) == lpUnknown) {
      m_console->Attach(p);
      return S_OK;
    }
  return E_INVALIDARG;
}

STDMETHODIMP Site::Detach(LPUNKNOWN lpUnknown) {
  if (!lpUnknown || !m_snapin) return E_INVALIDARG;
  for (ToolbarSite* p : m_snapin->toolbars)
    if (p->GetUnknown() == lpUnknown || (IUnknown*)static_cast<IToolbar*>(p) == lpUnknown) {
      m_console->Detach(p);
      return S_OK;
    }
  return E_INVALIDARG;
}

// ---------------------------------------------------------------------
// Image lists.

STDMETHODIMP ImageListSite::ImageListSetIcon(LONG_PTR* pIcon, long nLoc) {
  HICON hIcon = (HICON)pIcon;
  if (!hIcon) return E_INVALIDARG;
  for (HIMAGELIST h : {m_small, m_large}) {
    if (!h) continue;
    while (ImageList_GetImageCount(h) <= nLoc) ImageList_AddIcon(h, hIcon);
    ImageList_ReplaceIcon(h, nLoc, hIcon);
  }
  return S_OK;
}

STDMETHODIMP ImageListSite::ImageListSetStrip(LONG_PTR* pBMapSm, LONG_PTR* pBMapLg, long nStartLoc, COLORREF cMask) {
  struct {
    HIMAGELIST h;
    HBITMAP bmp;
  } lists[] = {{m_small, (HBITMAP)pBMapSm}, {m_large, (HBITMAP)pBMapLg}};
  for (auto& l : lists) {
    if (!l.h || !l.bmp) continue;
    BITMAP bm = {};
    GetObjectW(l.bmp, sizeof(bm), &bm);
    int cx = 0, cy = 0;
    ImageList_GetIconSize(l.h, &cx, &cy);
    int n = cx > 0 ? bm.bmWidth / cx : 0;
    // The strip's images at nStartLoc onwards: the list is padded to it.
    HIMAGELIST tmp = ImageList_Create(cx, cy, ILC_COLOR32 | ILC_MASK, n, 1);
    ImageList_AddMasked(tmp, l.bmp, cMask);
    for (int i = 0; i < n; i++) {
      HICON hi = ImageList_GetIcon(tmp, i, ILD_NORMAL);
      while (ImageList_GetImageCount(l.h) < nStartLoc + i) ImageList_AddIcon(l.h, hi);
      if (ImageList_GetImageCount(l.h) == nStartLoc + i)
        ImageList_AddIcon(l.h, hi);
      else
        ImageList_ReplaceIcon(l.h, nStartLoc + i, hi);
      DestroyIcon(hi);
    }
    ImageList_Destroy(tmp);
  }
  return S_OK;
}

// ---------------------------------------------------------------------
// Toolbars.

void ToolbarSite::FinalRelease() {
  if (m_console) m_console->Forget(this);
  if (m_hwnd && IsWindow(m_hwnd)) DestroyWindow(m_hwnd);
  if (m_images) ImageList_Destroy(m_images);
}

// The control, made when the toolbar is first attached (or at once in a
// frame that has a toolbar row).
void ToolbarSite::Create() {
  if (m_hwnd || !m_console || !m_console->ToolbarHost()) return;
  m_hwnd = CreateWindowExW(0, TOOLBARCLASSNAMEW, L"",
                           WS_CHILD | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | CCS_NODIVIDER | CCS_NORESIZE | CCS_NOPARENTALIGN,
                           0, 0, 0, 0, m_console->ToolbarHost(), NULL, NULL, NULL);
  if (!m_hwnd) return;
  SendMessageW(m_hwnd, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
  if (m_images) SendMessageW(m_hwnd, TB_SETIMAGELIST, 0, (LPARAM)m_images);
  SetWindowLongPtrW(m_hwnd, GWLP_USERDATA, (LONG_PTR)this);
  for (const Button& b : m_buttons) {
    TBBUTTON tb = {};
    tb.iBitmap = b.nBitmap;
    tb.idCommand = b.idCommand;
    tb.fsState = b.fsState;
    tb.fsStyle = b.fsType;
    tb.iString = (INT_PTR)b.tip.c_str();
    SendMessageW(m_hwnd, TB_ADDBUTTONSW, 1, (LPARAM)&tb);
  }
}

STDMETHODIMP ToolbarSite::AddBitmap(int nImages, HBITMAP hbmp, int cxSize, int cySize, COLORREF crMask) {
  if (!hbmp || nImages <= 0) return E_INVALIDARG;
  if (!m_images) m_images = ImageList_Create(cxSize, cySize, ILC_COLOR32 | ILC_MASK, nImages, 4);
  if (!m_images) return E_OUTOFMEMORY;
  if (ImageList_AddMasked(m_images, hbmp, crMask) < 0) return E_FAIL;
  if (m_hwnd) SendMessageW(m_hwnd, TB_SETIMAGELIST, 0, (LPARAM)m_images);
  return S_OK;
}

STDMETHODIMP ToolbarSite::AddButtons(int nButtons, LPMMCBUTTON lpButtons) {
  if (!lpButtons) return E_POINTER;
  for (int i = 0; i < nButtons; i++) {
    HRESULT hr = InsertButton((int)m_buttons.size(), &lpButtons[i]);
    if (FAILED(hr)) return hr;
  }
  return S_OK;
}

STDMETHODIMP ToolbarSite::InsertButton(int nIndex, LPMMCBUTTON p) {
  if (!p) return E_POINTER;
  if (nIndex < 0 || nIndex > (int)m_buttons.size()) return E_INVALIDARG;
  Button b;
  b.idCommand = p->idCommand;
  b.fsState = p->fsState;
  b.fsType = p->fsType;
  b.nBitmap = p->nBitmap;
  b.text = p->lpButtonText ? p->lpButtonText : L"";
  b.tip = p->lpTooltipText ? p->lpTooltipText : L"";
  m_buttons.insert(m_buttons.begin() + nIndex, b);
  if (m_hwnd) {
    TBBUTTON tb = {};
    tb.iBitmap = b.nBitmap;
    tb.idCommand = b.idCommand;
    tb.fsState = b.fsState;
    tb.fsStyle = b.fsType;
    tb.iString = (INT_PTR)m_buttons[nIndex].tip.c_str();
    SendMessageW(m_hwnd, TB_INSERTBUTTONW, nIndex, (LPARAM)&tb);
    if (m_console) m_console->LayoutToolbars();
  }
  return S_OK;
}

STDMETHODIMP ToolbarSite::DeleteButton(int nIndex) {
  if (nIndex < 0 || nIndex >= (int)m_buttons.size()) return E_INVALIDARG;
  m_buttons.erase(m_buttons.begin() + nIndex);
  if (m_hwnd) SendMessageW(m_hwnd, TB_DELETEBUTTON, nIndex, 0);
  return S_OK;
}

static BYTE TbState(MMC_BUTTON_STATE st) {
  switch (st) {
    case ENABLED: return TBSTATE_ENABLED;
    case CHECKED: return TBSTATE_CHECKED;
    case HIDDEN: return TBSTATE_HIDDEN;
    case INDETERMINATE: return TBSTATE_INDETERMINATE;
    case BUTTONPRESSED: return TBSTATE_PRESSED;
  }
  return 0;
}

STDMETHODIMP ToolbarSite::GetButtonState(int idCommand, MMC_BUTTON_STATE nState, BOOL* pState) {
  if (!pState) return E_POINTER;
  for (const Button& b : m_buttons)
    if (b.idCommand == idCommand && !(b.fsType & TBSTYLE_SEP)) {
      *pState = (b.fsState & TbState(nState)) != 0;
      return S_OK;
    }
  return E_INVALIDARG;
}

STDMETHODIMP ToolbarSite::SetButtonState(int idCommand, MMC_BUTTON_STATE nState, BOOL bState) {
  BYTE bit = TbState(nState);
  for (Button& b : m_buttons)
    if (b.idCommand == idCommand && !(b.fsType & TBSTYLE_SEP)) {
      b.fsState = bState ? (BYTE)(b.fsState | bit) : (BYTE)(b.fsState & ~bit);
      if (m_hwnd) SendMessageW(m_hwnd, TB_SETSTATE, idCommand, MAKELONG(b.fsState, 0));
      return S_OK;
    }
  return E_INVALIDARG;
}

// ---------------------------------------------------------------------
// Context menus and property sheets.

STDMETHODIMP MenuSite::AddItem(CONTEXTMENUITEM* pItem) {
  if (!pItem) return E_POINTER;
  // Only where the console allowed this snap-in to add.
  LONG ip = pItem->lInsertionPointID;
  if ((ip & CCM_INSERTIONPOINTID_MASK_SPECIAL) == (LONG)0xa0000000 ||
      (ip & CCM_INSERTIONPOINTID_MASK_SPECIAL) == (LONG)0x90000000) {
    long bit = 1L << (ip & CCM_INSERTIONPOINTID_MASK_FLAGINDEX);
    if (!(m_allowed & bit)) return E_INVALIDARG;
  }
  if (pItem->fSpecialFlags & CCM_SPECIAL_TESTONLY) return S_OK;
  if ((pItem->lCommandID & CCM_COMMANDID_MASK_RESERVED) && !(pItem->fSpecialFlags & CCM_SPECIAL_SEPARATOR))
    return E_INVALIDARG;
  MenuItem m;
  m.name = pItem->strName ? pItem->strName : L"";
  m.status = pItem->strStatusBarText ? pItem->strStatusBarText : L"";
  m.lCommandID = pItem->lCommandID;
  m.lInsertionPointID = ip;
  m.fFlags = pItem->fFlags;
  m.fSpecialFlags = pItem->fSpecialFlags;
  if (pItem->fSpecialFlags & CCM_SPECIAL_SEPARATOR) m.fFlags |= MF_SEPARATOR;
  m.owner = m_snapin;
  m.fromComponent = m_fromComponent;
  m_items->push_back(m);
  return S_OK;
}

STDMETHODIMP SheetSite::AddPage(HPROPSHEETPAGE hPage) {
  if (!hPage) return E_INVALIDARG;
  m_pages.push_back(hPage);
  return S_OK;
}

STDMETHODIMP SheetSite::RemovePage(HPROPSHEETPAGE hPage) {
  for (size_t i = 0; i < m_pages.size(); i++)
    if (m_pages[i] == hPage) {
      m_pages.erase(m_pages.begin() + i);
      return S_OK;
    }
  return E_INVALIDARG;
}

}  // namespace mmc
