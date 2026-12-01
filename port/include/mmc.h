// mmc.h - the Microsoft Management Console's snap-in interfaces (MMC
// 1.2): what a snap-in gives the console (IComponentData, IComponent and
// the IExtend* interfaces) and what the console gives it back (IConsole,
// the scope and result panes, headers, toolbars, menus and property
// sheets), with their structures, notifications and flags.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef _WINPORT_MMC_H
#define _WINPORT_MMC_H

#include <windows.h>
#include <ole2.h>
#include <commctrl.h>

// The SDK declares these interfaces' integers as long, which snap-ins'
// own code repeats; they are kept so where long is 8 bytes.
#ifndef MMC_VER
#define MMC_VER 0x0120
#endif

typedef LONG_PTR HSCOPEITEM;
typedef long COMPONENTID;
typedef LONG_PTR HRESULTITEM;
typedef LONG_PTR MMC_COOKIE;

// List view options of the result pane.
#define MMCLV_AUTO (-1)
#define MMCLV_NOPARAM (-2)
#define MMCLV_NOICON (-1)
#define MMCLV_VIEWSTYLE_ICON 0
#define MMCLV_VIEWSTYLE_SMALLICON 0x2
#define MMCLV_VIEWSTYLE_LIST 0x3
#define MMCLV_VIEWSTYLE_REPORT 0x1
#define MMCLV_VIEWSTYLE_FILTERED 0x4
#define MMCLV_NOPTR 0
#define MMCLV_UPDATE_NOINVALIDATEALL 0x1
#define MMCLV_UPDATE_NOSCROLL 0x2

// The text or image that the console asks the snap-in for when it shows
// the item (GetDisplayInfo).
#define MMC_CALLBACK ((LPOLESTR)(LONG_PTR)-1)
#define MMC_TEXTCALLBACK MMC_CALLBACK
#define MMC_IMAGECALLBACK (-1)

#define RDI_STR 0x2
#define RDI_IMAGE 0x4
#define RDI_STATE 0x8
#define RDI_PARAM 0x10
#define RDI_INDEX 0x20
#define RDI_INDENT 0x40

typedef enum _MMC_RESULT_VIEW_STYLE {
  MMC_SINGLESEL = 0x0001,
  MMC_SHOWSELALWAYS = 0x0002,
  MMC_NOSORTHEADER = 0x0004,
  MMC_ENSUREFOCUSVISIBLE = 0x0008
} MMC_RESULT_VIEW_STYLE;

#define MMC_VIEW_OPTIONS_NONE 0
#define MMC_VIEW_OPTIONS_NOLISTVIEWS 0x1
#define MMC_VIEW_OPTIONS_MULTISELECT 0x2
#define MMC_VIEW_OPTIONS_OWNERDATALIST 0x4
#define MMC_VIEW_OPTIONS_FILTERED 0x8
#define MMC_VIEW_OPTIONS_CREATENEW 0x10
#define MMC_VIEW_OPTIONS_USEFONTLINKING 0x20
#define MMC_VIEW_OPTIONS_EXCLUDE_SCOPE_ITEMS_FROM_LIST 0x40
#define MMC_VIEW_OPTIONS_LEXICAL_SORT 0x80

#define MMC_PSO_NOAPPLYNOW 0x1
#define MMC_PSO_HASHELP 0x2
#define MMC_PSO_NEWWIZARDTYPE 0x4
#define MMC_PSO_NO_PROPTITLE 0x8

typedef enum _MMC_CONTROL_TYPE { TOOLBAR = 0, MENUBUTTON, COMBOBOXBAR } MMC_CONTROL_TYPE;

typedef enum _MMC_CONSOLE_VERB {
  MMC_VERB_NONE = 0x0000,
  MMC_VERB_OPEN = 0x8000,
  MMC_VERB_COPY = 0x8001,
  MMC_VERB_PASTE = 0x8002,
  MMC_VERB_DELETE = 0x8003,
  MMC_VERB_PROPERTIES = 0x8004,
  MMC_VERB_RENAME = 0x8005,
  MMC_VERB_REFRESH = 0x8006,
  MMC_VERB_PRINT = 0x8007,
  MMC_VERB_CUT = 0x8008,
  MMC_VERB_MAX,
  MMC_VERB_FIRST = MMC_VERB_OPEN,
  MMC_VERB_LAST = MMC_VERB_MAX - 1
} MMC_CONSOLE_VERB;

typedef struct _MMCButton {
  int nBitmap;
  int idCommand;
  BYTE fsState;
  BYTE fsType;
  LPOLESTR lpButtonText;
  LPOLESTR lpTooltipText;
} MMCBUTTON, *LPMMCBUTTON;

typedef enum _MMC_BUTTON_STATE {
  ENABLED = 0x1,
  CHECKED = 0x2,
  HIDDEN = 0x4,
  INDETERMINATE = 0x8,
  BUTTONPRESSED = 0x10
} MMC_BUTTON_STATE;

