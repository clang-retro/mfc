// afximpl.h - private state shared by the library sources.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#pragma once
#include "stdafx.h"

/// Changes a pixel of a 32-bit DIB between its form in memory and the
/// number 0xAARRGGBB. A DIB keeps the bytes blue, green, red and alpha
/// on all processors. The change is its own inverse.
/// @param px The pixel read from the DIB, or the number to write there.
/// @return The other form.
inline DWORD _AfxDibPixel(DWORD px) { return _AfxLeOrder(px); }
/// The color of a pixel in the memory of a 32-bit DIB.
inline COLORREF _AfxDibToRGB(DWORD px) {
  px = _AfxDibPixel(px);
  return RGB((px >> 16) & 0xFF, (px >> 8) & 0xFF, px & 0xFF);
}
/// The pixel to write to the memory of a 32-bit DIB for a color.
inline DWORD _AfxRGBToDib(COLORREF clr) {
  return _AfxDibPixel(((DWORD)GetRValue(clr) << 16) | ((DWORD)GetGValue(clr) << 8) | GetBValue(clr));
}

// Bars made on a container's window while an object is active in place
// there belong to the frame given (bars.cpp).
void AFXAPI _AfxRegisterInPlaceDockSite(CFrameWnd* pFrame, BOOL bAdd);

// Shared in-place menus (oleipcli.cpp): copies the groups of hMenuSource,
// split by separators, into hMenuShared (nFirstGroup 0 for a container's
// groups 0, 2 and 4; 1 for an object's 1, 3 and 5), and takes them out.
// nLastGroup (nFirstGroup + 4 when -1) is the last group filled: past it,
// with bStop the merge stops, and otherwise the rest goes into it. The
// result is the position in hMenuSource where the merge stopped.
int AFXAPI _AfxMergeMenus(HMENU hMenuShared, HMENU hMenuSource, LONG* lpMenuWidths,
                          int nFirstGroup, int nLastGroup = -1, BOOL bStop = FALSE);
void AFXAPI _AfxUnmergeMenus(HMENU hMenuShared, HMENU hMenuSource);

/// Gives nNumber * nNumerator / nDenominator, rounded, in 32 bits, or -1
/// when nDenominator is 0. The 16-bit MulDiv takes ints, which do not
/// hold a size in HIMETRIC units.
inline long _AfxMulDiv(long nNumber, long nNumerator, long nDenominator) {
#ifdef _AFX_WIN16
  if (nDenominator == 0) return -1;
  long long n = (long long)nNumber * nNumerator;
  long long h = nDenominator / 2;
  if ((n < 0) != (nDenominator < 0)) h = -h;
  return (long)((n + h) / nDenominator);
#else
  return ::MulDiv(nNumber, nNumerator, nDenominator);
#endif
}

#ifdef _AFX_WIN16
// Loads an object from a stream (OleLoadFromStream). The stock font and
// picture come from the library: 16-bit OLE 2 has no class for them
// (win16olepro.cpp).
HRESULT AFXAPI _AfxW16LoadFromStream(LPSTREAM pStm, REFIID iid, LPVOID FAR* ppv);
// Registers the toolbar and status bar classes of 16-bit Windows (win16bar.cpp).
BOOL AFXAPI _AfxW16RegisterBarClasses();
// Registers the progress bar, trackbar, up-down and tab control classes of
// 16-bit Windows (win16ctl.cpp) for the AFX_WNDCOMMCTL_ flags in fReg.
// Gives the flags of the classes that are there.
LONG AFXAPI _AfxW16RegisterCtlClasses(LONG fReg);
// Registers the header control and list view classes of 16-bit Windows
// (win16lv.cpp). Gives TRUE when both classes are there.
BOOL AFXAPI _AfxW16RegisterListClasses();
// Registers the tree view class of 16-bit Windows (win16tv.cpp). Gives
// TRUE when the class is there.
BOOL AFXAPI _AfxW16RegisterTreeClass();
// Registers the tooltip class of 16-bit Windows (win16tt.cpp). Gives TRUE
// when the class is there.
BOOL AFXAPI _AfxW16RegisterTipClass();
// Registers the hot key, IP address, pager and link classes of 16-bit
// Windows (win16misc.cpp) for the AFX_WNDCOMMCTL_ flags in fReg. Gives
// the flags of the classes that are there.
LONG AFXAPI _AfxW16RegisterMiscClasses(LONG fReg);
// Registers the extended combo box class of 16-bit Windows
// (win16cbex.cpp). Gives TRUE when the class is there.
BOOL AFXAPI _AfxW16RegisterComboExClass();
// Registers the month calendar class and the date and time picker class
// of 16-bit Windows (win16date.cpp). Gives TRUE when both are there.
BOOL AFXAPI _AfxW16RegisterDateClasses();
// Registers the rebar class of 16-bit Windows (win16rebar.cpp). Gives
// TRUE when the class is there.
BOOL AFXAPI _AfxW16RegisterReBarClass();
// Registers the animation class of 16-bit Windows (win16anim.cpp). Gives
// TRUE when the class is there.
BOOL AFXAPI _AfxW16RegisterAnimateClass();
#endif

