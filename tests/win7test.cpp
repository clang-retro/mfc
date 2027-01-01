// win7test.cpp - the Windows 7 taskbar (MFC 10): the application ID and
// taskbar interaction of CWinApp, the frame's taskbar button (progress
// bar and overlay icon, given again when the taskbar makes the button
// again) and CJumpList (tasks, separators, known and custom categories,
// the items the user removed). The test puts its own taskbar list and
// destination list in place of the shell's (CoRegisterClassObject), so
// that it sees the calls on any Windows; the shell's links are the real
// ones. Without a taskbar (the portable layer)
// it checks that the calls do nothing.
#ifndef NTDDI_VERSION
#define NTDDI_VERSION 0x06010000  // the SDK's ITaskbarList3 and jump list
#endif
#include <afxwin.h>
#include <afxadv.h>
#include <math.h>
#include "testutil.h"

#ifndef _WINPORT
static const CLSID g_clsidTaskbarList = {
    0x56fdf344, 0xfd6d, 0x11d0, {0x95, 0x8a, 0x00, 0x60, 0x97, 0xc9, 0xa0, 0x90}};
static const IID g_iidTaskbarList3 = {
    0xea1afb91, 0x9e28, 0x4b86, {0x90, 0xe9, 0x9e, 0x9f, 0x8a, 0x5e, 0xef, 0xaf}};
static const IID g_iidTaskbarList2 = {
    0x602d4995, 0xb13a, 0x429b, {0xa6, 0x6e, 0x19, 0x35, 0xe4, 0x4f, 0x43, 0x17}};
static const IID g_iidTaskbarList = {
    0x56fdf342, 0xfd6d, 0x11d0, {0x95, 0x8a, 0x00, 0x60, 0x97, 0xc9, 0xa0, 0x90}};
static const CLSID g_clsidDestinationList = {
    0x77f10cf0, 0x3db5, 0x4966, {0xb5, 0x20, 0xb7, 0xc5, 0x4f, 0xd3, 0x5e, 0xd6}};
static const IID g_iidCustomDestinationList = {
    0x6332debf, 0x87b5, 0x4670, {0x90, 0xc0, 0x5e, 0x57, 0xb4, 0x08, 0xa4, 0x9e}};
static const IID g_iidObjectArray = {
    0x92ca9dcd, 0x5622, 0x4bba, {0xa8, 0x05, 0x5e, 0x9f, 0x54, 0x1b, 0xd8, 0xc9}};