typedef struct _RESULTDATAITEM {
  DWORD mask;
  BOOL bScopeItem;
  HRESULTITEM itemID;
  int nIndex;
  int nCol;
  LPOLESTR str;
  int nImage;
  UINT nState;
  LPARAM lParam;
  int iIndent;
} RESULTDATAITEM, *LPRESULTDATAITEM;

#define RFI_PARTIAL 0x1
#define RFI_WRAP 0x2
typedef struct _RESULTFINDINFO {
  LPOLESTR psz;
  int nStart;
  DWORD dwOptions;
} RESULTFINDINFO, *LPRESULTFINDINFO;

#define RSI_DESCENDING 0x1
#define RSI_NOSORTICON 0x2

#define SDI_STR 0x2
#define SDI_IMAGE 0x4
#define SDI_OPENIMAGE 0x8
#define SDI_STATE 0x10
#define SDI_PARAM 0x20
#define SDI_CHILDREN 0x40
#define SDI_PARENT 0
#define SDI_PREVIOUS 0x10000000
#define SDI_NEXT 0x20000000
#define SDI_FIRST 0x8000000

typedef struct _SCOPEDATAITEM {
  DWORD mask;
  LPOLESTR displayname;
  int nImage;
  int nOpenImage;
  UINT nState;
  int cChildren;
  LPARAM lParam;
  HSCOPEITEM relativeID;
  HSCOPEITEM ID;
} SCOPEDATAITEM, *LPSCOPEDATAITEM;

typedef enum _MMC_SCOPE_ITEM_STATE {
  MMC_SCOPE_ITEM_STATE_NORMAL = 0x1,
  MMC_SCOPE_ITEM_STATE_BOLD = 0x2,
  MMC_SCOPE_ITEM_STATE_EXPANDEDONCE = 0x3
} MMC_SCOPE_ITEM_STATE;

typedef struct _CONTEXTMENUITEM {
  LPWSTR strName;
  LPWSTR strStatusBarText;
  LONG lCommandID;
  LONG lInsertionPointID;
  LONG fFlags;
  LONG fSpecialFlags;
} CONTEXTMENUITEM;

typedef enum _MMC_MENU_COMMAND_IDS { MMCC_STANDARD_VIEW_SELECT = -1 } MMC_MENU_COMMAND_IDS;

typedef struct _MENUBUTTONDATA {
  int idCommand;
  int x;
  int y;
} MENUBUTTONDATA, *LPMENUBUTTONDATA;

#define MMC_MULTI_SELECT_COOKIE (-2)
#define MMC_WINDOW_COOKIE (-3)
#define SPECIAL_COOKIE_MIN (-10)
#define SPECIAL_COOKIE_MAX (-1)

typedef enum _MMC_FILTER_TYPE {
  MMC_STRING_FILTER = 0,
  MMC_INT_FILTER = 0x1,
  MMC_FILTER_NOVALUE = 0x8000
} MMC_FILTER_TYPE;
typedef struct _MMC_FILTERDATA {
  LPOLESTR pszText;
  INT cchTextMax;
  LONG lValue;
} MMC_FILTERDATA;
typedef enum _MMC_FILTER_CHANGE_CODE { MFCC_DISABLE = 0, MFCC_ENABLE = 1, MFCC_VALUE_CHANGE = 2 } MMC_FILTER_CHANGE_CODE;

typedef struct _MMC_RESTORE_VIEW {
  DWORD dwSize;
  MMC_COOKIE cookie;
  LPOLESTR pViewType;
  long lViewOptions;
} MMC_RESTORE_VIEW;

typedef struct _MMC_EXPANDSYNC_STRUCT {
  BOOL bHandled;
  BOOL bExpanding;
  HSCOPEITEM hItem;
} MMC_EXPANDSYNC_STRUCT;

typedef struct _MMC_VISIBLE_COLUMNS {
  INT nVisibleColumns;
  INT rgVisibleCols[1];
} MMC_VISIBLE_COLUMNS;

typedef enum _MMC_NOTIFY_TYPE {
  MMCN_ACTIVATE = 0x8001,
  MMCN_ADD_IMAGES = 0x8002,
  MMCN_BTN_CLICK = 0x8003,
  MMCN_CLICK = 0x8004,
  MMCN_COLUMN_CLICK = 0x8005,
  MMCN_CONTEXTMENU = 0x8006,
  MMCN_CUTORMOVE = 0x8007,
  MMCN_DBLCLICK = 0x8008,
  MMCN_DELETE = 0x8009,
  MMCN_DESELECT_ALL = 0x800A,
  MMCN_EXPAND = 0x800B,
  MMCN_HELP = 0x800C,
  MMCN_MENU_BTNCLICK = 0x800D,
  MMCN_MINIMIZED = 0x800E,
  MMCN_PASTE = 0x800F,
  MMCN_PROPERTY_CHANGE = 0x8010,
  MMCN_QUERY_PASTE = 0x8011,
  MMCN_REFRESH = 0x8012,
  MMCN_REMOVE_CHILDREN = 0x8013,
  MMCN_RENAME = 0x8014,
  MMCN_SELECT = 0x8015,
  MMCN_SHOW = 0x8016,
  MMCN_VIEW_CHANGE = 0x8017,
  MMCN_SNAPINHELP = 0x8018,
  MMCN_CONTEXTHELP = 0x8019,
  MMCN_INITOCX = 0x801A,
  MMCN_FILTER_CHANGE = 0x801B,
  MMCN_FILTERBTN_CLICK = 0x801C,
  MMCN_RESTORE_VIEW = 0x801D,
  MMCN_PRINT = 0x801E,
  MMCN_PRELOAD = 0x801F,
  MMCN_LISTPAD = 0x8020,
  MMCN_EXPANDSYNC = 0x8021,
  MMCN_COLUMNS_CHANGED = 0x8022
} MMC_NOTIFY_TYPE;