// Idle updates for in-place frames, which are not under the main window
// (thread.cpp calls it when set).
extern void(AFXAPI* _afxpfnInPlaceIdle)();
// What CWnd calls once ActiveX control containment is on (occmgr.cpp).
struct _AFX_OCC_HOOKS {
  // A dialog template's OLE controls come out before it is created...
  const DLGTEMPLATE* (AFXAPI* pfnPreCreateDialog)(CWnd* pWnd, const DLGTEMPLATE* pTemplate,
                                                  HINSTANCE hInst);
  void(AFXAPI* pfnPostCreateDialog)(CWnd* pWnd);
  // ...and are made on WM_INITDIALOG.
  void(AFXAPI* pfnInitDialog)(CWnd* pWnd);
  void(AFXAPI* pfnDestroy)(CWnd* pWnd);    // WM_DESTROY: the hosted controls close
  void(AFXAPI* pfnNcDestroy)(CWnd* pWnd);  // the container goes
  BOOL(AFXAPI* pfnDestroyControl)(CWnd* pWnd);  // DestroyWindow on a control's window
  BOOL(AFXAPI* pfnDDXControl)(CWnd* pDlgWnd, int nIDC, CWnd& rControl);
  // Windowless controls in the window: whether there are any, a message
  // for one of them, and drawing them over what the window painted.
  BOOL(AFXAPI* pfnHasWindowless)(CWnd* pWnd);
  BOOL(AFXAPI* pfnWindowlessMessage)(CWnd* pWnd, UINT message, WPARAM wParam, LPARAM lParam,
                                     LRESULT* plResult);
  void(AFXAPI* pfnPaintWindowless)(CWnd* pWnd, HRGN hRgnUpdate);
  // The drop target of the windowless control at a point (AddRef'd), or
  // NULL.
  LPDROPTARGET(AFXAPI* pfnWindowlessDropTarget)(CWnd* pWnd, CPoint point);
};
extern const _AFX_OCC_HOOKS* _afxOccHooks;
// A window's Direct2D painting (d2d.cpp), set once a window turns it on:
// WM_PAINT, WM_SIZE and WM_DESTROY for a window with a render target
// (TRUE when handled), the target deleted with the window, and the
// factories let go at the end.
struct _AFX_D2D_HOOKS {
  BOOL(AFXAPI* pfnWndMsg)(CWnd* pWnd, UINT message, WPARAM wParam, LPARAM lParam, LRESULT* plResult);
  void(AFXAPI* pfnWndDelete)(CWnd* pWnd);
  void(AFXAPI* pfnTerm)();
};
extern const _AFX_D2D_HOOKS* _afxD2DHooks;
// What a control site calls once a control is data bound (occdb.cpp):
// a control's bound property changed, a site goes, and a data source
// control's cursor changed.
class COleControlSite;
class COleObjectFactory;
struct _AFX_OCC_BIND_HOOKS {
  void(AFXAPI* pfnChanged)(COleControlSite* pSite, DISPID dispid);
  void(AFXAPI* pfnRelease)(COleControlSite* pSite);
  // A data source control's site was told of a change to its cursor.
  HRESULT(AFXAPI* pfnDBEvent)(COleControlSite* pSite, int nState, DWORD dwEventWhat,
                              ULONG cReasons, struct tagDBNOTIFYREASON* rgReasons);
};
// Fires a data source control's notification (ON_DSCNOTIFY) on its
// container: S_FALSE when a handler refuses it.
HRESULT AFXAPI _AfxFireDSCNotify(COleControlSite* pSite, DSCSTATE nState, DSCREASON nReason);
extern const _AFX_OCC_BIND_HOOKS* _afxOccBindHooks;

