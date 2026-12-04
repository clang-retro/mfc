// taskbar.cpp - the Windows 7 taskbar (MFC 10): the frame's taskbar
// button (its progress bar and overlay icon, through ITaskbarList3) and
// the application's jump list (CJumpList, through
// ICustomDestinationList).
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// The SDK declares the jump list's interfaces only for Windows 7 and
// later; they are still found at run time, so the library runs on older
// Windows, where the calls do nothing.
#if defined(_WIN32) && !defined(NTDDI_VERSION)
#define NTDDI_VERSION 0x06010000
#endif
#include "afximpl.h"
#include <afxadv.h>

// ---------------------------------------------------------------------
// The interfaces and classes, named here so that the library needs no
// import library for them.

#ifndef _WINPORT
static const CLSID _afxClsidTaskbarList = {
    0x56fdf344, 0xfd6d, 0x11d0, {0x95, 0x8a, 0x00, 0x60, 0x97, 0xc9, 0xa0, 0x90}};
static const IID _afxIidTaskbarList3 = {
    0xea1afb91, 0x9e28, 0x4b86, {0x90, 0xe9, 0x9e, 0x9f, 0x8a, 0x5e, 0xef, 0xaf}};
static const CLSID _afxClsidDestinationList = {
    0x77f10cf0, 0x3db5, 0x4966, {0xb5, 0x20, 0xb7, 0xc5, 0x4f, 0xd3, 0x5e, 0xd6}};
static const IID _afxIidCustomDestinationList = {
    0x6332debf, 0x87b5, 0x4670, {0x90, 0xc0, 0x5e, 0x57, 0xb4, 0x08, 0xa4, 0x9e}};
static const IID _afxIidObjectCollection = {
    0x5632b1a4, 0xe38a, 0x400a, {0x92, 0x8a, 0xd4, 0xcd, 0x63, 0x23, 0x02, 0x95}};
static const IID _afxIidObjectArray = {
    0x92ca9dcd, 0x5622, 0x4bba, {0xa8, 0x05, 0x5e, 0x9f, 0x54, 0x1b, 0xd8, 0xc9}};