typedef enum _DATA_OBJECT_TYPES {
  CCT_SCOPE = 0x8000,
  CCT_RESULT = 0x8001,
  CCT_SNAPIN_MANAGER = 0x8002,
  CCT_UNINITIALIZED = 0xffff
} DATA_OBJECT_TYPES;

#define MMC_NW_OPTION_NONE 0
#define MMC_NW_OPTION_NOSCOPEPANE 0x1
#define MMC_NW_OPTION_NOTOOLBARS 0x2
#define MMC_NW_OPTION_SHORTTITLE 0x4
#define MMC_NW_OPTION_CUSTOMTITLE 0x8
#define MMC_NW_OPTION_NOPERSIST 0x10

// The clipboard formats a snap-in's data objects give the console.
#define CCF_NODETYPE (L"CCF_NODETYPE")
#define CCF_SZNODETYPE (L"CCF_SZNODETYPE")
#define CCF_DISPLAY_NAME (L"CCF_DISPLAY_NAME")
#define CCF_SNAPIN_CLASSID (L"CCF_SNAPIN_CLASSID")
#define CCF_WINDOW_TITLE (L"CCF_WINDOW_TITLE")
#define CCF_MMC_MULTISELECT_DATAOBJECT (L"CCF_MMC_MULTISELECT_DATAOBJECT")
#define CCF_MULTI_SELECT_SNAPINS (L"CCF_MULTI_SELECT_SNAPINS")
#define CCF_OBJECT_TYPES_IN_MULTI_SELECT (L"CCF_OBJECT_TYPES_IN_MULTI_SELECT")
#define CCF_MMC_DYNAMIC_EXTENSIONS (L"CCF_MMC_DYNAMIC_EXTENSIONS")
#define CCF_SNAPIN_PRELOADS (L"CCF_SNAPIN_PRELOADS")
#define CCF_NODEID (L"CCF_NODEID")
#define CCF_NODEID2 (L"CCF_NODEID2")
#define CCF_COLUMN_SET_ID (L"CCF_COLUMN_SET_ID")
#define CCF_DESCRIPTION (L"CCF_DESCRIPTION")
#define CCF_HTML_DETAILS (L"CCF_HTML_DETAILS")

typedef struct _SMMCDataObjects {
  DWORD count;
  LPDATAOBJECT lpDataObject[1];
} SMMCDataObjects;
typedef struct _SMMCObjectTypes {
  DWORD count;
  GUID guid[1];
} SMMCObjectTypes;
typedef SMMCObjectTypes SMMCDynamicExtensions;
typedef struct _SNodeID {
  DWORD cBytes;
  BYTE id[1];
} SNodeID;
typedef struct _SNodeID2 {
  DWORD dwFlags;
  DWORD cBytes;
  BYTE id[1];
} SNodeID2;
#define MMC_NODEID_SLOW_RETRIEVAL 0x1
typedef struct _SColumnSetID {
  DWORD dwFlags;
  DWORD cBytes;
  BYTE id[1];
} SColumnSetID;

#define DOBJ_NULL ((LPDATAOBJECT)0)
#define DOBJ_CUSTOMOCX ((LPDATAOBJECT)(LONG_PTR)-1)
#define DOBJ_CUSTOMWEB ((LPDATAOBJECT)(LONG_PTR)-2)
#define DOBJ_NOCONSOLE ((LPDATAOBJECT)(LONG_PTR)-3)
#define SPECIAL_DOBJ_MIN -10
#define SPECIAL_DOBJ_MAX 0
#define IS_SPECIAL_DATAOBJECT(d) (((LONG_PTR)(d) >= SPECIAL_DOBJ_MIN) && ((LONG_PTR)(d) <= SPECIAL_DOBJ_MAX))
#define IS_SPECIAL_COOKIE(c) (((c) >= SPECIAL_COOKIE_MIN) && ((c) <= SPECIAL_COOKIE_MAX))

// Column widths for IHeaderCtrl::InsertColumn.
#define AUTO_WIDTH (-1)
#define HIDE_COLUMN (-4)

