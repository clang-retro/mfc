// console.h - the management console's node manager: the snap-ins it has
// loaded, its scope tree and result list, and the console's side of the
// MMC interfaces (IConsole2, IConsoleNameSpace2, IResultData,
// IHeaderCtrl2, IConsoleVerb, IImageList, IControlbar and IToolbar, the
// context menu and the property sheets) over a tree view, a list view
// and a toolbar the frame gives it.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#pragma once

#include <atlbase.h>
#include <atlcom.h>
#include <commctrl.h>
#include <mmc.h>
#include <memory>
#include <string>
#include <vector>

namespace mmc {

class Console;
struct Snapin;
class Site;
class ToolbarSite;

// A node of the scope tree. Each belongs to the snap-in that inserted it
// (a snap-in's static node, cookie 0, to that snap-in too); the console's
// own root belongs to none.
struct ScopeItem {
  Snapin* owner = nullptr;
  LPARAM lParam = 0;
  std::wstring name;
  bool nameCallback = false;
  int nImage = 0, nOpenImage = 0;
  UINT nState = 0;
  int cChildren = 0;
  bool isStatic = false;
  bool expandedOnce = false;
  ScopeItem* parent = nullptr;
  std::vector<std::unique_ptr<ScopeItem>> children;
  HTREEITEM hti = nullptr;
  HSCOPEITEM Id() const { return (HSCOPEITEM)this; }
};

// A row of the result list: one of the selected node's children or an
// item the snap-in inserted.
struct ResultItem {
  Snapin* owner = nullptr;
  bool bScopeItem = false;
  ScopeItem* scope = nullptr;
  LPARAM lParam = 0;
  std::wstring str;
  bool strCallback = false;
  int nImage = 0;
  UINT nState = 0;
  int iIndent = 0;
  HRESULTITEM Id() const { return (HRESULTITEM)this; }
};

// A snap-in: its component data, the component of the console's one view,
// and what the console has given it.
struct Snapin {
  CLSID clsid = GUID_NULL;
  std::wstring name;
  bool extension = false;
  CComPtr<IComponentData> data;
  CComPtr<IComponent> component;
  CComPtr<IUnknown> site;  // the snap-in's Site
  Site* pSite = nullptr;
  ScopeItem* root = nullptr;  // its static node (none for an extension)
  std::vector<ToolbarSite*> toolbars;
  bool controlbarSet = false;
};

// A context menu item, kept with the snap-in that added it.
struct MenuItem {
  std::wstring name, status;
  LONG lCommandID = 0;
  LONG lInsertionPointID = 0;
  LONG fFlags = 0, fSpecialFlags = 0;
  Snapin* owner = nullptr;  // null for the console's own verbs
  bool fromComponent = false;
};

// The console. The frame creates the windows and hands them over; the
// console fills them and is told of their notifications.
class Console {
public:
  Console();
  ~Console();

  // The frame's windows. Any of them may be null (a test can drive the
  // console without a toolbar); the tree and the list are needed.
  void Attach(HWND hwndMain, HWND hwndTree, HWND hwndList, HWND hwndToolbarHost, HWND hwndStatus);
  void Detach();

  // Snap-ins. AddSnapin loads a registered one by its class ID;
  // AddSnapinObject adds one the program made itself.
  HRESULT AddSnapin(REFCLSID clsid, Snapin** ppSnapin = nullptr);
  HRESULT AddSnapinObject(IComponentData* pData, REFCLSID clsid, Snapin** ppSnapin = nullptr);
  HRESULT RemoveSnapin(Snapin* pSnapin);
  void RemoveAll();
  const std::vector<std::unique_ptr<Snapin>>& Snapins() const { return m_snapins; }

  // The registered snap-ins: HKLM\Software\Microsoft\MMC\SnapIns.
  struct Registered {
    CLSID clsid;
    std::wstring name, provider, version;
    bool standalone;
  };
  static std::vector<Registered> RegisteredSnapins();

  // The scope tree.
  ScopeItem* Root() { return &m_root; }
  ScopeItem* Selected() { return m_selected; }
  HRESULT Expand(ScopeItem* pItem);
  HRESULT Select(ScopeItem* pItem);
  std::wstring DisplayName(ScopeItem* pItem);

