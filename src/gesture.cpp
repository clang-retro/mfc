// gesture.cpp - gestures and touch input (MFC 10): CGestureConfig, and
// CWnd's gesture configuration and WM_GESTURE and WM_TOUCH handlers.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"

#ifndef _AFX_WIN16

// ---------------------------------------------------------------------
// The user32 functions, which Windows has from Windows 7. On Windows they
// come from user32.dll's exports, so that the program still starts on an
// older system; the portable layer has them itself.

namespace {

struct _AFX_USER32_GESTURE {
  BOOL(WINAPI* pfnSetGestureConfig)(HWND, DWORD, UINT, PGESTURECONFIG, UINT);
  BOOL(WINAPI* pfnGetGestureConfig)(HWND, DWORD, DWORD, PUINT, PGESTURECONFIG, UINT);
  BOOL(WINAPI* pfnGetGestureInfo)(HGESTUREINFO, PGESTUREINFO);
  BOOL(WINAPI* pfnCloseGestureInfoHandle)(HGESTUREINFO);
  BOOL(WINAPI* pfnRegisterTouchWindow)(HWND, ULONG);
  BOOL(WINAPI* pfnUnregisterTouchWindow)(HWND);
  BOOL(WINAPI* pfnIsTouchWindow)(HWND, PULONG);
  BOOL(WINAPI* pfnGetTouchInputInfo)(HTOUCHINPUT, UINT, PTOUCHINPUT, int);
  BOOL(WINAPI* pfnCloseTouchInputHandle)(HTOUCHINPUT);
};

/// The functions, found on first use. A missing one is NULL.
const _AFX_USER32_GESTURE& _AfxGestureFunctions() {
  static _AFX_USER32_GESTURE s_fns;
  static BOOL s_bLoaded = FALSE;
  if (s_bLoaded) return s_fns;
#ifdef _WINPORT
  s_fns.pfnSetGestureConfig = ::SetGestureConfig;
  s_fns.pfnGetGestureConfig = ::GetGestureConfig;
  s_fns.pfnGetGestureInfo = ::GetGestureInfo;
  s_fns.pfnCloseGestureInfoHandle = ::CloseGestureInfoHandle;
  s_fns.pfnRegisterTouchWindow = ::RegisterTouchWindow;
  s_fns.pfnUnregisterTouchWindow = ::UnregisterTouchWindow;
  s_fns.pfnIsTouchWindow = ::IsTouchWindow;
  s_fns.pfnGetTouchInputInfo = ::GetTouchInputInfo;
  s_fns.pfnCloseTouchInputHandle = ::CloseTouchInputHandle;
#else
  HMODULE hUser = ::GetModuleHandle(_T("user32.dll"));
#define _AFX_LOAD(name) *(FARPROC*)&s_fns.pfn##name = hUser != NULL ? ::GetProcAddress(hUser, #name) : NULL
  _AFX_LOAD(SetGestureConfig);
  _AFX_LOAD(GetGestureConfig);
  _AFX_LOAD(GetGestureInfo);
  _AFX_LOAD(CloseGestureInfoHandle);
  _AFX_LOAD(RegisterTouchWindow);
  _AFX_LOAD(UnregisterTouchWindow);
  _AFX_LOAD(IsTouchWindow);
  _AFX_LOAD(GetTouchInputInfo);
  _AFX_LOAD(CloseTouchInputHandle);
#undef _AFX_LOAD
#endif
  s_bLoaded = TRUE;
  return s_fns;
}

}  // namespace

// What a window keeps of the gesture that runs: the current message's
// information and the point and argument of the one before it.
struct _AFX_GESTURE_STATE {
  GESTUREINFO info;
  BOOL bInGesture;
  CPoint ptLast;
  ULONGLONG ullLastArgument;
};

void AFXAPI _AfxDeleteGestureState(_AFX_GESTURE_STATE* pState) { delete pState; }

// ---------------------------------------------------------------------
// CGestureConfig

IMPLEMENT_DYNAMIC(CGestureConfig, CObject)