// Where a context menu item goes, and which places a snap-in may add to.
enum {
  CCM_INSERTIONPOINTID_MASK_SPECIAL = (LONG)0xffff0000,
  CCM_INSERTIONPOINTID_MASK_SHARED = (LONG)0x80000000,
  CCM_INSERTIONPOINTID_MASK_CREATE_PRIMARY = 0x40000000,
  CCM_INSERTIONPOINTID_MASK_ADD_PRIMARY = 0x20000000,
  CCM_INSERTIONPOINTID_MASK_ADD_3RDPARTY = 0x10000000,
  CCM_INSERTIONPOINTID_MASK_RESERVED = 0x0fff0000,
  CCM_INSERTIONPOINTID_MASK_FLAGINDEX = 0x1f,
  CCM_INSERTIONPOINTID_PRIMARY_TOP = (LONG)0xa0000000,
  CCM_INSERTIONPOINTID_PRIMARY_NEW = (LONG)0xa0000001,
  CCM_INSERTIONPOINTID_PRIMARY_TASK = (LONG)0xa0000002,
  CCM_INSERTIONPOINTID_PRIMARY_VIEW = (LONG)0xa0000003,
  CCM_INSERTIONPOINTID_3RDPARTY_NEW = (LONG)0x90000001,
  CCM_INSERTIONPOINTID_3RDPARTY_TASK = (LONG)0x90000002,
  CCM_INSERTIONPOINTID_ROOT_MENU = (LONG)0x80000000
};
enum {
  CCM_INSERTIONALLOWED_TOP = 1 << (CCM_INSERTIONPOINTID_PRIMARY_TOP & CCM_INSERTIONPOINTID_MASK_FLAGINDEX),
  CCM_INSERTIONALLOWED_NEW = 1 << (CCM_INSERTIONPOINTID_PRIMARY_NEW & CCM_INSERTIONPOINTID_MASK_FLAGINDEX),
  CCM_INSERTIONALLOWED_TASK = 1 << (CCM_INSERTIONPOINTID_PRIMARY_TASK & CCM_INSERTIONPOINTID_MASK_FLAGINDEX),
  CCM_INSERTIONALLOWED_VIEW = 1 << (CCM_INSERTIONPOINTID_PRIMARY_VIEW & CCM_INSERTIONPOINTID_MASK_FLAGINDEX)
};
enum { CCM_COMMANDID_MASK_RESERVED = (LONG)0xffff0000 };
enum {
  CCM_SPECIAL_SEPARATOR = 0x1,
  CCM_SPECIAL_SUBMENU = 0x2,
  CCM_SPECIAL_DEFAULT_ITEM = 0x4,
  CCM_SPECIAL_INSERTION_POINT = 0x8,
  CCM_SPECIAL_TESTONLY = 0x10
};

#ifdef __cplusplus
interface IComponentData;
interface IComponent;
interface IResultDataCompare;
interface IResultOwnerData;
interface IConsole;
interface IConsole2;
interface IHeaderCtrl;
interface IHeaderCtrl2;
interface IContextMenuCallback;
interface IContextMenuProvider;
interface IExtendContextMenu;
interface IImageList;
interface IResultData;
interface IConsoleNameSpace;
interface IConsoleNameSpace2;
interface IPropertySheetCallback;
interface IPropertySheetProvider;
interface IExtendPropertySheet;
interface IExtendPropertySheet2;
interface IControlbar;
interface IExtendControlbar;
interface IToolbar;
interface IConsoleVerb;
interface ISnapinAbout;
interface IMenuButton;
interface ISnapinHelp;
interface IDisplayHelp;
interface IRequiredExtensions;
#else
typedef struct IComponentData IComponentData;
typedef struct IComponent IComponent;
typedef struct IResultDataCompare IResultDataCompare;
typedef struct IResultOwnerData IResultOwnerData;
typedef struct IConsole IConsole;
typedef struct IConsole2 IConsole2;
typedef struct IHeaderCtrl IHeaderCtrl;
typedef struct IHeaderCtrl2 IHeaderCtrl2;
typedef struct IContextMenuCallback IContextMenuCallback;
typedef struct IContextMenuProvider IContextMenuProvider;
typedef struct IExtendContextMenu IExtendContextMenu;
typedef struct IImageList IImageList;
typedef struct IResultData IResultData;
typedef struct IConsoleNameSpace IConsoleNameSpace;
typedef struct IConsoleNameSpace2 IConsoleNameSpace2;
typedef struct IPropertySheetCallback IPropertySheetCallback;
typedef struct IPropertySheetProvider IPropertySheetProvider;
typedef struct IExtendPropertySheet IExtendPropertySheet;
typedef struct IExtendPropertySheet2 IExtendPropertySheet2;
typedef struct IControlbar IControlbar;
typedef struct IExtendControlbar IExtendControlbar;
typedef struct IToolbar IToolbar;
typedef struct IConsoleVerb IConsoleVerb;
typedef struct ISnapinAbout ISnapinAbout;
typedef struct IMenuButton IMenuButton;
typedef struct ISnapinHelp ISnapinHelp;
typedef struct IDisplayHelp IDisplayHelp;
typedef struct IRequiredExtensions IRequiredExtensions;
#endif