// Empties the type library caches (oleconn.cpp), before OLE goes.
void AFXAPI _AfxReleaseTypeLibCaches();

// Maps a Windows handle to the C++ object that wraps it. Each thread has
// one map per handle kind. Objects the program creates go in the
// permanent map; objects made up on the fly by FromHandle go in the
// temporary map and are deleted when the thread is idle.
class CHandleMap {
public:
  CHandleMap(CRuntimeClass* pClass, size_t nOffset, int nHandles = 1);
  ~CHandleMap() { DeleteTemp(); }

  CObject* FromHandle(HANDLE h);  // makes a temporary object if needed
  CObject* LookupPermanent(HANDLE h);
  CObject* LookupTemporary(HANDLE h);
  void SetPermanent(HANDLE h, CObject* pObject);
  void RemoveHandle(HANDLE h);
  void DeleteTemp();

#ifdef _AFX_WIN16
  // A 16-bit handle is a near pointer: one word.
  typedef WORD HandleKey;
  CMapWordToPtr m_permanentMap;
  CMapWordToPtr m_temporaryMap;
  // Gives the key of a handle in the maps.
  static HandleKey Key(HANDLE h) { return (WORD)(UINT)h; }
#else
  typedef void* HandleKey;
  CMapPtrToPtr m_permanentMap;
  CMapPtrToPtr m_temporaryMap;
  // Gives the key of a handle in the maps.
  static HandleKey Key(HANDLE h) { return (void*)h; }
#endif
  CRuntimeClass* m_pClass;
  size_t m_nOffset;  // offset of the first handle in the object
  int m_nHandles;    // CDC holds two handles
};

// A thread's handle maps (CWnd::FromHandle and the like). Each module
// state has its own, so that a program and a regular DLL each find their
// own object for a window both have one for (an ActiveX control's window
// and the container's CWnd for it).
struct _AFX_HANDLE_MAPS {
  CHandleMap* m_pmapHWND;
  CHandleMap* m_pmapHMENU;
  CHandleMap* m_pmapHDC;
  CHandleMap* m_pmapHGDIOBJ;
  CHandleMap* m_pmapHIMAGELIST;  // made by afxcmn's CImageList
};
struct _AFX_DLL_MAPS : _AFX_HANDLE_MAPS {  // those of a regular DLL (_AFXDLL)
  AFX_MODULE_STATE* m_pModuleState;
  _AFX_DLL_MAPS* m_pNext;
};

struct AFX_THREAD_STATE {
  AFX_MODULE_STATE* m_pModuleState;  // set by AFX_MANAGE_STATE; NULL: the program's
  CWinThread* m_pCurrentWinThread;
  CWnd* m_pWndInit;          // window being created (see AfxHookWindowCreate)
  CWnd* m_pAlternateWndInit;
  HHOOK m_hHookOldCbtFilter;
  HHOOK m_hHookOldMsgFilter;
  MSG m_lastSentMsg;         // for CWnd::Default
  MSG m_msgCur;              // for threads without a CWinThread
  HWND m_hTrackingWindow;
  HMENU m_hTrackingMenu;
  TCHAR m_szTempClassName[96];
  BOOL m_bInMsgFilter;
  int m_nTempMapLock;
  _AFX_HANDLE_MAPS m_maps;      // the program's
  _AFX_DLL_MAPS* m_pDllMaps;    // regular DLLs'
  CView* m_pRoutingView;
  CFrameWnd* m_pRoutingFrame;
  CPoint m_ptCursorLast;
  UINT m_nMsgLast;
  int m_nDisablePumpCount;
  HWND m_hLockoutNotifyWindow;  // set during UpdateData
  void* m_pSockState;            // made by afxsock's sockets
  void (*m_pfnSockTerm)(void*);  // frees m_pSockState
};

AFX_THREAD_STATE* AFXAPI AfxGetThreadState();
void AFXAPI AfxTermThreadState();
// The current module's handle maps on this thread.
_AFX_HANDLE_MAPS* AFXAPI _AfxGetHandleMaps();
// Frees a regular DLL's handle maps on this thread as the DLL unloads.
void AFXAPI _AfxTermModuleMaps(AFX_MODULE_STATE* pModuleState);