CGestureConfig::CGestureConfig() {
  // One entry for each gesture, with Windows' defaults.
  m_nConfigs = GID_PRESSANDTAP - GID_ZOOM + 1;
  m_pConfigs = new GESTURECONFIG[m_nConfigs];
  for (int i = 0; i < m_nConfigs; i++) {
    m_pConfigs[i].dwID = GID_ZOOM + i;
    m_pConfigs[i].dwWant = GC_ALLGESTURES;
    m_pConfigs[i].dwBlock = 0;
  }
  GESTURECONFIG* pPan = _Find(GID_PAN);
  pPan->dwWant = GC_PAN | GC_PAN_WITH_SINGLE_FINGER_VERTICALLY | GC_PAN_WITH_SINGLE_FINGER_HORIZONTALLY |
                 GC_PAN_WITH_GUTTER | GC_PAN_WITH_INERTIA;
  GESTURECONFIG* pRotate = _Find(GID_ROTATE);
  pRotate->dwWant = 0;
  pRotate->dwBlock = GC_ROTATE;
}

CGestureConfig::~CGestureConfig() { delete[] m_pConfigs; }

GESTURECONFIG* CGestureConfig::_Find(DWORD dwID) const {
  for (int i = 0; i < m_nConfigs; i++)
    if (m_pConfigs[i].dwID == dwID) return &m_pConfigs[i];
  return NULL;
}

BOOL CGestureConfig::Modify(DWORD dwID, DWORD dwWant, DWORD dwBlock) {
  GESTURECONFIG* p = _Find(dwID);
  if (p == NULL) return FALSE;
  p->dwWant = dwWant;
  p->dwBlock = dwBlock;
  return TRUE;
}

DWORD CGestureConfig::Get(DWORD dwID, BOOL bWant) const {
  GESTURECONFIG* p = _Find(dwID);
  return p == NULL ? 0 : (bWant ? p->dwWant : p->dwBlock);
}

void CGestureConfig::_Enable(DWORD dwID, DWORD dwFlag, BOOL bEnable) {
  GESTURECONFIG* p = _Find(dwID);
  if (p == NULL) return;
  if (bEnable) {
    p->dwWant |= dwFlag;
    p->dwBlock &= ~dwFlag;
  } else {
    p->dwWant &= ~dwFlag;
    p->dwBlock |= dwFlag;
  }
}

void CGestureConfig::EnablePan(BOOL bEnable, DWORD dwFlags) { _Enable(GID_PAN, GC_PAN | dwFlags, bEnable); }

// ---------------------------------------------------------------------
// CWnd

BOOL CWnd::SetGestureConfig(CGestureConfig* pConfig) {
  const _AFX_USER32_GESTURE& fns = _AfxGestureFunctions();
  if (pConfig == NULL || m_hWnd == NULL || fns.pfnSetGestureConfig == NULL) return FALSE;
  return fns.pfnSetGestureConfig(m_hWnd, 0, (UINT)pConfig->GetCount(), pConfig->GetConfigs(), sizeof(GESTURECONFIG));
}

BOOL CWnd::GetGestureConfig(CGestureConfig* pConfig) {
  const _AFX_USER32_GESTURE& fns = _AfxGestureFunctions();
  if (pConfig == NULL || m_hWnd == NULL || fns.pfnGetGestureConfig == NULL) return FALSE;
  UINT nCount = (UINT)pConfig->GetCount();
  return fns.pfnGetGestureConfig(m_hWnd, 0, 0, &nCount, pConfig->GetConfigs(), sizeof(GESTURECONFIG));
}

const GESTUREINFO* CWnd::GetCurrentGestureInfo() const {
  return m_pGestureState != NULL && m_pGestureState->bInGesture ? &m_pGestureState->info : NULL;
}

BOOL CWnd::RegisterTouchWindow(BOOL bRegister, ULONG ulFlags) {
  const _AFX_USER32_GESTURE& fns = _AfxGestureFunctions();
  if (m_hWnd == NULL) return FALSE;
  if (bRegister) return fns.pfnRegisterTouchWindow != NULL && fns.pfnRegisterTouchWindow(m_hWnd, ulFlags);
  return fns.pfnUnregisterTouchWindow != NULL && fns.pfnUnregisterTouchWindow(m_hWnd);
}

BOOL CWnd::IsTouchWindow() const {
  const _AFX_USER32_GESTURE& fns = _AfxGestureFunctions();
  return m_hWnd != NULL && fns.pfnIsTouchWindow != NULL && fns.pfnIsTouchWindow(m_hWnd, NULL);
}