typedef IComponentData* LPCOMPONENTDATA;
typedef IComponent* LPCOMPONENT;
typedef IResultDataCompare* LPRESULTDATACOMPARE;
typedef IResultOwnerData* LPRESULTOWNERDATA;
typedef IConsole* LPCONSOLE;
typedef IConsole2* LPCONSOLE2;
typedef IHeaderCtrl* LPHEADERCTRL;
typedef IHeaderCtrl2* LPHEADERCTRL2;
typedef IContextMenuCallback* LPCONTEXTMENUCALLBACK;
typedef IContextMenuProvider* LPCONTEXTMENUPROVIDER;
typedef IExtendContextMenu* LPEXTENDCONTEXTMENU;
typedef IImageList* LPIMAGELIST;
typedef IResultData* LPRESULTDATA;
typedef IConsoleNameSpace* LPCONSOLENAMESPACE;
typedef IConsoleNameSpace2* LPCONSOLENAMESPACE2;
typedef IPropertySheetCallback* LPPROPERTYSHEETCALLBACK;
typedef IPropertySheetProvider* LPPROPERTYSHEETPROVIDER;
typedef IExtendPropertySheet* LPEXTENDPROPERTYSHEET;
typedef IExtendPropertySheet2* LPEXTENDPROPERTYSHEET2;
typedef IControlbar* LPCONTROLBAR;
typedef IExtendControlbar* LPEXTENDCONTROLBAR;
typedef IToolbar* LPTOOLBAR;
typedef IConsoleVerb* LPCONSOLEVERB;
typedef ISnapinAbout* LPSNAPABOUT;
typedef IMenuButton* LPMENUBUTTON;
typedef ISnapinHelp* LPSNAPHELP;
typedef IDisplayHelp* LPDISPLAYHELP;

// MMC's interfaces have no published IIDs outside Windows, where no
// snap-in built for Windows can be loaded; the port's console and the
// snap-ins built with it share the ones in its library.
__WINPORT_EXTERN_C const IID IID_IComponentData, IID_IComponent, IID_IResultDataCompare, IID_IResultOwnerData,
    IID_IConsole, IID_IConsole2, IID_IHeaderCtrl, IID_IHeaderCtrl2, IID_IContextMenuCallback,
    IID_IContextMenuProvider, IID_IExtendContextMenu, IID_IImageList, IID_IResultData, IID_IConsoleNameSpace,
    IID_IConsoleNameSpace2, IID_IPropertySheetCallback, IID_IPropertySheetProvider, IID_IExtendPropertySheet,
    IID_IExtendPropertySheet2, IID_IControlbar, IID_IExtendControlbar, IID_IToolbar, IID_IConsoleVerb,
    IID_ISnapinAbout, IID_IMenuButton, IID_ISnapinHelp, IID_IDisplayHelp, IID_IRequiredExtensions;

#ifdef __cplusplus
interface IComponentData : public IUnknown {
  STDMETHOD(Initialize)(LPUNKNOWN pUnknown) = 0;
  STDMETHOD(CreateComponent)(LPCOMPONENT* ppComponent) = 0;
  STDMETHOD(Notify)(LPDATAOBJECT lpDataObject, MMC_NOTIFY_TYPE event, LPARAM arg, LPARAM param) = 0;
  STDMETHOD(Destroy)() = 0;
  STDMETHOD(QueryDataObject)(MMC_COOKIE cookie, DATA_OBJECT_TYPES type, LPDATAOBJECT* ppDataObject) = 0;
  STDMETHOD(GetDisplayInfo)(SCOPEDATAITEM* pScopeDataItem) = 0;
  STDMETHOD(CompareObjects)(LPDATAOBJECT lpDataObjectA, LPDATAOBJECT lpDataObjectB) = 0;
};

interface IComponent : public IUnknown {
  STDMETHOD(Initialize)(LPCONSOLE lpConsole) = 0;
  STDMETHOD(Notify)(LPDATAOBJECT lpDataObject, MMC_NOTIFY_TYPE event, LPARAM arg, LPARAM param) = 0;
  STDMETHOD(Destroy)(MMC_COOKIE cookie) = 0;
  STDMETHOD(QueryDataObject)(MMC_COOKIE cookie, DATA_OBJECT_TYPES type, LPDATAOBJECT* ppDataObject) = 0;
  STDMETHOD(GetResultViewType)(MMC_COOKIE cookie, LPOLESTR* ppViewType, long* pViewOptions) = 0;
  STDMETHOD(GetDisplayInfo)(RESULTDATAITEM* pResultDataItem) = 0;
  STDMETHOD(CompareObjects)(LPDATAOBJECT lpDataObjectA, LPDATAOBJECT lpDataObjectB) = 0;
};

interface IResultDataCompare : public IUnknown {
  STDMETHOD(Compare)(LPARAM lUserParam, MMC_COOKIE cookieA, MMC_COOKIE cookieB, int* pnResult) = 0;
};

interface IResultOwnerData : public IUnknown {
  STDMETHOD(FindItem)(LPRESULTFINDINFO pFindInfo, int* pnFoundIndex) = 0;
  STDMETHOD(CacheHint)(int nStartIndex, int nEndIndex) = 0;
  STDMETHOD(SortItems)(int nColumn, DWORD dwSortOptions, LPARAM lUserParam) = 0;
};