// The state of one module. With the static library there is one, in
// each module that links it. With mfc.dll the program and its extension
// DLLs share one, and each regular DLL has its own (dllmodul.cpp), which
// AFX_MANAGE_STATE makes the current one while the DLL's code runs.
struct AFX_MODULE_STATE {
  CWinApp* m_pCurrentWinApp;
  HINSTANCE m_hCurrentInstanceHandle;
  HINSTANCE m_hCurrentResourceHandle;
  LPCTSTR m_lpszCurrentAppName;
  LONG m_fRegisteredClasses;
  CStringArray* m_pstrUnregisterList;  // the window classes a DLL takes away when it unloads
  BOOL m_bInitialized;
  BOOL m_bDLL;  // the library is in a DLL (DllMain ran)
  CDynLinkLibrary* m_pFirstDLL;  // the extension DLLs, searched for resources
  COleObjectFactory* m_pFirstFactory;  // the module's OLE class factories
  WNDPROC m_pfnAfxWndProc;             // a regular DLL's: AfxWndProc in its state
  LONG m_nObjectCount;                 // AfxOleLockApp's count
};

// Takes the classes in [pStart, pEnd), the image of a module being
// unloaded, out of the list CRuntimeClass::FromName searches.
void AFXAPI _AfxRemoveClasses(const BYTE* pStart, const BYTE* pEnd);
AFX_MODULE_STATE* AFXAPI AfxGetModuleState();

CHandleMap* AFXAPI afxMapHWND(BOOL bCreate = FALSE);
CHandleMap* AFXAPI afxMapHMENU(BOOL bCreate = FALSE);
CHandleMap* AFXAPI afxMapHDC(BOOL bCreate = FALSE);
CHandleMap* AFXAPI afxMapHGDIOBJ(BOOL bCreate = FALSE);

// Window class names registered by AfxDeferRegisterClass.
extern const TCHAR _afxWnd[];
extern const TCHAR _afxWndControlBar[];
extern const TCHAR _afxWndMDIFrame[];
extern const TCHAR _afxWndFrameOrView[];

// Sets the "routing" frame and view while a command is routed, so that
// GetRoutingFrame works (used by CDocument::OnCmdMsg and the like).
struct CPushRoutingFrame {
  CFrameWnd* pOldRoutingFrame;
  AFX_THREAD_STATE* pThreadState;
  explicit CPushRoutingFrame(CFrameWnd* pNewFrame) {
    pThreadState = AfxGetThreadState();
    pOldRoutingFrame = pThreadState->m_pRoutingFrame;
    pThreadState->m_pRoutingFrame = pNewFrame;
  }
  ~CPushRoutingFrame() { pThreadState->m_pRoutingFrame = pOldRoutingFrame; }
};
struct CPushRoutingView {
  CView* pOldRoutingView;
  AFX_THREAD_STATE* pThreadState;
  explicit CPushRoutingView(CView* pNewView) {
    pThreadState = AfxGetThreadState();
    pOldRoutingView = pThreadState->m_pRoutingView;
    pThreadState->m_pRoutingView = pNewView;
  }
  ~CPushRoutingView() { pThreadState->m_pRoutingView = pOldRoutingView; }
};

// A dialog template's string (16-bit units, whatever the size of wchar_t).
CStringW AFXAPI _AfxTemplateString(const WORD* p);

// The current message for this thread (CWinThread::m_msgCur if there is one).
MSG* AFXAPI _AfxGetCurrentMsg();

// The window a message box or modal dialog should be owned by; disables
// the top-level window in *pWndTop if asked.
HWND AFXAPI _AfxGetSafeOwner(HWND hParent, HWND* pWndTop);

// Helpers shared between sources
BOOL AFXAPI _AfxIsComboBoxControl(HWND hWnd, UINT nStyle);
BOOL AFXAPI _AfxCheckCenterDialog(LPCTSTR lpszResource);
void AFXAPI _AfxAppendFilterSuffix(CString& filter, OPENFILENAME& ofn, CDocTemplate* pTemplate,
                                   CString* pstrDefaultExt);