  // The result list.
  const std::vector<std::unique_ptr<ResultItem>>& Results() const { return m_results; }
  ResultItem* ResultAt(int nIndex);
  std::wstring ResultText(ResultItem* pItem, int nCol);
  HRESULT SelectResult(ResultItem* pItem);
  HRESULT OpenResult(ResultItem* pItem);  // a double click

  // The item the commands apply to: the selected result item, or else
  // the selected node.
  struct Target {
    Snapin* snapin = nullptr;
    MMC_COOKIE cookie = 0;
    DATA_OBJECT_TYPES type = CCT_UNINITIALIZED;
    ScopeItem* scope = nullptr;
    ResultItem* result = nullptr;
  };
  Target Current();

  // The context menu of the target: its items, then the command chosen.
  std::vector<MenuItem> MenuItems(const Target& t);
  HRESULT MenuCommand(const Target& t, const MenuItem& item);
  // Shows the menu at a point (screen coordinates) and runs its choice.
  HRESULT ContextMenu(const Target& t, POINT pt);

  // The verbs the snap-in enabled for the target, and running one.
  bool VerbEnabled(MMC_CONSOLE_VERB verb);
  MMC_CONSOLE_VERB DefaultVerb();
  HRESULT RunVerb(const Target& t, MMC_CONSOLE_VERB verb);
  // The property sheet of the target (modeless; its window).
  HRESULT Properties(const Target& t, HWND* phSheet = nullptr);
  // A rename ends: MMCN_RENAME with the new name.
  HRESULT Rename(const Target& t, LPCWSTR pszName);

  // A toolbar button the frame shows was clicked.
  HRESULT ToolbarCommand(ToolbarSite* pToolbar, int idCommand);
  const std::vector<ToolbarSite*>& AttachedToolbars() const { return m_attached; }

  // The window messages the frame passes on: WM_NOTIFY from the tree and
  // the list, and the registered messages of mmc.h. True when handled.
  bool OnNotify(NMHDR* pnm, LRESULT* pResult);
  bool OnMessage(UINT msg, WPARAM wp, LPARAM lp, LRESULT* pResult);
  void LayoutToolbars();

  // The console file: the snap-ins, in order, each with what its
  // IPersistStream or IPersistStreamInit saved.
  HRESULT Save(LPCWSTR pszPath);
  HRESULT Load(LPCWSTR pszPath);
  bool Dirty();

  std::wstring StatusText() const { return m_status; }
  std::wstring DescBarText() const { return m_descBar; }
  std::wstring HelpTopic() const { return m_helpTopic; }
  LONG ViewMode() const { return m_viewMode; }

  // Called by the sites.
  HRESULT DataObject(Snapin* s, MMC_COOKIE cookie, DATA_OBJECT_TYPES type, IDataObject** pp);
  static GUID NodeType(IDataObject* p);
  static std::wstring FormatText(IDataObject* p, LPCWSTR pszFormat);
  ScopeItem* FindScope(HSCOPEITEM id);
  ResultItem* FindResult(HRESULTITEM id);
  void InsertScope(ScopeItem* pItem, ScopeItem* pAfter);
  void RemoveScopeChildren(ScopeItem* pItem, bool bThis);
  void RefreshScope(ScopeItem* pItem);
  int ResultIndex(ResultItem* p);
  void RefreshResult(ResultItem* p);
  void InsertResult(std::unique_ptr<ResultItem> p);
  void RemoveResult(ResultItem* p);
  void SortResults(Snapin* s, int nColumn, DWORD dwOptions, LPARAM lUser);
  void SetStatus(LPCWSTR psz);
  void SetDescBar(LPCWSTR psz) { m_descBar = psz ? psz : L""; }
  void SetViewMode(LONG mode);
  HIMAGELIST ScopeImages(bool large) { return large ? m_scopeLarge : m_scopeSmall; }
  HIMAGELIST ResultImages(bool large) { return large ? m_resultLarge : m_resultSmall; }
  HWND Main() const { return m_hwndMain; }
  HWND Tree() const { return m_hwndTree; }
  HWND List() const { return m_hwndList; }
  HWND ToolbarHost() const { return m_hwndToolbarHost; }
  void Attach(ToolbarSite* p);
  void Detach(ToolbarSite* p);
  void Forget(ToolbarSite* p);
  void UpdateAllViews(Snapin* s, IDataObject* p, LPARAM data, LONG_PTR hint);
  // The verbs' states, which the snap-in sets as an item is selected.
  struct VerbState {
    BYTE states[MMC_VERB_MAX - MMC_VERB_FIRST + 1];
    MMC_CONSOLE_VERB def;
  };
  VerbState m_verbs;
  bool m_dirty = false;

private:
  HRESULT Init(Snapin* s);
  void ExpandExtensions(ScopeItem* pItem, IDataObject* p);
  void ClearResults();
  void ShowScopeChildren(ScopeItem* pItem);
  void ResetVerbs();
  HRESULT NotifyComponent(Snapin* s, IDataObject* p, MMC_NOTIFY_TYPE e, LPARAM arg, LPARAM param);
  HRESULT NotifyData(Snapin* s, IDataObject* p, MMC_NOTIFY_TYPE e, LPARAM arg, LPARAM param);
  void ControlbarSelect(const Target& t, bool bSelect);
  void Deselect();
  HRESULT AddMenuItems(Snapin* s, IUnknown* pExt, IDataObject* p, long allowed, bool fromComponent,
                       std::vector<MenuItem>* pItems);
  std::vector<Snapin*> Extensions(const GUID& nodeType, LPCWSTR pszKind);
  Snapin* ExtensionFor(REFCLSID clsid);