interface IConsole : public IUnknown {
  STDMETHOD(SetHeader)(LPHEADERCTRL pHeader) = 0;
  STDMETHOD(SetToolbar)(LPTOOLBAR pToolbar) = 0;
  STDMETHOD(QueryResultView)(LPUNKNOWN* pUnknown) = 0;
  STDMETHOD(QueryScopeImageList)(LPIMAGELIST* ppImageList) = 0;
  STDMETHOD(QueryResultImageList)(LPIMAGELIST* ppImageList) = 0;
  STDMETHOD(UpdateAllViews)(LPDATAOBJECT lpDataObject, LPARAM data, LONG_PTR hint) = 0;
  STDMETHOD(MessageBox)(LPCWSTR lpszText, LPCWSTR lpszTitle, UINT fuStyle, int* piRetval) = 0;
  STDMETHOD(QueryConsoleVerb)(LPCONSOLEVERB* ppConsoleVerb) = 0;
  STDMETHOD(SelectScopeItem)(HSCOPEITEM hScopeItem) = 0;
  STDMETHOD(GetMainWindow)(HWND* phwnd) = 0;
  STDMETHOD(NewWindow)(HSCOPEITEM hScopeItem, unsigned long lOptions) = 0;
};

interface IConsole2 : public IConsole {
  STDMETHOD(Expand)(HSCOPEITEM hItem, BOOL bExpand) = 0;
  STDMETHOD(IsTaskpadViewPreferred)() = 0;
  STDMETHOD(SetStatusText)(LPOLESTR pszStatusText) = 0;
};

interface IHeaderCtrl : public IUnknown {
  STDMETHOD(InsertColumn)(int nCol, LPCWSTR title, int nFormat, int nWidth) = 0;
  STDMETHOD(DeleteColumn)(int nCol) = 0;
  STDMETHOD(SetColumnText)(int nCol, LPCWSTR title) = 0;
  STDMETHOD(GetColumnText)(int nCol, LPOLESTR* pText) = 0;
  STDMETHOD(SetColumnWidth)(int nCol, int nWidth) = 0;
  STDMETHOD(GetColumnWidth)(int nCol, int* pWidth) = 0;
};

interface IHeaderCtrl2 : public IHeaderCtrl {
  STDMETHOD(SetChangeTimeOut)(unsigned long uTimeout) = 0;
  STDMETHOD(SetColumnFilter)(UINT nColumn, DWORD dwType, MMC_FILTERDATA* pFilterData) = 0;
  STDMETHOD(GetColumnFilter)(UINT nColumn, LPDWORD pdwType, MMC_FILTERDATA* pFilterData) = 0;
};

interface IContextMenuCallback : public IUnknown {
  STDMETHOD(AddItem)(CONTEXTMENUITEM* pItem) = 0;
};

interface IContextMenuProvider : public IContextMenuCallback {
  STDMETHOD(EmptyMenuList)() = 0;
  STDMETHOD(AddPrimaryExtensionItems)(LPUNKNOWN piExtension, LPDATAOBJECT piDataObject) = 0;
  STDMETHOD(AddThirdPartyExtensionItems)(LPDATAOBJECT piDataObject) = 0;
  STDMETHOD(ShowContextMenu)(HWND hwndParent, long xPos, long yPos, long* plSelected) = 0;
};

interface IExtendContextMenu : public IUnknown {
  STDMETHOD(AddMenuItems)(LPDATAOBJECT piDataObject, LPCONTEXTMENUCALLBACK piCallback, long* pInsertionAllowed) = 0;
  STDMETHOD(Command)(long lCommandID, LPDATAOBJECT piDataObject) = 0;
};

interface IImageList : public IUnknown {
  STDMETHOD(ImageListSetIcon)(LONG_PTR* pIcon, long nLoc) = 0;
  STDMETHOD(ImageListSetStrip)(LONG_PTR* pBMapSm, LONG_PTR* pBMapLg, long nStartLoc, COLORREF cMask) = 0;
};

interface IResultData : public IUnknown {
  STDMETHOD(InsertItem)(LPRESULTDATAITEM item) = 0;
  STDMETHOD(DeleteItem)(HRESULTITEM itemID, int nCol) = 0;
  STDMETHOD(FindItemByLParam)(LPARAM lParam, HRESULTITEM* pItemID) = 0;
  STDMETHOD(DeleteAllRsltItems)() = 0;
  STDMETHOD(SetItem)(LPRESULTDATAITEM item) = 0;
  STDMETHOD(GetItem)(LPRESULTDATAITEM item) = 0;
  STDMETHOD(GetNextItem)(LPRESULTDATAITEM item) = 0;
  STDMETHOD(ModifyItemState)(int nIndex, HRESULTITEM itemID, UINT uAdd, UINT uRemove) = 0;
  STDMETHOD(ModifyViewStyle)(MMC_RESULT_VIEW_STYLE add, MMC_RESULT_VIEW_STYLE remove) = 0;
  STDMETHOD(SetViewMode)(long lViewMode) = 0;
  STDMETHOD(GetViewMode)(long* lViewMode) = 0;
  STDMETHOD(UpdateItem)(HRESULTITEM itemID) = 0;
  STDMETHOD(Sort)(int nColumn, DWORD dwSortOptions, LPARAM lUserParam) = 0;
  STDMETHOD(SetDescBarText)(LPOLESTR DescText) = 0;
  STDMETHOD(SetItemCount)(int nItemCount, DWORD dwOptions) = 0;
};