BOOL AFXAPI _AfxDeleteMenuItems(HMENU hMenu);
HWND AFXAPI _AfxChildWindowFromPoint(HWND hWnd, POINT pt);
LPCTSTR AFXAPI _AfxLoadDefaultString(UINT nID);  // built-in text for AFX_IDS_ ids
BOOL AFXAPI AfxLoadString(UINT nIDS, CString& rString);  // with that fallback
BOOL AFXAPI _AfxIsSplitterWnd(CWnd* pWnd);  // defined with CSplitterWnd
// The window that a bar's commands go to: its frame, the main one for MDI.
CWnd* AFXAPI _AfxBarCommandWnd(CWnd* pBar);

// The registry key of a part of the saved state.
// lpszProfileName: the key to use, or NULL for the application's
// settings path; lpszSubKey: the part's subkey under it.
CString AFXAPI _AfxStatePath(LPCTSTR lpszProfileName, LPCTSTR lpszSubKey);
// Puts the control of a toolbar button in the button's place (hidden
// when the bar is vertical). cyExtra adds to its height (a drop list).
class CMFCToolBarButton;
void AFXAPI _AfxPlaceToolBarCtrl(CMFCToolBarButton* pButton, CWnd* pCtrl, int cyExtra, BOOL bCenterVert);

class CDialogBar;

// Builds a dialog template in memory, for the framework's own dialogs
// when the program's resources do not have them (programs that do not
// include afxres.rc or afxprint.rc). Units are dialog units.
class CAfxDlgTemplate {
public:
  CAfxDlgTemplate(DWORD dwStyle, int cx, int cy, LPCWSTR lpszCaption = L"",
                  LPCWSTR lpszFont = L"MS Shell Dlg", WORD wPointSize = 8);
  // nClass is a predefined class atom: 0x80 button, 0x81 edit, 0x82 static.
  void AddItem(WORD nClass, DWORD dwStyle, int x, int y, int cx, int cy, WORD nID,
               LPCWSTR lpszText);
  LPCDLGTEMPLATE GetTemplate() const { return (LPCDLGTEMPLATE)m_data.GetData(); }
  // The size of the template in bytes.
  INT_PTR GetSize() const { return m_data.GetSize(); }

private:
  void Align(int n);
  void AddWord(WORD w);
  void AddString(LPCWSTR lpsz);
  CByteArray m_data;
};

// Creates a dialog bar from an in-memory template.
BOOL AFXAPI _AfxCreateDialogBarIndirect(CDialogBar* pBar, CWnd* pParentWnd,
                                        LPCDLGTEMPLATE lpTemplate, UINT nStyle, UINT nID);

// strftime with the codes MFC programs use (time.cpp).
struct tm;
CString AFXAPI _AfxFormatTm(LPCTSTR pszFormat, const struct tm& t);

// The Windows 7 taskbar (taskbar.cpp): the message the taskbar sends a
// top-level window when it makes the window's button, and letting it
// reach an elevated process's frame.
UINT AFXAPI _AfxTaskbarButtonCreatedMessage();
void AFXAPI _AfxAllowTaskbarMessages(HWND hWnd);

// User tools (fpusertools.cpp): a frame's commands of the tools, and the
// menu item that a menu shows the tools in place of.
BOOL AFXAPI _AfxUserToolsCmdMsg(CCmdTarget* pTarget, UINT nID, int nCode, void* pExtra,
                                AFX_CMDHANDLERINFO* pHandlerInfo);
void AFXAPI _AfxExpandUserToolsMenu(CMenu* pMenu);
// Copies a built template into buffer and prepares pDlg to show it with
// DoModal.
BOOL AFXAPI _AfxInitModalTemplate(CDialog* pDlg, const CAfxDlgTemplate& dt, CByteArray& buffer, CWnd* pParent);

#ifndef _AFX_WIN16
// A window's gesture state (gesture.cpp).
void AFXAPI _AfxDeleteGestureState(struct _AFX_GESTURE_STATE* pState);
#endif

// Rebar bands, for CReBar and CMFCReBar (rebar.cpp).
BOOL AFXAPI _AfxReBarInsertBand(CWnd* pReBar, CWnd* pBar, REBARBANDINFO* pRBBI, CSize size);
void AFXAPI _AfxReBarBandInfo(REBARBANDINFO* pRBBI, LPCTSTR pszText, CBitmap* pbmp, DWORD dwStyle);
CSize AFXAPI _AfxReBarFixedSize(CWnd* pReBar, const CRect& rectBorders, BOOL bStretch, BOOL bHorz);