  HWND m_hwndMain = nullptr, m_hwndTree = nullptr, m_hwndList = nullptr;
  HWND m_hwndToolbarHost = nullptr, m_hwndStatus = nullptr;
  HIMAGELIST m_scopeSmall = nullptr, m_scopeLarge = nullptr, m_resultSmall = nullptr, m_resultLarge = nullptr;
  std::vector<std::unique_ptr<Snapin>> m_snapins;
  ScopeItem m_root;
  ScopeItem* m_selected = nullptr;
  ResultItem* m_selectedResult = nullptr;
  int m_sortColumn = -1;  // the list's last column click
  bool m_sortDescending = false;
  std::vector<std::unique_ptr<ResultItem>> m_results;
  std::vector<ToolbarSite*> m_attached;
  std::vector<std::unique_ptr<WINPORT_MMC_NOTIFY>> m_handles;
  std::wstring m_status, m_descBar, m_helpTopic;
  LONG m_viewMode = MMCLV_VIEWSTYLE_REPORT;
  bool m_selecting = false;
  UINT m_msgChange = 0, m_msgFree = 0, m_msgHelp = 0;
  friend class Site;
};

// The console's side for one snap-in: what IComponentData::Initialize and
// IComponent::Initialize are given.
class ATL_NO_VTABLE Site : public CComObjectRootEx<CComSingleThreadModel>,
                           public IConsole2,
                           public IConsoleNameSpace2,
                           public IResultData,
                           public IHeaderCtrl2,
                           public IConsoleVerb,
                           public IControlbar {
public:
  BEGIN_COM_MAP(Site)
    COM_INTERFACE_ENTRY(IConsole)
    COM_INTERFACE_ENTRY(IConsole2)
    COM_INTERFACE_ENTRY(IConsoleNameSpace)
    COM_INTERFACE_ENTRY(IConsoleNameSpace2)
    COM_INTERFACE_ENTRY(IResultData)
    COM_INTERFACE_ENTRY(IHeaderCtrl)
    COM_INTERFACE_ENTRY(IHeaderCtrl2)
    COM_INTERFACE_ENTRY(IConsoleVerb)
    COM_INTERFACE_ENTRY(IControlbar)
  END_COM_MAP()

  Console* m_console = nullptr;
  Snapin* m_snapin = nullptr;

  // IConsole
  STDMETHOD(SetHeader)(LPHEADERCTRL pHeader) override;
  STDMETHOD(SetToolbar)(LPTOOLBAR pToolbar) override;
  STDMETHOD(QueryResultView)(LPUNKNOWN* pUnknown) override;
  STDMETHOD(QueryScopeImageList)(LPIMAGELIST* ppImageList) override;
  STDMETHOD(QueryResultImageList)(LPIMAGELIST* ppImageList) override;
  STDMETHOD(UpdateAllViews)(LPDATAOBJECT lpDataObject, LPARAM data, LONG_PTR hint) override;
  STDMETHOD(MessageBox)(LPCWSTR lpszText, LPCWSTR lpszTitle, UINT fuStyle, int* piRetval) override;
  STDMETHOD(QueryConsoleVerb)(LPCONSOLEVERB* ppConsoleVerb) override;
  STDMETHOD(SelectScopeItem)(HSCOPEITEM hScopeItem) override;
  STDMETHOD(GetMainWindow)(HWND* phwnd) override;
  STDMETHOD(NewWindow)(HSCOPEITEM hScopeItem, unsigned long lOptions) override;
  // IConsole2
  STDMETHOD(Expand)(HSCOPEITEM hItem, BOOL bExpand) override;
  STDMETHOD(IsTaskpadViewPreferred)() override;
  STDMETHOD(SetStatusText)(LPOLESTR pszStatusText) override;
  // IConsoleNameSpace
  STDMETHOD(InsertItem)(LPSCOPEDATAITEM item) override;
  STDMETHOD(DeleteItem)(HSCOPEITEM hItem, long fDeleteThis) override;
  STDMETHOD(SetItem)(LPSCOPEDATAITEM item) override;
  STDMETHOD(GetItem)(LPSCOPEDATAITEM item) override;
  STDMETHOD(GetChildItem)(HSCOPEITEM item, HSCOPEITEM* pItemChild, MMC_COOKIE* pCookie) override;
  STDMETHOD(GetNextItem)(HSCOPEITEM item, HSCOPEITEM* pItemNext, MMC_COOKIE* pCookie) override;
  STDMETHOD(GetParentItem)(HSCOPEITEM item, HSCOPEITEM* pItemParent, MMC_COOKIE* pCookie) override;
  // IConsoleNameSpace2
  STDMETHOD(Expand)(HSCOPEITEM hItem) override;
  STDMETHOD(AddExtension)(HSCOPEITEM hItem, LPCLSID lpClsid) override;
  // IResultData
  STDMETHOD(InsertItem)(LPRESULTDATAITEM item) override;
  STDMETHOD(DeleteItem)(HRESULTITEM itemID, int nCol) override;
  STDMETHOD(FindItemByLParam)(LPARAM lParam, HRESULTITEM* pItemID) override;
  STDMETHOD(DeleteAllRsltItems)() override;
  STDMETHOD(SetItem)(LPRESULTDATAITEM item) override;
  STDMETHOD(GetItem)(LPRESULTDATAITEM item) override;
  STDMETHOD(GetNextItem)(LPRESULTDATAITEM item) override;
  STDMETHOD(ModifyItemState)(int nIndex, HRESULTITEM itemID, UINT uAdd, UINT uRemove) override;
  STDMETHOD(ModifyViewStyle)(MMC_RESULT_VIEW_STYLE add, MMC_RESULT_VIEW_STYLE remove) override;
  STDMETHOD(SetViewMode)(long lViewMode) override;
  STDMETHOD(GetViewMode)(long* lViewMode) override;
  STDMETHOD(UpdateItem)(HRESULTITEM itemID) override;
  STDMETHOD(Sort)(int nColumn, DWORD dwSortOptions, LPARAM lUserParam) override;
  STDMETHOD(SetDescBarText)(LPOLESTR DescText) override;
  STDMETHOD(SetItemCount)(int nItemCount, DWORD dwOptions) override;
  // IHeaderCtrl
  STDMETHOD(InsertColumn)(int nCol, LPCWSTR title, int nFormat, int nWidth) override;
  STDMETHOD(DeleteColumn)(int nCol) override;
  STDMETHOD(SetColumnText)(int nCol, LPCWSTR title) override;
  STDMETHOD(GetColumnText)(int nCol, LPOLESTR* pText) override;
  STDMETHOD(SetColumnWidth)(int nCol, int nWidth) override;
  STDMETHOD(GetColumnWidth)(int nCol, int* pWidth) override;
  // IHeaderCtrl2
  STDMETHOD(SetChangeTimeOut)(unsigned long uTimeout) override;
  STDMETHOD(SetColumnFilter)(UINT nColumn, DWORD dwType, MMC_FILTERDATA* pFilterData) override;
  STDMETHOD(GetColumnFilter)(UINT nColumn, LPDWORD pdwType, MMC_FILTERDATA* pFilterData) override;
  // IConsoleVerb
  STDMETHOD(GetVerbState)(MMC_CONSOLE_VERB eCmdID, MMC_BUTTON_STATE nState, BOOL* pState) override;
  STDMETHOD(SetVerbState)(MMC_CONSOLE_VERB eCmdID, MMC_BUTTON_STATE nState, BOOL bState) override;
  STDMETHOD(SetDefaultVerb)(MMC_CONSOLE_VERB eCmdID) override;
  STDMETHOD(GetDefaultVerb)(MMC_CONSOLE_VERB* peCmdID) override;
  // IControlbar
  STDMETHOD(Create)(MMC_CONTROL_TYPE nType, LPEXTENDCONTROLBAR pExtendControlbar, LPUNKNOWN* ppUnknown) override;
  STDMETHOD(Attach)(MMC_CONTROL_TYPE nType, LPUNKNOWN lpUnknown) override;
  STDMETHOD(Detach)(LPUNKNOWN lpUnknown) override;

private:
  // IResultData and IConsoleNameSpace share names; these are their helpers.
  int Index(HRESULTITEM id);
};

// An image list the console gives a snap-in: the scope tree's or the
// result list's, small and large.
class ATL_NO_VTABLE ImageListSite : public CComObjectRootEx<CComSingleThreadModel>, public IImageList {
public:
  BEGIN_COM_MAP(ImageListSite)
    COM_INTERFACE_ENTRY(IImageList)
  END_COM_MAP()
  HIMAGELIST m_small = nullptr, m_large = nullptr;
  STDMETHOD(ImageListSetIcon)(LONG_PTR* pIcon, long nLoc) override;
  STDMETHOD(ImageListSetStrip)(LONG_PTR* pBMapSm, LONG_PTR* pBMapLg, long nStartLoc, COLORREF cMask) override;
};

// A toolbar a snap-in made with IControlbar::Create: a toolbar control in
// the frame's toolbar row, shown while it is attached.
class ATL_NO_VTABLE ToolbarSite : public CComObjectRootEx<CComSingleThreadModel>, public IToolbar {
public:
  BEGIN_COM_MAP(ToolbarSite)
    COM_INTERFACE_ENTRY(IToolbar)
  END_COM_MAP()
  Console* m_console = nullptr;
  Snapin* m_snapin = nullptr;
  CComPtr<IExtendControlbar> m_ext;
  HWND m_hwnd = nullptr;
  struct Button {
    int idCommand;
    BYTE fsState, fsType;
    int nBitmap;
    std::wstring text, tip;
  };
  std::vector<Button> m_buttons;
  HIMAGELIST m_images = nullptr;
  bool m_attached = false;
  void FinalRelease();
  void Create();
  STDMETHOD(AddBitmap)(int nImages, HBITMAP hbmp, int cxSize, int cySize, COLORREF crMask) override;
  STDMETHOD(AddButtons)(int nButtons, LPMMCBUTTON lpButtons) override;
  STDMETHOD(InsertButton)(int nIndex, LPMMCBUTTON lpButton) override;
  STDMETHOD(DeleteButton)(int nIndex) override;
  STDMETHOD(GetButtonState)(int idCommand, MMC_BUTTON_STATE nState, BOOL* pState) override;
  STDMETHOD(SetButtonState)(int idCommand, MMC_BUTTON_STATE nState, BOOL bState) override;
};

// The context menu MMC hands IExtendContextMenu::AddMenuItems.
class ATL_NO_VTABLE MenuSite : public CComObjectRootEx<CComSingleThreadModel>, public IContextMenuCallback {
public:
  BEGIN_COM_MAP(MenuSite)
    COM_INTERFACE_ENTRY(IContextMenuCallback)
  END_COM_MAP()
  std::vector<MenuItem>* m_items = nullptr;
  Snapin* m_snapin = nullptr;
  bool m_fromComponent = false;
  long m_allowed = 0;
  STDMETHOD(AddItem)(CONTEXTMENUITEM* pItem) override;
};

// What IExtendPropertySheet::CreatePropertyPages adds pages to.
class ATL_NO_VTABLE SheetSite : public CComObjectRootEx<CComSingleThreadModel>, public IPropertySheetCallback {
public:
  BEGIN_COM_MAP(SheetSite)
    COM_INTERFACE_ENTRY(IPropertySheetCallback)
  END_COM_MAP()
  std::vector<HPROPSHEETPAGE> m_pages;
  STDMETHOD(AddPage)(HPROPSHEETPAGE hPage) override;
  STDMETHOD(RemovePage)(HPROPSHEETPAGE hPage) override;
};

// The command IDs the console uses for its own items.
enum {
  ID_MMC_VERB_FIRST = 0xE100,  // + (verb - MMC_VERB_FIRST)
  ID_MMC_MENU_FIRST = 0xE200,  // the snap-ins' menu items, in order
};

}  // namespace mmc