interface IConsoleNameSpace : public IUnknown {
  STDMETHOD(InsertItem)(LPSCOPEDATAITEM item) = 0;
  STDMETHOD(DeleteItem)(HSCOPEITEM hItem, long fDeleteThis) = 0;
  STDMETHOD(SetItem)(LPSCOPEDATAITEM item) = 0;
  STDMETHOD(GetItem)(LPSCOPEDATAITEM item) = 0;
  STDMETHOD(GetChildItem)(HSCOPEITEM item, HSCOPEITEM* pItemChild, MMC_COOKIE* pCookie) = 0;
  STDMETHOD(GetNextItem)(HSCOPEITEM item, HSCOPEITEM* pItemNext, MMC_COOKIE* pCookie) = 0;
  STDMETHOD(GetParentItem)(HSCOPEITEM item, HSCOPEITEM* pItemParent, MMC_COOKIE* pCookie) = 0;
};

interface IConsoleNameSpace2 : public IConsoleNameSpace {
  STDMETHOD(Expand)(HSCOPEITEM hItem) = 0;
  STDMETHOD(AddExtension)(HSCOPEITEM hItem, LPCLSID lpClsid) = 0;
};

interface IPropertySheetCallback : public IUnknown {
  STDMETHOD(AddPage)(HPROPSHEETPAGE hPage) = 0;
  STDMETHOD(RemovePage)(HPROPSHEETPAGE hPage) = 0;
};

interface IPropertySheetProvider : public IUnknown {
  STDMETHOD(CreatePropertySheet)(LPCWSTR title, boolean type, MMC_COOKIE cookie, LPDATAOBJECT pIDataObjectm,
                                 DWORD dwOptions) = 0;
  STDMETHOD(FindPropertySheet)(MMC_COOKIE cookie, LPCOMPONENT lpComponent, LPDATAOBJECT lpDataObject) = 0;
  STDMETHOD(AddPrimaryPages)(LPUNKNOWN lpUnknown, BOOL bCreateHandle, HWND hNotifyWindow, BOOL bScopePane) = 0;
  STDMETHOD(AddExtensionPages)() = 0;
  STDMETHOD(Show)(LONG_PTR window, int page) = 0;
};

interface IExtendPropertySheet : public IUnknown {
  STDMETHOD(CreatePropertyPages)(LPPROPERTYSHEETCALLBACK lpProvider, LONG_PTR handle, LPDATAOBJECT lpIDataObject) = 0;
  STDMETHOD(QueryPagesFor)(LPDATAOBJECT lpDataObject) = 0;
};

interface IExtendPropertySheet2 : public IExtendPropertySheet {
  STDMETHOD(GetWatermarks)(LPDATAOBJECT lpIDataObject, HBITMAP* lphWatermark, HBITMAP* lphHeader,
                           HPALETTE* lphPalette, BOOL* bStretch) = 0;
};

interface IControlbar : public IUnknown {
  STDMETHOD(Create)(MMC_CONTROL_TYPE nType, LPEXTENDCONTROLBAR pExtendControlbar, LPUNKNOWN* ppUnknown) = 0;
  STDMETHOD(Attach)(MMC_CONTROL_TYPE nType, LPUNKNOWN lpUnknown) = 0;
  STDMETHOD(Detach)(LPUNKNOWN lpUnknown) = 0;
};

interface IExtendControlbar : public IUnknown {
  STDMETHOD(SetControlbar)(LPCONTROLBAR pControlbar) = 0;
  STDMETHOD(ControlbarNotify)(MMC_NOTIFY_TYPE event, LPARAM arg, LPARAM param) = 0;
};

interface IToolbar : public IUnknown {
  STDMETHOD(AddBitmap)(int nImages, HBITMAP hbmp, int cxSize, int cySize, COLORREF crMask) = 0;
  STDMETHOD(AddButtons)(int nButtons, LPMMCBUTTON lpButtons) = 0;
  STDMETHOD(InsertButton)(int nIndex, LPMMCBUTTON lpButton) = 0;
  STDMETHOD(DeleteButton)(int nIndex) = 0;
  STDMETHOD(GetButtonState)(int idCommand, MMC_BUTTON_STATE nState, BOOL* pState) = 0;
  STDMETHOD(SetButtonState)(int idCommand, MMC_BUTTON_STATE nState, BOOL bState) = 0;
};

interface IConsoleVerb : public IUnknown {
  STDMETHOD(GetVerbState)(MMC_CONSOLE_VERB eCmdID, MMC_BUTTON_STATE nState, BOOL* pState) = 0;
  STDMETHOD(SetVerbState)(MMC_CONSOLE_VERB eCmdID, MMC_BUTTON_STATE nState, BOOL bState) = 0;
  STDMETHOD(SetDefaultVerb)(MMC_CONSOLE_VERB eCmdID) = 0;
  STDMETHOD(GetDefaultVerb)(MMC_CONSOLE_VERB* peCmdID) = 0;
};