static const IID g_iidUnknown = {
    0x00000000, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
static const IID g_iidClassFactory = {
    0x00000001, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
static const IID g_iidShellLinkW = {
    0x000214f9, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
static const IID g_iidShellItem = {
    0x43826d1e, 0xe718, 0x42ee, {0xbc, 0x55, 0xa1, 0xe2, 0x61, 0xc3, 0x7b, 0xfe}};

// ---------------------------------------------------------------------
// The taskbar list: records what the frame gives its button.

class CFakeTaskbar : public ITaskbarList3 {
public:
  LONG m_nRef;
  int m_nInit, m_nValueCalls, m_nStateCalls, m_nOverlayCalls;
  HWND m_hWnd;
  ULONGLONG m_nDone, m_nTotal;
  TBPFLAG m_nState;
  HICON m_hOverlay;
  CStringW m_strDescr;
  CFakeTaskbar() { Reset(); m_nRef = 1; }
  void Reset() {
    m_nInit = m_nValueCalls = m_nStateCalls = m_nOverlayCalls = 0;
    m_hWnd = NULL;
    m_nDone = m_nTotal = 0;
    m_nState = TBPF_NOPROGRESS;
    m_hOverlay = NULL;
    m_strDescr.Empty();
  }
  STDMETHOD(QueryInterface)(REFIID riid, void** ppv) {
    if (IsEqualIID(riid, g_iidUnknown) || IsEqualIID(riid, g_iidTaskbarList) ||
        IsEqualIID(riid, g_iidTaskbarList2) || IsEqualIID(riid, g_iidTaskbarList3)) {
      *ppv = this;
      AddRef();
      return S_OK;
    }
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  STDMETHOD_(ULONG, AddRef)() { return ++m_nRef; }
  STDMETHOD_(ULONG, Release)() { return --m_nRef; }  // static object
  STDMETHOD(HrInit)() { m_nInit++; return S_OK; }
  STDMETHOD(AddTab)(HWND) { return E_NOTIMPL; }
  STDMETHOD(DeleteTab)(HWND) { return E_NOTIMPL; }
  STDMETHOD(ActivateTab)(HWND) { return E_NOTIMPL; }
  STDMETHOD(SetActiveAlt)(HWND) { return E_NOTIMPL; }
  STDMETHOD(MarkFullscreenWindow)(HWND, BOOL) { return E_NOTIMPL; }
  STDMETHOD(SetProgressValue)(HWND hwnd, ULONGLONG ullCompleted, ULONGLONG ullTotal) {
    m_nValueCalls++;
    m_hWnd = hwnd;
    m_nDone = ullCompleted;
    m_nTotal = ullTotal;
    return S_OK;
  }
  STDMETHOD(SetProgressState)(HWND hwnd, TBPFLAG tbpFlags) {
    m_nStateCalls++;
    m_hWnd = hwnd;
    m_nState = tbpFlags;
    return S_OK;
  }
  STDMETHOD(RegisterTab)(HWND, HWND) { return E_NOTIMPL; }
  STDMETHOD(UnregisterTab)(HWND) { return E_NOTIMPL; }
  STDMETHOD(SetTabOrder)(HWND, HWND) { return E_NOTIMPL; }
  STDMETHOD(SetTabActive)(HWND, HWND, DWORD) { return E_NOTIMPL; }
  STDMETHOD(ThumbBarAddButtons)(HWND, UINT, LPTHUMBBUTTON) { return E_NOTIMPL; }
  STDMETHOD(ThumbBarUpdateButtons)(HWND, UINT, LPTHUMBBUTTON) { return E_NOTIMPL; }
  STDMETHOD(ThumbBarSetImageList)(HWND, HIMAGELIST) { return E_NOTIMPL; }
  STDMETHOD(SetOverlayIcon)(HWND hwnd, HICON hIcon, LPCWSTR pszDescription) {
    m_nOverlayCalls++;
    m_hWnd = hwnd;
    m_hOverlay = hIcon;
    m_strDescr = pszDescription != NULL ? pszDescription : L"";
    return S_OK;
  }
  STDMETHOD(SetThumbnailTooltip)(HWND, LPCWSTR) { return E_NOTIMPL; }
  STDMETHOD(SetThumbnailClip)(HWND, RECT*) { return E_NOTIMPL; }
};

// ---------------------------------------------------------------------
// An object array of the test's own (the removed items).

class CFakeArray final : public IObjectArray {
public:
  LONG m_nRef;
  CPtrArray m_items;
  CFakeArray() : m_nRef(1) {}
  ~CFakeArray() {
    for (INT_PTR i = 0; i < m_items.GetSize(); i++) ((IUnknown*)m_items[i])->Release();
  }
  void Add(IUnknown* p) {
    p->AddRef();
    m_items.Add(p);
  }
  STDMETHOD(QueryInterface)(REFIID riid, void** ppv) {
    if (IsEqualIID(riid, g_iidUnknown) || IsEqualIID(riid, g_iidObjectArray)) {
      *ppv = this;
      AddRef();
      return S_OK;
    }
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  STDMETHOD_(ULONG, AddRef)() { return ++m_nRef; }
  STDMETHOD_(ULONG, Release)() {
    ULONG n = --m_nRef;
    if (n == 0) delete this;
    return n;
  }
  STDMETHOD(GetCount)(UINT* pcObjects) {
    *pcObjects = (UINT)m_items.GetSize();
    return S_OK;
  }
  STDMETHOD(GetAt)(UINT uiIndex, REFIID riid, void** ppv) {
    if (uiIndex >= (UINT)m_items.GetSize()) return E_INVALIDARG;
    return ((IUnknown*)m_items[uiIndex])->QueryInterface(riid, ppv);
  }
};

// ---------------------------------------------------------------------
// The destination list: records the jump list it is given.

class CFakeDestList : public ICustomDestinationList {
public:
  LONG m_nRef;
  CStringW m_strAppID;
  int m_nBegin, m_nCommit, m_nAbort;
  CDWordArray m_known;
  CStringArray m_catNames;
  CPtrArray m_cats;  // IObjectArray*
  IObjectArray* m_pTasks;
  CFakeArray* m_pRemoved;  // given by BeginList
  CFakeDestList() : m_nRef(1), m_pTasks(NULL), m_pRemoved(NULL) { Reset(); }
  void Reset() {
    m_strAppID.Empty();
    m_nBegin = m_nCommit = m_nAbort = 0;
    m_known.RemoveAll();
    m_catNames.RemoveAll();
    for (INT_PTR i = 0; i < m_cats.GetSize(); i++) ((IObjectArray*)m_cats[i])->Release();
    m_cats.RemoveAll();
    if (m_pTasks != NULL) m_pTasks->Release();
    m_pTasks = NULL;
  }
  STDMETHOD(QueryInterface)(REFIID riid, void** ppv) {
    if (IsEqualIID(riid, g_iidUnknown) || IsEqualIID(riid, g_iidCustomDestinationList)) {
      *ppv = this;
      AddRef();
      return S_OK;
    }
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  STDMETHOD_(ULONG, AddRef)() { return ++m_nRef; }
  STDMETHOD_(ULONG, Release)() { return --m_nRef; }  // static object
  STDMETHOD(SetAppID)(LPCWSTR pszAppID) {
    m_strAppID = pszAppID;
    return S_OK;
  }
  STDMETHOD(BeginList)(UINT* pcMinSlots, REFIID riid, void** ppv) {
    m_nBegin++;
    *pcMinSlots = 10;
    if (m_pRemoved == NULL) m_pRemoved = new CFakeArray;
    return m_pRemoved->QueryInterface(riid, ppv);
  }
  STDMETHOD(AppendCategory)(LPCWSTR pszCategory, IObjectArray* poa) {
    m_catNames.Add(CString(pszCategory));
    poa->AddRef();
    m_cats.Add(poa);
    return S_OK;
  }
  STDMETHOD(AppendKnownCategory)(KNOWNDESTCATEGORY category) {
    m_known.Add((DWORD)category);
    return S_OK;
  }
  STDMETHOD(AddUserTasks)(IObjectArray* poa) {
    if (m_pTasks != NULL) m_pTasks->Release();
    m_pTasks = poa;
    poa->AddRef();
    return S_OK;
  }
  STDMETHOD(CommitList)() { m_nCommit++; return S_OK; }
  STDMETHOD(GetRemovedDestinations)(REFIID riid, void** ppv) {
    if (m_pRemoved == NULL) m_pRemoved = new CFakeArray;
    return m_pRemoved->QueryInterface(riid, ppv);
  }
  STDMETHOD(DeleteList)(LPCWSTR) { return S_OK; }
  STDMETHOD(AbortList)() { m_nAbort++; return S_OK; }
};

static CFakeTaskbar g_taskbar;
static CFakeDestList g_destList;

// A class factory that hands out one of the objects above.
class CFakeFactory : public IClassFactory {
public:
  IUnknown* m_pObject;
  explicit CFakeFactory(IUnknown* pObject) : m_pObject(pObject) {}
  STDMETHOD(QueryInterface)(REFIID riid, void** ppv) {
    if (IsEqualIID(riid, g_iidUnknown) || IsEqualIID(riid, g_iidClassFactory)) {
      *ppv = this;
      return S_OK;
    }
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  STDMETHOD_(ULONG, AddRef)() { return 2; }
  STDMETHOD_(ULONG, Release)() { return 1; }
  STDMETHOD(CreateInstance)(IUnknown* pOuter, REFIID riid, void** ppv) {
    if (pOuter != NULL) return CLASS_E_NOAGGREGATION;
    return m_pObject->QueryInterface(riid, ppv);
  }
  STDMETHOD(LockServer)(BOOL) { return S_OK; }
};

static CFakeFactory g_taskbarFactory(&g_taskbar);
static CFakeFactory g_destListFactory(&g_destList);

// The path and arguments of a link in an object array.
static BOOL GetLink(IObjectArray* poa, UINT i, CString& strPath, CString& strArgs) {
  IShellLinkW* psl = NULL;
  if (FAILED(poa->GetAt(i, g_iidShellLinkW, (void**)&psl))) return FALSE;
  WCHAR szPath[MAX_PATH] = L"", szArgs[256] = L"";
  psl->GetPath(szPath, MAX_PATH, NULL, 0);
  psl->GetArguments(szArgs, 256);
  psl->Release();
  strPath = CString(szPath);
  strArgs = CString(szArgs);
  return TRUE;
}

static UINT CountOf(IObjectArray* poa) {
  UINT n = 0;
  if (poa != NULL) poa->GetCount(&n);
  return n;
}
#endif  // !_WINPORT

// ---------------------------------------------------------------------

class CTestFrame : public CFrameWnd {
public:
  CTestFrame() {}
};

static void TestApp(CWinApp* pApp) {
  TestLog("application ID...");
  CHECK(pApp->m_pszAppID != NULL && lstrcmp(pApp->m_pszAppID, _T("ClangRetro.Win7Test")) == 0);
  // Before the main window, taskbar interaction can be turned off and on.
  CHECK(pApp->EnableTaskbarInteraction(FALSE));
  CHECK(!pApp->m_bTaskbarInteractionEnabled);
  CHECK(!pApp->IsTaskbarInteractionEnabled());
  CHECK(pApp->EnableTaskbarInteraction(TRUE));
  CHECK(pApp->m_bTaskbarInteractionEnabled);
  TestLog("taskbar interaction: %d", pApp->IsTaskbarInteractionEnabled());
#ifdef _WINPORT
  CHECK(!pApp->IsTaskbarInteractionEnabled());
#endif
}

static void TestButton(CTestFrame* pFrame) {
  TestLog("taskbar button...");
  HICON hIcon = ::LoadIcon(NULL, IDI_APPLICATION);
#ifndef _WINPORT
  g_taskbar.Reset();
  pFrame->SetProgressBarRange(100, 300);
  pFrame->SetProgressBarPosition(150);
  CHECK(g_taskbar.m_nInit == 1);
  CHECK(g_taskbar.m_hWnd == pFrame->m_hWnd);
  CHECK(g_taskbar.m_nDone == 50 && g_taskbar.m_nTotal == 200);
  pFrame->SetProgressBarPosition(400);  // past the end
  CHECK(g_taskbar.m_nDone == 200 && g_taskbar.m_nTotal == 200);
  pFrame->SetProgressBarRange(0, 1000);  // the position stays
  CHECK(g_taskbar.m_nDone == 400 && g_taskbar.m_nTotal == 1000);
  pFrame->SetProgressBarState(TBPF_PAUSED);
  CHECK(g_taskbar.m_nState == TBPF_PAUSED);
  CHECK(pFrame->SetTaskbarOverlayIcon(hIcon, _T("Busy")));
  CHECK(g_taskbar.m_hOverlay != NULL && g_taskbar.m_strDescr == L"Busy");
  // The frame keeps its own copy of the icon.
  CHECK(g_taskbar.m_hOverlay != hIcon);
  CHECK(g_taskbar.m_nInit == 1);  // one list for the frame

  // The taskbar makes the button again (Explorer restarted): the frame
  // gives it everything again, the state after the value.
  int nValue = g_taskbar.m_nValueCalls, nState = g_taskbar.m_nStateCalls,
      nOverlay = g_taskbar.m_nOverlayCalls;
  g_taskbar.m_nState = TBPF_NOPROGRESS;
  g_taskbar.m_nDone = 0;
  g_taskbar.m_hOverlay = NULL;
  pFrame->SendMessage(::RegisterWindowMessage(_T("TaskbarButtonCreated")));
  CHECK(g_taskbar.m_nValueCalls == nValue + 1 && g_taskbar.m_nDone == 400);
  CHECK(g_taskbar.m_nStateCalls == nState + 1 && g_taskbar.m_nState == TBPF_PAUSED);
  CHECK(g_taskbar.m_nOverlayCalls == nOverlay + 1 && g_taskbar.m_hOverlay != NULL);

  // Hiding the bar: no value is given again.
  pFrame->SetProgressBarState(TBPF_NOPROGRESS);
  CHECK(g_taskbar.m_nState == TBPF_NOPROGRESS);
  nValue = g_taskbar.m_nValueCalls;
  pFrame->SendMessage(::RegisterWindowMessage(_T("TaskbarButtonCreated")));
  CHECK(g_taskbar.m_nValueCalls == nValue && g_taskbar.m_nState == TBPF_NOPROGRESS);
  // Taking the overlay away.
  CHECK(pFrame->SetTaskbarOverlayIcon((HICON)NULL, NULL));
  CHECK(g_taskbar.m_hOverlay == NULL && g_taskbar.m_strDescr.IsEmpty());
  TestLog("button: %d value, %d state, %d overlay calls", g_taskbar.m_nValueCalls,
          g_taskbar.m_nStateCalls, g_taskbar.m_nOverlayCalls);
#else
  // No taskbar: the calls do nothing.
  pFrame->SetProgressBarRange(0, 10);
  pFrame->SetProgressBarPosition(5);
  pFrame->SetProgressBarState(TBPF_ERROR);
  CHECK(!pFrame->SetTaskbarOverlayIcon(hIcon, _T("Busy")));
  CHECK(pFrame->_AfxGetTaskbarList3() == NULL);
  pFrame->SendMessage(::RegisterWindowMessage(_T("TaskbarButtonCreated")));
#endif
}

static void TestJumpList() {
  TestLog("jump list...");
#ifndef _WINPORT
  TCHAR szExe[MAX_PATH];
  ::GetModuleFileName(NULL, szExe, MAX_PATH);
  TCHAR szSys[MAX_PATH];
  ::GetSystemDirectory(szSys, MAX_PATH);
  CString strDll = CString(szSys) + _T("\\kernel32.dll");

  // The user removed the program itself from the jump list.
  g_destList.Reset();
  g_destList.m_pRemoved = new CFakeArray;
  {
    typedef HRESULT(WINAPI * PFN)(PCWSTR, IBindCtx*, REFIID, void**);
    PFN pfn = (PFN)(void*)::GetProcAddress(::GetModuleHandle(_T("shell32.dll")),
                                           "SHCreateItemFromParsingName");
    IUnknown* psi = NULL;
    if (pfn != NULL && SUCCEEDED(pfn(CStringW(szExe), NULL, g_iidShellItem, (void**)&psi))) {
      g_destList.m_pRemoved->Add(psi);
      psi->Release();
    }
  }

  BOOL bSeparator;
  {
    CJumpList list;
    CHECK(list.GetMaxSlots() == 0);
    CHECK(list.InitializeList());
    CHECK(g_destList.m_nBegin == 1);
    CHECK(list.GetMaxSlots() == 10);
    CHECK(list.GetRemovedItems() != NULL);
    CHECK(list.GetDestinationList() == &g_destList);
    CHECK(g_destList.m_strAppID == L"ClangRetro.Win7Test");  // the application's

    CHECK(list.AddKnownCategory(KDC_RECENT));
    CHECK(list.AddKnownCategory(KDC_FREQUENT));
    CHECK(list.AddKnownCategory(KDC_RECENT));  // once only
    CHECK(list.AddTask(szExe, _T("/new"), _T("New window"), szExe, 0));
    bSeparator = list.AddTaskSeparator();
    CHECK(list.AddTask(szExe, _T("/about"), _T("About"), NULL, 0));
    CHECK(list.AddDestination(_T("Pinned"), strDll));
    CHECK(list.AddDestination(_T("Pinned"), szExe));  // removed by the user
    CHECK(!list.AddDestination(_T("Pinned"), _T("")));
    CHECK(!list.AddDestination(_T(""), strDll));  // a category needs a name
    CHECK(list.CommitList());
  }
  TestLog("separator: %d", bSeparator);
  CHECK(g_destList.m_nCommit == 1 && g_destList.m_nAbort == 0);
  CHECK(g_destList.m_known.GetSize() == 2 && g_destList.m_known[0] == KDC_RECENT &&
        g_destList.m_known[1] == KDC_FREQUENT);
  CHECK(g_destList.m_catNames.GetSize() == 1 && g_destList.m_catNames[0] == _T("Pinned"));
  if (g_destList.m_cats.GetSize() == 1) {
    // Only kernel32.dll: the program was removed.
    IObjectArray* poa = (IObjectArray*)g_destList.m_cats[0];
    CHECK(CountOf(poa) == (g_destList.m_pRemoved->m_items.GetSize() > 0 ? 1u : 2u));
  }
  UINT nTasks = CountOf(g_destList.m_pTasks);
  CHECK(nTasks == (bSeparator ? 3u : 2u));
  CString strPath, strArgs;
  if (nTasks >= 2) {
    CHECK(GetLink(g_destList.m_pTasks, 0, strPath, strArgs));
    CHECK(strPath.CompareNoCase(szExe) == 0 && strArgs == _T("/new"));
    CHECK(GetLink(g_destList.m_pTasks, nTasks - 1, strPath, strArgs));
    CHECK(strArgs == _T("/about"));
  }
  TestLog("committed: %d known, %d categories, %u tasks", (int)g_destList.m_known.GetSize(),
          (int)g_destList.m_catNames.GetSize(), nTasks);

  // The destructor commits a list that has items (bAutoCommit), under
  // the list's own application ID; ClearAll forgets what was added.
  g_destList.Reset();
  {
    CJumpList list;
    list.SetAppID(_T("ClangRetro.Other"));
    CHECK(list.AddTask(szExe, NULL, _T("Task"), NULL, 0));
    list.ClearAll();
    CHECK(list.AddKnownCategory(KDC_FREQUENT));
  }
  CHECK(g_destList.m_nBegin == 1 && g_destList.m_nCommit == 1);
  CHECK(g_destList.m_strAppID == L"ClangRetro.Other");
  CHECK(g_destList.m_known.GetSize() == 1 && g_destList.m_pTasks == NULL);

  // Without bAutoCommit, a started list is aborted.
  g_destList.Reset();
  {
    CJumpList list(FALSE);
    CHECK(list.InitializeList());
    CHECK(list.AddKnownCategory(KDC_RECENT));
  }
  CHECK(g_destList.m_nBegin == 1 && g_destList.m_nCommit == 0 && g_destList.m_nAbort == 1);
  g_destList.Reset();
  {
    CJumpList list;  // nothing added: nothing to commit
  }
  CHECK(g_destList.m_nBegin == 0 && g_destList.m_nCommit == 0);
  g_destList.m_pRemoved->Release();
  g_destList.m_pRemoved = NULL;
#else
  CJumpList list;
  CHECK(!list.InitializeList());
  CHECK(!list.AddKnownCategory(KDC_RECENT));
  CHECK(!list.AddTask(_T("x"), NULL, _T("x"), NULL, 0));
  CHECK(!list.CommitList());
  CHECK(list.GetMaxSlots() == 0);
#endif
}

// A window that records the gestures and touches that it gets.
class CGestureWnd : public CWnd {
public:
  CGestureWnd() : m_nZoom(0), m_lZoomDelta(0), m_nPan(0), m_nRotate(0), m_dblAngle(0), m_nTap(0), m_nPressTap(0),
                  m_nTouch(0), m_bTake(TRUE) {}
  virtual BOOL OnGestureZoom(CPoint ptCenter, long lDelta) {
    m_nZoom++;
    m_lZoomDelta += lDelta;
    m_ptLast = ptCenter;
    CHECK(GetCurrentGestureInfo() != NULL && GetCurrentGestureInfo()->dwID == GID_ZOOM);
    return m_bTake;
  }
  virtual BOOL OnGesturePan(CPoint ptFrom, CPoint ptTo) {
    m_nPan++;
    m_ptFrom = ptFrom;
    m_ptLast = ptTo;
    return m_bTake;
  }
  virtual BOOL OnGestureRotate(CPoint ptCenter, double dblAngle) {
    m_nRotate++;
    m_dblAngle = dblAngle;
    m_ptLast = ptCenter;
    return m_bTake;
  }
  virtual BOOL OnGestureTwoFingerTap(CPoint ptCenter) {
    m_nTap++;
    m_ptLast = ptCenter;
    return m_bTake;
  }
  virtual BOOL OnGesturePressAndTap(CPoint ptPress, long) {
    m_nPressTap++;
    m_ptLast = ptPress;
    return m_bTake;
  }
  virtual BOOL OnTouchInput(CPoint pt, int nInputNumber, int nInputsCount, PTOUCHINPUT) {
    m_nTouch++;
    m_ptLast = pt;
    CHECK(nInputNumber < nInputsCount);
    return m_bTake;
  }
  /// Counts the gesture and mouse messages, then handles the message.
  virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
      case WM_GESTURE:
        if (wParam == GID_BEGIN) m_nBegin++;
        if (wParam == GID_END) m_nEnd++;
        break;
      case WM_LBUTTONDOWN: m_nLDown++; break;
      case WM_LBUTTONUP: m_nLUp++; break;
      case WM_RBUTTONUP: m_nRUp++; break;
      case WM_MOUSEMOVE:
        if (wParam & MK_LBUTTON) m_nDragMoves++;
        break;
    }
    return CWnd::WindowProc(message, wParam, lParam);
  }
  int m_nBegin = 0, m_nEnd = 0, m_nLDown = 0, m_nLUp = 0, m_nRUp = 0, m_nDragMoves = 0;
  int m_nZoom;
  long m_lZoomDelta;
  int m_nPan, m_nRotate;
  double m_dblAngle;
  int m_nTap, m_nPressTap, m_nTouch;
  BOOL m_bTake;
  CPoint m_ptFrom, m_ptLast;
};

#ifdef _WINPORT
/// Sends a gesture to a window at a point of its client area.
/// @param pWnd the window; dwID the gesture; dwFlags GF_ flags;
/// pt the client point; ullArg the gesture's argument.
static LRESULT SendGesture(CWnd* pWnd, DWORD dwID, DWORD dwFlags, CPoint pt, ULONGLONG ullArg) {
  pWnd->ClientToScreen(&pt);
  GESTUREINFO gi;
  memset(&gi, 0, sizeof(gi));
  gi.cbSize = sizeof(gi);
  gi.dwID = dwID;
  gi.dwFlags = dwFlags;
  gi.ptsLocation.x = (SHORT)pt.x;
  gi.ptsLocation.y = (SHORT)pt.y;
  gi.ullArguments = ullArg;
  return ::WinportSendGesture(pWnd->GetSafeHwnd(), &gi);
}
#endif

static void TestGestures(CWnd* pParent) {
  TestLog("gestures...");
  // The configuration starts as the system's defaults.
  CGestureConfig config;
  CHECK(config.GetCount() == 5);
  CHECK(config.IsZoomEnabled() && config.IsTwoFingerTapEnabled() && config.IsPressAndTapEnabled());
  CHECK(!config.IsRotateEnabled());
  CHECK(config.IsPanAllEnabled() && config.IsPanVerticalEnabled() && config.IsPanWithInertiaEnabled());
  config.EnableRotate();
  CHECK(config.IsRotateEnabled() && config.Get(GID_ROTATE, FALSE) == 0);
  config.EnableZoom(FALSE);
  CHECK(!config.IsZoomEnabled() && config.Get(GID_ZOOM, FALSE) == GC_ZOOM);
  config.EnablePan(FALSE, GC_PAN_WITH_SINGLE_FINGER_VERTICALLY);
  CHECK(!config.IsPanAllEnabled() && !config.IsPanVerticalEnabled() && config.IsPanHorizontalEnabled());
  config.EnablePan(TRUE, GC_PAN_WITH_SINGLE_FINGER_VERTICALLY);
  CHECK(config.IsPanAllEnabled() && config.IsPanVerticalEnabled());
  CHECK(config.Modify(GID_PRESSANDTAP, 0, GC_PRESSANDTAP) && !config.IsPressAndTapEnabled());
  CHECK(!config.Modify(99) && config.Get(99) == 0);

  CGestureWnd wnd;
  CHECK(wnd.CreateEx(0, AfxRegisterWndClass(0), _T("gestures"), WS_CHILD | WS_VISIBLE, CRect(10, 10, 210, 110), pParent,
                     1));
  CHECK(wnd.GetCurrentGestureInfo() == NULL);
#ifdef _WINPORT
  // The window's configuration goes to the system and comes back.
  CHECK(wnd.SetGestureConfig(&config));
  CGestureConfig back;
  CHECK(wnd.GetGestureConfig(&back));
  CHECK(back.IsRotateEnabled() && !back.IsZoomEnabled() && !back.IsPressAndTapEnabled());

  // Zoom is off: the window does not get it.
  SendGesture(&wnd, GID_ZOOM, GF_BEGIN, CPoint(50, 40), 100);
  CHECK(wnd.m_nZoom == 0);
  config.EnableZoom();
  CHECK(wnd.SetGestureConfig(&config));
  // A zoom's delta is from the message before; the first gives 0.
  SendGesture(&wnd, GID_ZOOM, GF_BEGIN, CPoint(50, 40), 100);
  SendGesture(&wnd, GID_ZOOM, 0, CPoint(50, 40), 130);
  SendGesture(&wnd, GID_ZOOM, GF_END, CPoint(50, 40), 120);
  CHECK(wnd.m_nZoom == 3 && wnd.m_lZoomDelta == 20);
  CHECK(wnd.m_ptLast == CPoint(50, 40));
  CHECK(wnd.GetCurrentGestureInfo() == NULL);
  // A pan goes from the last point to this one.
  SendGesture(&wnd, GID_PAN, GF_BEGIN, CPoint(20, 20), 0);
  SendGesture(&wnd, GID_PAN, 0, CPoint(35, 28), 0);
  CHECK(wnd.m_nPan == 2 && wnd.m_ptFrom == CPoint(20, 20) && wnd.m_ptLast == CPoint(35, 28));
  SendGesture(&wnd, GID_PAN, GF_END, CPoint(40, 30), 0);
  CHECK(wnd.m_ptFrom == CPoint(35, 28));
  // A rotate's argument of 32768 is about half a turn from -pi: near 0.
  SendGesture(&wnd, GID_ROTATE, GF_BEGIN | GF_END, CPoint(60, 60), 32768);
  CHECK(wnd.m_nRotate == 1 && wnd.m_dblAngle > -0.01 && wnd.m_dblAngle < 0.01);
  SendGesture(&wnd, GID_TWOFINGERTAP, GF_BEGIN | GF_END, CPoint(70, 30), 10);
  CHECK(wnd.m_nTap == 1 && wnd.m_ptLast == CPoint(70, 30));
  SendGesture(&wnd, GID_PRESSANDTAP, GF_BEGIN | GF_END, CPoint(70, 30), 10);
  CHECK(wnd.m_nPressTap == 0);
  // A gesture that the window does not take goes on to DefWindowProc.
  wnd.m_bTake = FALSE;
  SendGesture(&wnd, GID_TWOFINGERTAP, GF_BEGIN | GF_END, CPoint(70, 30), 10);
  CHECK(wnd.m_nTap == 2);
  wnd.m_bTake = TRUE;

  // Touch goes only to a window that registers for it.
  TOUCHINPUT ti[2];
  memset(ti, 0, sizeof(ti));
  CPoint pt1(30, 30), pt2(80, 50);
  wnd.ClientToScreen(&pt1);
  wnd.ClientToScreen(&pt2);
  ti[0].x = pt1.x * 100, ti[0].y = pt1.y * 100, ti[0].dwFlags = TOUCHEVENTF_DOWN | TOUCHEVENTF_PRIMARY;
  ti[1].x = pt2.x * 100, ti[1].y = pt2.y * 100, ti[1].dwFlags = TOUCHEVENTF_DOWN, ti[1].dwID = 1;
  CHECK(!wnd.IsTouchWindow());
  ::WinportSendTouch(wnd.GetSafeHwnd(), ti, 2);
  CHECK(wnd.m_nTouch == 0);
  CHECK(wnd.RegisterTouchWindow());
  CHECK(wnd.IsTouchWindow());
  ::WinportSendTouch(wnd.GetSafeHwnd(), ti, 2);
  CHECK(wnd.m_nTouch == 2 && wnd.m_ptLast == CPoint(80, 50));
  CHECK(wnd.RegisterTouchWindow(FALSE));
  CHECK(!wnd.IsTouchWindow());
  TestLog("gestures: %d zoom, %d pan, %d touch", wnd.m_nZoom, wnd.m_nPan, wnd.m_nTouch);
#endif
  wnd.DestroyWindow();
}

#ifdef _WINPORT
/// Puts one finger on the screen, moves it or lifts it, at a point of a
/// window's client area.
/// @param pWnd the window; dwID the finger; x and y the client point;
/// dwFlags TOUCHEVENTF_DOWN, TOUCHEVENTF_MOVE or TOUCHEVENTF_UP.
static void Touch(CWnd* pWnd, DWORD dwID, int x, int y, DWORD dwFlags) {
  CPoint pt(x, y);
  pWnd->ClientToScreen(&pt);
  CHECK(::WinportInjectTouch(dwID, pt.x, pt.y, dwFlags));
  TestPump();
}

/// Touches a window as a touch screen does: taps, a long press, a pan, a
/// zoom, a rotation, a two-finger tap, a press and tap, a drag where the
/// pan is off, and the points of a touch window.
/// @param pParent the window that holds the test window.
static void TestTouchInput(CWnd* pParent) {
  TestLog("touch input...");
  CGestureWnd wnd;
  CHECK(wnd.CreateEx(0, AfxRegisterWndClass(0), _T("touch"), WS_CHILD | WS_VISIBLE, CRect(10, 10, 210, 110), pParent, 2));
  wnd.BringWindowToTop();
  TestPump();

  // A tap clicks, inside GID_BEGIN and GID_END.
  Touch(&wnd, 1, 30, 30, TOUCHEVENTF_DOWN);
  Touch(&wnd, 1, 30, 30, TOUCHEVENTF_UP);
  CHECK(wnd.m_nLDown == 1 && wnd.m_nLUp == 1 && wnd.m_nBegin == 1 && wnd.m_nEnd == 1);

  // A long press clicks the right button.
  Touch(&wnd, 1, 40, 40, TOUCHEVENTF_DOWN);
  ::Sleep(1100);
  Touch(&wnd, 1, 40, 40, TOUCHEVENTF_UP);
  CHECK(wnd.m_nRUp == 1 && wnd.m_nLDown == 1);

  // One finger pans.
  Touch(&wnd, 1, 30, 30, TOUCHEVENTF_DOWN);
  Touch(&wnd, 1, 40, 30, TOUCHEVENTF_MOVE);
  Touch(&wnd, 1, 60, 35, TOUCHEVENTF_MOVE);
  Touch(&wnd, 1, 60, 35, TOUCHEVENTF_UP);
  TestLog("pan: %d messages, last %d,%d", wnd.m_nPan, wnd.m_ptLast.x, wnd.m_ptLast.y);
  CHECK(wnd.m_nPan >= 2 && wnd.m_ptLast == CPoint(60, 35) && wnd.m_nLDown == 1);

  // Two fingers that move apart zoom: 50 pixels apart, then 80, then 100.
  Touch(&wnd, 1, 50, 50, TOUCHEVENTF_DOWN);
  Touch(&wnd, 2, 100, 50, TOUCHEVENTF_DOWN);
  Touch(&wnd, 2, 130, 50, TOUCHEVENTF_MOVE);
  Touch(&wnd, 2, 150, 50, TOUCHEVENTF_MOVE);
  Touch(&wnd, 2, 150, 50, TOUCHEVENTF_UP);
  Touch(&wnd, 1, 50, 50, TOUCHEVENTF_UP);
  TestLog("zoom: %d messages, delta %ld", wnd.m_nZoom, wnd.m_lZoomDelta);
  CHECK(wnd.m_nZoom >= 2 && wnd.m_lZoomDelta == 20 && wnd.m_ptLast == CPoint(100, 50));

  // Two fingers that turn rotate, when the window takes rotation.
  CGestureConfig config;
  config.EnableRotate();
  CHECK(wnd.SetGestureConfig(&config));
  Touch(&wnd, 1, 100, 60, TOUCHEVENTF_DOWN);
  Touch(&wnd, 2, 140, 60, TOUCHEVENTF_DOWN);
  Touch(&wnd, 2, 137, 75, TOUCHEVENTF_MOVE);
  Touch(&wnd, 2, 137, 75, TOUCHEVENTF_UP);
  Touch(&wnd, 1, 100, 60, TOUCHEVENTF_UP);
  TestLog("rotate: %d messages, angle %.3f", wnd.m_nRotate, wnd.m_dblAngle);
  CHECK(wnd.m_nRotate >= 1 && fabs(wnd.m_dblAngle) > 0.2 && fabs(wnd.m_dblAngle) < 0.6);

  // Two fingers down and up at once tap.
  Touch(&wnd, 1, 60, 40, TOUCHEVENTF_DOWN);
  Touch(&wnd, 2, 100, 40, TOUCHEVENTF_DOWN);
  Touch(&wnd, 1, 60, 40, TOUCHEVENTF_UP);
  Touch(&wnd, 2, 100, 40, TOUCHEVENTF_UP);
  CHECK(wnd.m_nTap == 1 && wnd.m_ptLast == CPoint(80, 40));

  // One finger holds while another taps.
  Touch(&wnd, 1, 60, 40, TOUCHEVENTF_DOWN);
  ::Sleep(250);
  Touch(&wnd, 2, 90, 40, TOUCHEVENTF_DOWN);
  Touch(&wnd, 2, 90, 40, TOUCHEVENTF_UP);
  Touch(&wnd, 1, 60, 40, TOUCHEVENTF_UP);
  CHECK(wnd.m_nPressTap == 1 && wnd.m_ptLast == CPoint(60, 40) && wnd.m_nTap == 1);
  CHECK(wnd.m_nBegin == wnd.m_nEnd && wnd.m_nLDown == 1);

  // Without the pan, one finger drags the mouse.
  config.EnablePan(FALSE);
  CHECK(wnd.SetGestureConfig(&config));
  int nPan = wnd.m_nPan;
  Touch(&wnd, 1, 20, 20, TOUCHEVENTF_DOWN);
  Touch(&wnd, 1, 40, 20, TOUCHEVENTF_MOVE);
  Touch(&wnd, 1, 50, 25, TOUCHEVENTF_MOVE);
  Touch(&wnd, 1, 50, 25, TOUCHEVENTF_UP);
  CHECK(wnd.m_nPan == nPan && wnd.m_nLDown == 2 && wnd.m_nLUp == 2 && wnd.m_nDragMoves >= 2);

  // A touch window gets each point as WM_TOUCH, and no gestures.
  CHECK(wnd.RegisterTouchWindow());
  int nBegin = wnd.m_nBegin;
  Touch(&wnd, 1, 30, 30, TOUCHEVENTF_DOWN);
  Touch(&wnd, 1, 35, 32, TOUCHEVENTF_MOVE);
  Touch(&wnd, 1, 35, 32, TOUCHEVENTF_UP);
  CHECK(wnd.m_nTouch == 3 && wnd.m_ptLast == CPoint(35, 32) && wnd.m_nBegin == nBegin);

  // A finger that is not down moves nothing.
  CHECK(!::WinportInjectTouch(9, 0, 0, TOUCHEVENTF_MOVE));
  wnd.DestroyWindow();
}
#endif

class CWin7App : public CWinApp {
public:
  CWin7App() { SetAppID(_T("ClangRetro.Win7Test")); }
  virtual BOOL InitInstance() {
    TestOpenLog(_T("win7test.log"));
#ifndef _WINPORT
    ::CoInitialize(NULL);
    DWORD dwTaskbar = 0, dwDestList = 0;
    CHECK(SUCCEEDED(::CoRegisterClassObject(g_clsidTaskbarList, &g_taskbarFactory,
                                            CLSCTX_INPROC_SERVER, REGCLS_MULTIPLEUSE,
                                            &dwTaskbar)));
    CHECK(SUCCEEDED(::CoRegisterClassObject(g_clsidDestinationList, &g_destListFactory,
                                            CLSCTX_INPROC_SERVER, REGCLS_MULTIPLEUSE,
                                            &dwDestList)));
#endif
    TestApp(this);

    CTestFrame* pFrame = new CTestFrame;
    if (!pFrame->Create(NULL, _T("win7test"), WS_OVERLAPPEDWINDOW, CRect(0, 0, 300, 200))) {
      TestLog("Create failed");
      g_nFailures++;
      return FALSE;
    }
    m_pMainWnd = pFrame;
    pFrame->ShowWindow(SW_SHOW);
    // After the main window, taskbar interaction stays as it is.
    CHECK(!EnableTaskbarInteraction(FALSE));
    CHECK(m_bTaskbarInteractionEnabled);

    TestButton(pFrame);
    TestJumpList();
    TestGestures(pFrame);
#ifdef _WINPORT
    TestTouchInput(pFrame);
#endif
    // The recent files go to the shell's list too (no crash).
    CRecentFileList mru(0, _T("Recent"), _T("File%d"), 4);
    TCHAR szExe[MAX_PATH];
    ::GetModuleFileName(NULL, szExe, MAX_PATH);
    mru.Add(szExe, m_pszAppID);
    CHECK(mru[0].CompareNoCase(szExe) == 0);

    pFrame->DestroyWindow();
    m_pMainWnd = NULL;
#ifndef _WINPORT
    CHECK(g_taskbar.m_nRef == 1);  // the frame let go of the list
    ::CoRevokeClassObject(dwTaskbar);
    ::CoRevokeClassObject(dwDestList);
    ::CoUninitialize();
#endif
    return FALSE;
  }
  virtual int ExitInstance() {
    CWinApp::ExitInstance();
    return TestFinish();
  }
};

CWin7App theApp;