BOOL CWnd::OnGestureZoom(CPoint, long) { return FALSE; }
BOOL CWnd::OnGesturePan(CPoint, CPoint) { return FALSE; }
BOOL CWnd::OnGestureRotate(CPoint, double) { return FALSE; }
BOOL CWnd::OnGestureTwoFingerTap(CPoint) { return FALSE; }
BOOL CWnd::OnGesturePressAndTap(CPoint, long) { return FALSE; }
ULONG CWnd::GetGestureStatus(CPoint) { return 0; }

BOOL CWnd::OnTouchInputs(UINT nInputsCount, PTOUCHINPUT pInputs) {
  BOOL bHandled = FALSE;
  for (UINT i = 0; i < nInputsCount; i++) {
    CPoint pt(TOUCH_COORD_TO_PIXEL(pInputs[i].x), TOUCH_COORD_TO_PIXEL(pInputs[i].y));
    ScreenToClient(&pt);
    if (OnTouchInput(pt, (int)i, (int)nInputsCount, &pInputs[i])) bHandled = TRUE;
  }
  return bHandled;
}

BOOL CWnd::OnTouchInput(CPoint, int, int, PTOUCHINPUT) { return FALSE; }

BOOL CWnd::_AfxOnGesture(WPARAM, LPARAM lParam, LRESULT* pResult) {
  const _AFX_USER32_GESTURE& fns = _AfxGestureFunctions();
  if (fns.pfnGetGestureInfo == NULL) return FALSE;
  if (m_pGestureState == NULL) {
    m_pGestureState = new _AFX_GESTURE_STATE;
    memset(m_pGestureState, 0, sizeof(*m_pGestureState));
  }
  _AFX_GESTURE_STATE& st = *m_pGestureState;
  GESTUREINFO info;
  memset(&info, 0, sizeof(info));
  info.cbSize = sizeof(info);
  if (!fns.pfnGetGestureInfo((HGESTUREINFO)lParam, &info)) return FALSE;
  CPoint pt(info.ptsLocation.x, info.ptsLocation.y);
  ScreenToClient(&pt);

  // A gesture's first message starts from its own point and argument.
  BOOL bFirst = (info.dwFlags & GF_BEGIN) != 0 || !st.bInGesture;
  if (bFirst) {
    st.ptLast = pt;
    st.ullLastArgument = info.ullArguments;
  }
  st.info = info;
  st.bInGesture = TRUE;

  BOOL bHandled = FALSE;
  switch (info.dwID) {
    case GID_ZOOM:
      bHandled = OnGestureZoom(pt, (long)((LONGLONG)info.ullArguments - (LONGLONG)st.ullLastArgument));
      break;
    case GID_PAN: bHandled = OnGesturePan(st.ptLast, pt); break;
    case GID_ROTATE:
      bHandled = OnGestureRotate(pt, GID_ROTATE_ANGLE_FROM_ARGUMENT((DWORD)info.ullArguments));
      break;
    case GID_TWOFINGERTAP: bHandled = OnGestureTwoFingerTap(pt); break;
    case GID_PRESSANDTAP: bHandled = OnGesturePressAndTap(pt, (long)(DWORD)info.ullArguments); break;
    default: break;  // GID_BEGIN and GID_END go to DefWindowProc
  }
  st.ptLast = pt;
  st.ullLastArgument = info.ullArguments;
  if (info.dwFlags & GF_END) st.bInGesture = FALSE;
  if (!bHandled) return FALSE;
  if (fns.pfnCloseGestureInfoHandle != NULL) fns.pfnCloseGestureInfoHandle((HGESTUREINFO)lParam);
  *pResult = 0;
  return TRUE;
}

BOOL CWnd::_AfxOnTouch(WPARAM wParam, LPARAM lParam, LRESULT* pResult) {
  const _AFX_USER32_GESTURE& fns = _AfxGestureFunctions();
  UINT nInputs = LOWORD(wParam);
  if (fns.pfnGetTouchInputInfo == NULL || nInputs == 0) return FALSE;
  CArray<TOUCHINPUT, TOUCHINPUT&> arInputs;
  arInputs.SetSize(nInputs);
  if (!fns.pfnGetTouchInputInfo((HTOUCHINPUT)lParam, nInputs, arInputs.GetData(), sizeof(TOUCHINPUT))) return FALSE;
  if (!OnTouchInputs(nInputs, arInputs.GetData())) return FALSE;
  if (fns.pfnCloseTouchInputHandle != NULL) fns.pfnCloseTouchInputHandle((HTOUCHINPUT)lParam);
  *pResult = 0;
  return TRUE;
}

#endif  // _AFX_WIN16