interface ISnapinAbout : public IUnknown {
  STDMETHOD(GetSnapinDescription)(LPOLESTR* lpDescription) = 0;
  STDMETHOD(GetProvider)(LPOLESTR* lpName) = 0;
  STDMETHOD(GetSnapinVersion)(LPOLESTR* lpVersion) = 0;
  STDMETHOD(GetSnapinImage)(HICON* hAppIcon) = 0;
  STDMETHOD(GetStaticFolderImage)(HBITMAP* hSmallImage, HBITMAP* hSmallImageOpen, HBITMAP* hLargeImage,
                                  COLORREF* cMask) = 0;
};

interface IMenuButton : public IUnknown {
  STDMETHOD(AddButton)(int idCommand, LPOLESTR lpButtonText, LPOLESTR lpTooltipText) = 0;
  STDMETHOD(SetButton)(int idCommand, LPOLESTR lpButtonText, LPOLESTR lpTooltipText) = 0;
  STDMETHOD(SetButtonState)(int idCommand, MMC_BUTTON_STATE nState, BOOL bState) = 0;
};

interface ISnapinHelp : public IUnknown {
  STDMETHOD(GetHelpTopic)(LPOLESTR* lpCompiledHelpFile) = 0;
};

interface IDisplayHelp : public IUnknown {
  STDMETHOD(ShowTopic)(LPOLESTR pszHelpTopic) = 0;
};

interface IRequiredExtensions : public IUnknown {
  STDMETHOD(EnableAllExtensions)() = 0;
  STDMETHOD(GetFirstExtension)(LPCLSID pExtCLSID) = 0;
  STDMETHOD(GetNextExtension)(LPCLSID pExtCLSID) = 0;
};
#endif  // __cplusplus

WINPORT_UUIDOF(IComponentData)
WINPORT_UUIDOF(IComponent)
WINPORT_UUIDOF(IResultDataCompare)
WINPORT_UUIDOF(IResultOwnerData)
WINPORT_UUIDOF(IConsole)
WINPORT_UUIDOF(IConsole2)
WINPORT_UUIDOF(IHeaderCtrl)
WINPORT_UUIDOF(IHeaderCtrl2)
WINPORT_UUIDOF(IContextMenuCallback)
WINPORT_UUIDOF(IContextMenuProvider)
WINPORT_UUIDOF(IExtendContextMenu)
WINPORT_UUIDOF(IImageList)
WINPORT_UUIDOF(IResultData)
WINPORT_UUIDOF(IConsoleNameSpace)
WINPORT_UUIDOF(IConsoleNameSpace2)
WINPORT_UUIDOF(IPropertySheetCallback)
WINPORT_UUIDOF(IPropertySheetProvider)
WINPORT_UUIDOF(IExtendPropertySheet)
WINPORT_UUIDOF(IExtendPropertySheet2)
WINPORT_UUIDOF(IControlbar)
WINPORT_UUIDOF(IExtendControlbar)
WINPORT_UUIDOF(IToolbar)
WINPORT_UUIDOF(IConsoleVerb)
WINPORT_UUIDOF(ISnapinAbout)
WINPORT_UUIDOF(IMenuButton)
WINPORT_UUIDOF(ISnapinHelp)
WINPORT_UUIDOF(IDisplayHelp)
WINPORT_UUIDOF(IRequiredExtensions)

// What a property page tells the console when it changes (the handle the
// console gave CreatePropertyPages), and the help a page asks for.
//
// The port's handles: a console gives CreatePropertyPages the address of
// a WINPORT_MMC_NOTIFY it keeps. MMCPropertyChangeNotify posts the
// registered message WINPORT_MMC_PROPERTY_CHANGE to its hwnd (wParam the
// handle, lParam the page's param), MMCFreeNotifyHandle posts
// WINPORT_MMC_FREE_NOTIFY (wParam the handle), and MMCPropertyHelp sends
// WINPORT_MMC_PROPERTY_HELP (lParam the topic) to the window a console
// named with WinportMMCSetHelpWindow.
typedef struct _WINPORT_MMC_NOTIFY {
  DWORD cbSize;
  HWND hwnd;
  LPARAM lUser;
} WINPORT_MMC_NOTIFY;
#define WINPORT_MMC_PROPERTY_CHANGE L"WinportMMCPropertyChange"
#define WINPORT_MMC_FREE_NOTIFY L"WinportMMCFreeNotify"
#define WINPORT_MMC_PROPERTY_HELP L"WinportMMCPropertyHelp"
__WINPORT_EXTERN_C void WINAPI WinportMMCSetHelpWindow(HWND hwnd);
__WINPORT_EXTERN_C HRESULT WINAPI MMCPropertyChangeNotify(LONG_PTR lNotifyHandle, LPARAM param);
__WINPORT_EXTERN_C HRESULT WINAPI MMCPropertyHelp(LPOLESTR pszHelpTopic);
__WINPORT_EXTERN_C HRESULT WINAPI MMCFreeNotifyHandle(LONG_PTR lNotifyHandle);
__WINPORT_EXTERN_C HRESULT WINAPI MMCPropPageCallback(void* vpsp);

#endif