static const CLSID _afxClsidShellLink = {
    0x00021401, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
static const IID _afxIidShellLinkW = {
    0x000214f9, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
static const IID _afxIidPropertyStore = {
    0x886d8eeb, 0x8cf2, 0x4446, {0x8d, 0x02, 0xcd, 0xba, 0x1d, 0xbd, 0xcf, 0x99}};
static const IID _afxIidShellItem = {
    0x43826d1e, 0xe718, 0x42ee, {0xbc, 0x55, 0xa1, 0xe2, 0x61, 0xc3, 0x7b, 0xfe}};
static const IID _afxIidUnknown = {
    0x00000000, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
static const PROPERTYKEY _afxPkeyTitle = {
    {0xf29f85e0, 0x4ff9, 0x1068, {0xab, 0x91, 0x08, 0x00, 0x2b, 0x27, 0xb3, 0xd9}}, 2};
static const PROPERTYKEY _afxPkeyIsDestListSeparator = {
    {0x9f4c2855, 0x9f79, 0x4b39, {0xa8, 0xd0, 0xe1, 0xd4, 0x2d, 0xe1, 0xd5, 0xf3}}, 6};

// The function of the given name in the given system DLL, or NULL before
// the Windows version that has it.
static FARPROC _AfxSystemProc(LPCTSTR lpszModule, LPCSTR lpszName) {
  HMODULE hModule = ::GetModuleHandle(lpszModule);
  if (hModule == NULL) hModule = ::LoadLibrary(lpszModule);
  return hModule != NULL ? ::GetProcAddress(hModule, lpszName) : NULL;
}

// A shell item for a path (SHCreateItemFromParsingName, Vista and later).
static IShellItem* _AfxShellItemFromPath(LPCTSTR lpszPath) {
  typedef HRESULT(WINAPI * PFN)(PCWSTR, IBindCtx*, REFIID, void**);
  PFN pfn = (PFN)(void*)_AfxSystemProc(_T("shell32.dll"), "SHCreateItemFromParsingName");
  if (pfn == NULL || lpszPath == NULL || *lpszPath == 0) return NULL;
  IShellItem* psi = NULL;
  if (FAILED(pfn(CStringW(lpszPath), NULL, _afxIidShellItem, (void**)&psi))) return NULL;
  return psi;
}
#endif  // !_WINPORT

// ---------------------------------------------------------------------
// The frame's taskbar button

// What the frame gave its button, given again when the taskbar makes the
// button again (as after Explorer restarts).
struct _AFX_FRAME_TASKBAR {
  ITaskbarList3* pList;
  BOOL bTried;  // the list was asked for, and is not there
  int nRangeMin, nRangeMax, nPos;
  BOOL bPos;
  TBPFLAG nState;
  BOOL bState;
  HICON hOverlay;  // the frame's copy
  CStringW strOverlayDescr;
  BOOL bOverlay;
};

/// The message the taskbar sends a top-level window once it has made the
/// window's button.
UINT AFXAPI _AfxTaskbarButtonCreatedMessage() {
  static UINT nMsg = 0;
  if (nMsg == 0) nMsg = ::RegisterWindowMessage(_T("TaskbarButtonCreated"));
  return nMsg;
}

/// Lets the taskbar's messages reach the frame when the process is
/// elevated and Explorer is not (Vista's message filter).
void AFXAPI _AfxAllowTaskbarMessages(HWND hWnd) {
#ifndef _WINPORT
  typedef BOOL(WINAPI * PFNEX)(HWND, UINT, DWORD, void*);
  typedef BOOL(WINAPI * PFN)(UINT, DWORD);
  static PFNEX pfnEx = NULL;
  static PFN pfn = NULL;
  static BOOL bLooked = FALSE;
  if (!bLooked) {
    pfnEx = (PFNEX)(void*)_AfxSystemProc(_T("user32.dll"), "ChangeWindowMessageFilterEx");
    pfn = (PFN)(void*)_AfxSystemProc(_T("user32.dll"), "ChangeWindowMessageFilter");
    bLooked = TRUE;
  }
  UINT nMsg = _AfxTaskbarButtonCreatedMessage();
  if (pfnEx != NULL)
    pfnEx(hWnd, nMsg, 1 /*MSGFLT_ALLOW*/, NULL);
  else if (pfn != NULL)
    pfn(nMsg, 1 /*MSGFLT_ADD*/);
#else
  (void)hWnd;
#endif
}

/// The taskbar's ITaskbarList3 for the frame's button, made on first use.
/// NULL before Windows 7, and when COM is not started on the thread.
ITaskbarList3* CFrameWnd::_AfxGetTaskbarList3() {
  if (m_pTaskbar == NULL) {
    m_pTaskbar = new _AFX_FRAME_TASKBAR;
    m_pTaskbar->pList = NULL;
    m_pTaskbar->bTried = FALSE;
    m_pTaskbar->nRangeMin = 0;
    m_pTaskbar->nRangeMax = 100;
    m_pTaskbar->nPos = 0;
    m_pTaskbar->bPos = FALSE;
    m_pTaskbar->nState = TBPF_NOPROGRESS;
    m_pTaskbar->bState = FALSE;
    m_pTaskbar->hOverlay = NULL;
    m_pTaskbar->bOverlay = FALSE;
  }
#ifndef _WINPORT
  if (m_pTaskbar->pList == NULL && !m_pTaskbar->bTried) {
    ITaskbarList3* pList = NULL;
    HRESULT hr = ::CoCreateInstance(_afxClsidTaskbarList, NULL, CLSCTX_INPROC_SERVER,
                                    _afxIidTaskbarList3, (void**)&pList);
    if (SUCCEEDED(hr) && FAILED(hr = pList->HrInit())) {
      pList->Release();
      pList = NULL;
    }
    m_pTaskbar->pList = pList;
    // Without COM the list may come later; otherwise there is none.
    if (pList == NULL && hr != CO_E_NOTINITIALIZED) m_pTaskbar->bTried = TRUE;
  }
#endif
  return m_pTaskbar->pList;
}

// The frame whose button the calls go to: a child frame's (an MDI
// child's) top-level frame.
static CFrameWnd* _AfxTaskbarFrame(CFrameWnd* pFrame) {
  if (pFrame->GetSafeHwnd() != NULL && (pFrame->GetStyle() & WS_CHILD)) {
    CFrameWnd* pTop = pFrame->GetTopLevelFrame();
    if (pTop != NULL) return pTop;
  }
  return pFrame;
}

static void _AfxApplyProgressValue(HWND hWnd, _AFX_FRAME_TASKBAR* p) {
#ifndef _WINPORT
  if (p->pList == NULL || hWnd == NULL || !p->bPos) return;
  int nRange = p->nRangeMax - p->nRangeMin;
  int nPos = p->nPos - p->nRangeMin;
  if (nRange < 0) nRange = 0;
  if (nPos < 0) nPos = 0;
  if (nPos > nRange) nPos = nRange;
  p->pList->SetProgressValue(hWnd, (ULONGLONG)nPos, (ULONGLONG)nRange);
#else
  (void)hWnd;
  (void)p;
#endif
}

static void _AfxApplyProgressState(HWND hWnd, _AFX_FRAME_TASKBAR* p) {
#ifndef _WINPORT
  if (p->pList != NULL && hWnd != NULL && p->bState) p->pList->SetProgressState(hWnd, p->nState);
#else
  (void)hWnd;
  (void)p;
#endif
}

static BOOL _AfxApplyOverlay(HWND hWnd, _AFX_FRAME_TASKBAR* p) {
#ifndef _WINPORT
  if (p->pList == NULL || hWnd == NULL || !p->bOverlay) return FALSE;
  return SUCCEEDED(p->pList->SetOverlayIcon(
      hWnd, p->hOverlay, p->strOverlayDescr.IsEmpty() ? NULL : (LPCWSTR)p->strOverlayDescr));
#else
  (void)hWnd;
  (void)p;
  return FALSE;
#endif
}

/// Sets the range of the button's progress bar (0 to 100 at first).
void CFrameWnd::SetProgressBarRange(int nRangeMin, int nRangeMax) {
  CFrameWnd* pFrame = _AfxTaskbarFrame(this);
  if (pFrame != this) {
    pFrame->SetProgressBarRange(nRangeMin, nRangeMax);
    return;
  }
  _AfxGetTaskbarList3();
  m_pTaskbar->nRangeMin = nRangeMin;
  m_pTaskbar->nRangeMax = nRangeMax;
  _AfxApplyProgressValue(m_hWnd, m_pTaskbar);
}

/// Sets the position of the button's progress bar, in its range. The bar
/// shows (in the normal state) if it was hidden.
void CFrameWnd::SetProgressBarPosition(int nProgressPos) {
  CFrameWnd* pFrame = _AfxTaskbarFrame(this);
  if (pFrame != this) {
    pFrame->SetProgressBarPosition(nProgressPos);
    return;
  }
  _AfxGetTaskbarList3();
  m_pTaskbar->nPos = nProgressPos;
  m_pTaskbar->bPos = TRUE;
  // Setting a value shows a hidden bar.
  if (m_pTaskbar->bState && m_pTaskbar->nState == TBPF_NOPROGRESS)
    m_pTaskbar->nState = TBPF_NORMAL;
  _AfxApplyProgressValue(m_hWnd, m_pTaskbar);
}

/// Sets the state of the button's progress bar: TBPF_NOPROGRESS (hidden),
/// TBPF_INDETERMINATE, TBPF_NORMAL, TBPF_ERROR or TBPF_PAUSED.
void CFrameWnd::SetProgressBarState(TBPFLAG tbpFlags) {
  CFrameWnd* pFrame = _AfxTaskbarFrame(this);
  if (pFrame != this) {
    pFrame->SetProgressBarState(tbpFlags);
    return;
  }
  _AfxGetTaskbarList3();
  m_pTaskbar->nState = tbpFlags;
  m_pTaskbar->bState = TRUE;
  if (tbpFlags == TBPF_NOPROGRESS) m_pTaskbar->bPos = FALSE;
  _AfxApplyProgressState(m_hWnd, m_pTaskbar);
}

/// Puts the icon resource (16 by 16) over the corner of the button, with
/// a description for accessibility.
void CFrameWnd::SetTaskbarOverlayIcon(UINT nIDResource, LPCTSTR lpcszDescr) {
  HINSTANCE hInst = AfxFindResourceHandle(MAKEINTRESOURCE(nIDResource), RT_GROUP_ICON);
  HICON hIcon = (HICON)::LoadImage(hInst, MAKEINTRESOURCE(nIDResource), IMAGE_ICON,
                                   ::GetSystemMetrics(SM_CXSMICON),
                                   ::GetSystemMetrics(SM_CYSMICON), 0);
  if (hIcon == NULL) return;
  SetTaskbarOverlayIcon(hIcon, lpcszDescr);
  ::DestroyIcon(hIcon);
}

/// Puts the icon over the corner of the button (NULL takes it away). The
/// frame keeps a copy, so the caller may destroy its icon.
BOOL CFrameWnd::SetTaskbarOverlayIcon(HICON hIcon, LPCTSTR lpcszDescr) {
  CFrameWnd* pFrame = _AfxTaskbarFrame(this);
  if (pFrame != this) return pFrame->SetTaskbarOverlayIcon(hIcon, lpcszDescr);
  _AfxGetTaskbarList3();
  if (m_pTaskbar->hOverlay != NULL) ::DestroyIcon(m_pTaskbar->hOverlay);
  m_pTaskbar->hOverlay = hIcon != NULL ? ::CopyIcon(hIcon) : NULL;
  m_pTaskbar->strOverlayDescr = lpcszDescr != NULL ? CStringW(lpcszDescr) : CStringW();
  m_pTaskbar->bOverlay = TRUE;
  return _AfxApplyOverlay(m_hWnd, m_pTaskbar);
}

/// Gives the new button what the frame gave the old one.
void CFrameWnd::_AfxTaskbarButtonCreated() {
  if (m_pTaskbar == NULL) return;
  if (_AfxGetTaskbarList3() == NULL) return;
  _AfxApplyProgressValue(m_hWnd, m_pTaskbar);
  _AfxApplyProgressState(m_hWnd, m_pTaskbar);
  _AfxApplyOverlay(m_hWnd, m_pTaskbar);
}

/// Lets go of the taskbar list and the overlay icon.
void CFrameWnd::_AfxReleaseTaskbar() {
  if (m_pTaskbar == NULL) return;
#ifndef _WINPORT
  if (m_pTaskbar->pList != NULL) m_pTaskbar->pList->Release();
#endif
  if (m_pTaskbar->hOverlay != NULL) ::DestroyIcon(m_pTaskbar->hOverlay);
  delete m_pTaskbar;
  m_pTaskbar = NULL;
}

// ---------------------------------------------------------------------
// CJumpList

CJumpList::CJumpList(BOOL bAutoCommit) {
  m_pDestList = NULL;
  m_pRemovedItems = NULL;
  m_pTasks = NULL;
  m_nMaxSlots = 0;
  m_bAutoCommit = bAutoCommit;
  m_bInitialized = FALSE;
  CWinApp* pApp = AfxGetApp();
  if (pApp != NULL && pApp->m_pszAppID != NULL) m_strAppID = pApp->m_pszAppID;
}

/// Commits the list when it was started or has items (with bAutoCommit),
/// and lets go of it.
CJumpList::~CJumpList() {
  if (m_bAutoCommit && (m_bInitialized || m_pTasks != NULL || m_arrCategories.GetSize() > 0 ||
                        m_arrKnownCategories.GetSize() > 0))
    CommitList();
  else
    AbortList();
  _Release();
#ifndef _WINPORT
  if (m_pDestList != NULL) m_pDestList->Release();
#endif
  m_pDestList = NULL;
}

void CJumpList::SetAppID(LPCTSTR strAppID) {
  m_strAppID = strAppID;
}

#ifndef _WINPORT

// The shell's destination list (Windows 7).
BOOL CJumpList::_EnsureList() {
  if (m_pDestList != NULL) return TRUE;
  return SUCCEEDED(::CoCreateInstance(_afxClsidDestinationList, NULL, CLSCTX_INPROC_SERVER,
                                      _afxIidCustomDestinationList, (void**)&m_pDestList));
}

BOOL CJumpList::InitializeList() {
  if (m_bInitialized) return TRUE;
  if (!_EnsureList()) return FALSE;
  if (!m_strAppID.IsEmpty()) m_pDestList->SetAppID(CStringW(m_strAppID));
  if (m_pRemovedItems != NULL) {
    m_pRemovedItems->Release();
    m_pRemovedItems = NULL;
  }
  if (FAILED(m_pDestList->BeginList(&m_nMaxSlots, _afxIidObjectArray, (void**)&m_pRemovedItems)))
    return FALSE;
  m_bInitialized = TRUE;
  return TRUE;
}

// The object collection the lists are built in: the library's own, as
// the shell takes any IObjectArray (and some shells, such as Wine's, have
// no EnumerableObjectCollection).
class _AfxObjectCollection final : public IObjectCollection {
public:
  _AfxObjectCollection() : m_nRef(1) {}
  ~_AfxObjectCollection() { Clear(); }

  // IUnknown
  STDMETHOD(QueryInterface)(REFIID riid, void** ppv) {
    if (ppv == NULL) return E_POINTER;
    if (IsEqualIID(riid, _afxIidUnknown) || IsEqualIID(riid, _afxIidObjectArray) ||
        IsEqualIID(riid, _afxIidObjectCollection)) {
      *ppv = static_cast<IObjectCollection*>(this);
      AddRef();
      return S_OK;
    }
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  STDMETHOD_(ULONG, AddRef)() { return (ULONG)::InterlockedIncrement(&m_nRef); }
  STDMETHOD_(ULONG, Release)() {
    LONG n = ::InterlockedDecrement(&m_nRef);
    if (n == 0) delete this;
    return (ULONG)n;
  }

  // IObjectArray
  STDMETHOD(GetCount)(UINT* pcObjects) {
    if (pcObjects == NULL) return E_POINTER;
    *pcObjects = (UINT)m_items.GetSize();
    return S_OK;
  }
  STDMETHOD(GetAt)(UINT uiIndex, REFIID riid, void** ppv) {
    if (ppv == NULL) return E_POINTER;
    *ppv = NULL;
    if (uiIndex >= (UINT)m_items.GetSize()) return E_INVALIDARG;
    return ((IUnknown*)m_items[uiIndex])->QueryInterface(riid, ppv);
  }

  // IObjectCollection
  STDMETHOD(AddObject)(IUnknown* punk) {
    if (punk == NULL) return E_POINTER;
    punk->AddRef();
    m_items.Add(punk);
    return S_OK;
  }
  STDMETHOD(AddFromArray)(IObjectArray* poaSource) {
    if (poaSource == NULL) return E_POINTER;
    UINT nCount = 0;
    HRESULT hr = poaSource->GetCount(&nCount);
    for (UINT i = 0; SUCCEEDED(hr) && i < nCount; i++) {
      IUnknown* punk = NULL;
      hr = poaSource->GetAt(i, _afxIidUnknown, (void**)&punk);
      if (SUCCEEDED(hr)) m_items.Add(punk);
    }
    return hr;
  }
  STDMETHOD(RemoveObjectAt)(UINT uiIndex) {
    if (uiIndex >= (UINT)m_items.GetSize()) return E_INVALIDARG;
    ((IUnknown*)m_items[uiIndex])->Release();
    m_items.RemoveAt(uiIndex);
    return S_OK;
  }
  STDMETHOD(Clear)() {
    for (INT_PTR i = 0; i < m_items.GetSize(); i++) ((IUnknown*)m_items[i])->Release();
    m_items.RemoveAll();
    return S_OK;
  }

private:
  LONG m_nRef;
  CPtrArray m_items;  // IUnknown*, each holding a reference
};

static IObjectCollection* _AfxNewCollection() {
  return new _AfxObjectCollection;
}

// The collection of the category's items, made on first use.
IObjectCollection* CJumpList::_CategoryCollection(LPCTSTR strCategoryName) {
  if (strCategoryName == NULL || *strCategoryName == 0) return NULL;
  for (INT_PTR i = 0; i < m_arrCategoryNames.GetSize(); i++) {
    if (m_arrCategoryNames[i] == strCategoryName) return (IObjectCollection*)m_arrCategories[i];
  }
  IObjectCollection* pColl = _AfxNewCollection();
  if (pColl == NULL) return NULL;
  m_arrCategoryNames.Add(strCategoryName);
  m_arrCategories.Add(pColl);
  return pColl;
}

BOOL CJumpList::AddKnownCategory(KNOWNDESTCATEGORY category) {
  if (category != KDC_FREQUENT && category != KDC_RECENT) return FALSE;
  for (INT_PTR i = 0; i < m_arrKnownCategories.GetSize(); i++) {
    if (m_arrKnownCategories[i] == (DWORD)category) return TRUE;
  }
  m_arrKnownCategories.Add((DWORD)category);
  return TRUE;
}

BOOL CJumpList::AddDestination(LPCTSTR strCategoryName, LPCTSTR strDestinationPath) {
  IShellItem* psi = _AfxShellItemFromPath(strDestinationPath);
  if (psi == NULL) return FALSE;
  BOOL bOK = AddDestination(strCategoryName, psi);
  psi->Release();
  return bOK;
}

BOOL CJumpList::AddDestination(LPCTSTR strCategoryName, IShellItem* pShellItem) {
  if (pShellItem == NULL) return FALSE;
  IObjectCollection* pColl = _CategoryCollection(strCategoryName);
  return pColl != NULL && SUCCEEDED(pColl->AddObject(pShellItem));
}

BOOL CJumpList::AddDestination(LPCTSTR strCategoryName, IShellLink* pShellLink) {
  if (pShellLink == NULL) return FALSE;
  IObjectCollection* pColl = _CategoryCollection(strCategoryName);
  return pColl != NULL && SUCCEEDED(pColl->AddObject(pShellLink));
}

// Sets a property of a shell link (its title, or the separator flag).
static BOOL _AfxSetLinkProperty(IUnknown* pLink, const PROPERTYKEY& key, const PROPVARIANT& pv) {
  IPropertyStore* pStore = NULL;
  if (FAILED(pLink->QueryInterface(_afxIidPropertyStore, (void**)&pStore))) return FALSE;
  BOOL bOK = SUCCEEDED(pStore->SetValue(key, pv)) && SUCCEEDED(pStore->Commit());
  pStore->Release();
  return bOK;
}

static IShellLinkW* _AfxNewShellLink() {
  IShellLinkW* psl = NULL;
  if (FAILED(::CoCreateInstance(_afxClsidShellLink, NULL, CLSCTX_INPROC_SERVER, _afxIidShellLinkW,
                                (void**)&psl)))
    return NULL;
  return psl;
}

/// Adds a task: a link to the program (or another), with its command
/// line, title and icon (strIconLocation, NULL for the program's own).
BOOL CJumpList::AddTask(LPCTSTR strTargetExecutablePath, LPCTSTR strCommandLineArgs,
                        LPCTSTR strTitle, LPCTSTR strIconLocation, int iIconIndex) {
  if (strTargetExecutablePath == NULL || strTitle == NULL) return FALSE;
  IShellLinkW* psl = _AfxNewShellLink();
  if (psl == NULL) return FALSE;
  BOOL bOK = SUCCEEDED(psl->SetPath(CStringW(strTargetExecutablePath)));
  if (bOK && strCommandLineArgs != NULL) bOK = SUCCEEDED(psl->SetArguments(CStringW(strCommandLineArgs)));
  if (bOK && strIconLocation != NULL && *strIconLocation != 0)
    psl->SetIconLocation(CStringW(strIconLocation), iIconIndex);
  if (bOK) {
    // The title is the link's PKEY_Title; the shell shows the target's
    // name when it is not there.
    CStringW strTitleW(strTitle);
    PROPVARIANT pv;
    memset(&pv, 0, sizeof(pv));
    pv.vt = VT_LPWSTR;
    pv.pwszVal = strTitleW.GetBuffer();
    _AfxSetLinkProperty(psl, _afxPkeyTitle, pv);
    strTitleW.ReleaseBuffer();
  }
  if (bOK) {
    if (m_pTasks == NULL) m_pTasks = _AfxNewCollection();
    bOK = m_pTasks != NULL && SUCCEEDED(m_pTasks->AddObject(psl));
  }
  psl->Release();
  return bOK;
}

BOOL CJumpList::AddTask(IShellLink* pShellLink) {
  if (pShellLink == NULL) return FALSE;
  if (m_pTasks == NULL) m_pTasks = _AfxNewCollection();
  return m_pTasks != NULL && SUCCEEDED(m_pTasks->AddObject(pShellLink));
}

BOOL CJumpList::AddTasks(IObjectArray* pObjectCollection) {
  if (pObjectCollection == NULL) return FALSE;
  if (m_pTasks == NULL) m_pTasks = _AfxNewCollection();
  return m_pTasks != NULL && SUCCEEDED(m_pTasks->AddFromArray(pObjectCollection));
}

/// Adds a line between tasks (a link marked as a separator).
BOOL CJumpList::AddTaskSeparator() {
  IShellLinkW* psl = _AfxNewShellLink();
  if (psl == NULL) return FALSE;
  PROPVARIANT pv;
  memset(&pv, 0, sizeof(pv));
  pv.vt = VT_BOOL;
  pv.boolVal = VARIANT_TRUE;
  BOOL bOK = _AfxSetLinkProperty(psl, _afxPkeyIsDestListSeparator, pv);
  if (bOK) {
    if (m_pTasks == NULL) m_pTasks = _AfxNewCollection();
    bOK = m_pTasks != NULL && SUCCEEDED(m_pTasks->AddObject(psl));
  }
  psl->Release();
  return bOK;
}

// What tells two items apart: a shell item's parsing name, or a link's
// target and arguments.
static CStringW _AfxItemKey(IUnknown* pItem) {
  CStringW str;
  IShellItem* psi = NULL;
  if (SUCCEEDED(pItem->QueryInterface(_afxIidShellItem, (void**)&psi))) {
    LPWSTR pwsz = NULL;
    if (SUCCEEDED(psi->GetDisplayName(SIGDN_DESKTOPABSOLUTEPARSING, &pwsz)) && pwsz != NULL) {
      str = L"I:";
      str += pwsz;
      ::CoTaskMemFree(pwsz);
    }
    psi->Release();
    return str;
  }
  IShellLinkW* psl = NULL;
  if (SUCCEEDED(pItem->QueryInterface(_afxIidShellLinkW, (void**)&psl))) {
    WCHAR szPath[MAX_PATH] = L"", szArgs[1024] = L"";
    psl->GetPath(szPath, MAX_PATH, NULL, 0);
    psl->GetArguments(szArgs, 1024);
    str = L"L:";
    str += szPath;
    str += L"|";
    str += szArgs;
    psl->Release();
  }
  return str;
}

// Whether the user removed the item from the jump list; the shell turns
// down a category that has it.
BOOL CJumpList::_IsRemoved(IUnknown* pItem) {
  if (m_pRemovedItems == NULL) return FALSE;
  UINT nCount = 0;
  if (FAILED(m_pRemovedItems->GetCount(&nCount)) || nCount == 0) return FALSE;
  CStringW strKey = _AfxItemKey(pItem);
  if (strKey.IsEmpty()) return FALSE;
  for (UINT i = 0; i < nCount; i++) {
    IUnknown* pRemoved = NULL;
    if (FAILED(m_pRemovedItems->GetAt(i, _afxIidUnknown, (void**)&pRemoved))) continue;
    BOOL bSame = _AfxItemKey(pRemoved).CompareNoCase(strKey) == 0;
    pRemoved->Release();
    if (bSame) return TRUE;
  }
  return FALSE;
}

/// Gives the shell the list: the known categories, the program's
/// categories (less what the user removed), and the tasks.
BOOL CJumpList::CommitList() {
  if (!InitializeList()) {
    _Release();
    return FALSE;
  }
  for (INT_PTR i = 0; i < m_arrKnownCategories.GetSize(); i++)
    m_pDestList->AppendKnownCategory((KNOWNDESTCATEGORY)m_arrKnownCategories[i]);
  for (INT_PTR i = 0; i < m_arrCategories.GetSize(); i++) {
    IObjectCollection* pColl = (IObjectCollection*)m_arrCategories[i];
    IObjectCollection* pKept = _AfxNewCollection();
    if (pKept == NULL) continue;
    UINT nCount = 0;
    pColl->GetCount(&nCount);
    for (UINT j = 0; j < nCount; j++) {
      IUnknown* pItem = NULL;
      if (FAILED(pColl->GetAt(j, _afxIidUnknown, (void**)&pItem))) continue;
      if (!_IsRemoved(pItem)) pKept->AddObject(pItem);
      pItem->Release();
    }
    UINT nKept = 0;
    pKept->GetCount(&nKept);
    IObjectArray* pArray = NULL;
    if (nKept > 0 && SUCCEEDED(pKept->QueryInterface(_afxIidObjectArray, (void**)&pArray))) {
      m_pDestList->AppendCategory(CStringW(m_arrCategoryNames[i]), pArray);
      pArray->Release();
    }
    pKept->Release();
  }
  if (m_pTasks != NULL) {
    UINT nCount = 0;
    m_pTasks->GetCount(&nCount);
    IObjectArray* pArray = NULL;
    if (nCount > 0 && SUCCEEDED(m_pTasks->QueryInterface(_afxIidObjectArray, (void**)&pArray))) {
      m_pDestList->AddUserTasks(pArray);
      pArray->Release();
    }
  }
  BOOL bOK = SUCCEEDED(m_pDestList->CommitList());
  m_bInitialized = FALSE;
  _Release();
  return bOK;
}

void CJumpList::AbortList() {
  if (m_bInitialized && m_pDestList != NULL) m_pDestList->AbortList();
  m_bInitialized = FALSE;
  _Release();
}

void CJumpList::ClearAllDestinations() {
  for (INT_PTR i = 0; i < m_arrCategories.GetSize(); i++)
    ((IObjectCollection*)m_arrCategories[i])->Release();
  m_arrCategories.RemoveAll();
  m_arrCategoryNames.RemoveAll();
}

void CJumpList::ClearAll() {
  ClearAllDestinations();
  m_arrKnownCategories.RemoveAll();
  if (m_pTasks != NULL) m_pTasks->Release();
  m_pTasks = NULL;
}

// Forgets the items, and the removed items of the list that ended.
void CJumpList::_Release() {
  ClearAll();
  if (m_pRemovedItems != NULL && !m_bInitialized) {
    m_pRemovedItems->Release();
    m_pRemovedItems = NULL;
  }
}

#else  // _WINPORT

// Without a taskbar there is no jump list: the calls give FALSE.
BOOL CJumpList::_EnsureList() { return FALSE; }
BOOL CJumpList::InitializeList() { return FALSE; }
IObjectCollection* CJumpList::_CategoryCollection(LPCTSTR) { return NULL; }
BOOL CJumpList::AddKnownCategory(KNOWNDESTCATEGORY) { return FALSE; }
BOOL CJumpList::AddDestination(LPCTSTR, LPCTSTR) { return FALSE; }
BOOL CJumpList::AddDestination(LPCTSTR, IShellItem*) { return FALSE; }
BOOL CJumpList::AddDestination(LPCTSTR, IShellLink*) { return FALSE; }
BOOL CJumpList::AddTask(LPCTSTR, LPCTSTR, LPCTSTR, LPCTSTR, int) { return FALSE; }
BOOL CJumpList::AddTask(IShellLink*) { return FALSE; }
BOOL CJumpList::AddTasks(IObjectArray*) { return FALSE; }
BOOL CJumpList::AddTaskSeparator() { return FALSE; }
BOOL CJumpList::_IsRemoved(IUnknown*) { return FALSE; }
BOOL CJumpList::CommitList() { return FALSE; }
void CJumpList::AbortList() {}
void CJumpList::ClearAllDestinations() {}
void CJumpList::ClearAll() {}
void CJumpList::_Release() {}

#endif  // _WINPORT
