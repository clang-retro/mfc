// layout.cpp - dynamic layout (MFC 14): CMFCDynamicLayout, and the CWnd
// side: a layout made by EnableDynamicLayout or from a dialog's
// AFX_DIALOG_LAYOUT resource, adjusted at each WM_SIZE.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <afxwin.h>

#ifndef _AFX_WIN16

#include <afxlayout.h>

IMPLEMENT_DYNAMIC(CMFCDynamicLayout, CObject)

CMFCDynamicLayout::CMFCDynamicLayout() : m_pHostWnd(NULL), m_sizeInit(0, 0), m_MinSize(0, 0) {}

CMFCDynamicLayout::~CMFCDynamicLayout() {}

BOOL CMFCDynamicLayout::Create(CWnd* pHostWnd) {
  if (pHostWnd == NULL || !::IsWindow(pHostWnd->GetSafeHwnd())) return FALSE;
  m_pHostWnd = pHostWnd;
  m_listWnd.RemoveAll();
  CRect rect;
  GetHostWndRect(rect);
  m_sizeInit = rect.Size();
  m_MinSize = m_sizeInit;
  return TRUE;
}

void CMFCDynamicLayout::GetHostWndRect(CRect& rect) {
  rect.SetRectEmpty();
  if (m_pHostWnd != NULL && ::IsWindow(m_pHostWnd->m_hWnd)) m_pHostWnd->GetClientRect(&rect);
}

// How far the host is from the size the items were laid out for; not
// below the least size.
CSize CMFCDynamicLayout::_GetDelta() {
  CRect rect;
  GetHostWndRect(rect);
  int cx = max(rect.Width(), (int)m_MinSize.cx), cy = max(rect.Height(), (int)m_MinSize.cy);
  return CSize(cx - m_sizeInit.cx, cy - m_sizeInit.cy);
}

BOOL CMFCDynamicLayout::AddItem(HWND hwnd, MoveSettings moveSettings, SizeSettings sizeSettings) {
  if (m_pHostWnd == NULL || !::IsWindow(hwnd) || ::GetParent(hwnd) != m_pHostWnd->m_hWnd) return FALSE;
  if (HasItem(hwnd)) return FALSE;
  Item item;
  item.m_hwnd = hwnd;
  item.m_moveSettings = moveSettings;
  item.m_sizeSettings = sizeSettings;
  // Where it would be at the host's first size, so that one added later
  // follows like the others.
  CRect rect;
  ::GetWindowRect(hwnd, &rect);
  m_pHostWnd->ScreenToClient(&rect);
  CSize delta = _GetDelta();
  int dx = ::MulDiv(delta.cx, moveSettings.m_nXRatio, 100), dy = ::MulDiv(delta.cy, moveSettings.m_nYRatio, 100);
  rect.OffsetRect(-dx, -dy);
  rect.right -= ::MulDiv(delta.cx, sizeSettings.m_nXRatio, 100);
  rect.bottom -= ::MulDiv(delta.cy, sizeSettings.m_nYRatio, 100);
  item.m_rectInit = rect;
  m_listWnd.Add(item);
  return TRUE;
}

BOOL CMFCDynamicLayout::AddItem(UINT nID, MoveSettings moveSettings, SizeSettings sizeSettings) {
  if (m_pHostWnd == NULL) return FALSE;
  HWND hwnd = ::GetDlgItem(m_pHostWnd->m_hWnd, nID);
  return hwnd != NULL && AddItem(hwnd, moveSettings, sizeSettings);
}

BOOL CMFCDynamicLayout::HasItem(HWND hwnd) {
  for (INT_PTR i = 0; i < m_listWnd.GetSize(); i++)
    if (m_listWnd[i].m_hwnd == hwnd) return TRUE;
  return FALSE;
}

BOOL CMFCDynamicLayout::IsEmpty() { return m_listWnd.GetSize() == 0; }

void CMFCDynamicLayout::Adjust() {
  if (m_pHostWnd == NULL || !::IsWindow(m_pHostWnd->m_hWnd) || m_listWnd.GetSize() == 0) return;
  CSize delta = _GetDelta();
  HDWP hdwp = ::BeginDeferWindowPos((int)m_listWnd.GetSize());
  for (INT_PTR i = 0; i < m_listWnd.GetSize(); i++) {
    const Item& item = m_listWnd[i];
    if (!::IsWindow(item.m_hwnd)) continue;
    CRect rect = item.m_rectInit;
    rect.OffsetRect(::MulDiv(delta.cx, item.m_moveSettings.m_nXRatio, 100),
                    ::MulDiv(delta.cy, item.m_moveSettings.m_nYRatio, 100));
    rect.right += ::MulDiv(delta.cx, item.m_sizeSettings.m_nXRatio, 100);
    rect.bottom += ::MulDiv(delta.cy, item.m_sizeSettings.m_nYRatio, 100);
    CRect rectNow;
    ::GetWindowRect(item.m_hwnd, &rectNow);
    m_pHostWnd->ScreenToClient(&rectNow);
    if (rectNow == rect) continue;
    UINT nFlags = SWP_NOZORDER | SWP_NOACTIVATE;
    if (rectNow.Size() == rect.Size()) nFlags |= SWP_NOSIZE;
    if (hdwp != NULL)
      hdwp = ::DeferWindowPos(hdwp, item.m_hwnd, NULL, rect.left, rect.top, rect.Width(), rect.Height(), nFlags);
    else
      ::SetWindowPos(item.m_hwnd, NULL, rect.left, rect.top, rect.Width(), rect.Height(), nFlags);
  }
  if (hdwp != NULL) ::EndDeferWindowPos(hdwp);
  // Group boxes and the like leave their old frames behind.
  m_pHostWnd->RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

BOOL AFXAPI CMFCDynamicLayout::LoadResource(CWnd* pHostWnd, LPVOID lpResource, DWORD dwSize) {
  if (pHostWnd == NULL || pHostWnd->m_pDynamicLayout == NULL || lpResource == NULL || dwSize < sizeof(WORD))
    return FALSE;
  // The data of the resource is little-endian on all processors.
  const WORD* pw = (const WORD*)lpResource;
  auto ratio = [&](int i) { return (int)(short)_AfxLeOrder(pw[i]); };
  if (pw[0] != 0) return FALSE;  // the version
  UINT nEntries = (UINT)((dwSize / sizeof(WORD) - 1) / 4);
  pw++;
  CMFCDynamicLayout* pLayout = pHostWnd->m_pDynamicLayout;
  HWND hwnd = ::GetWindow(pHostWnd->m_hWnd, GW_CHILD);
  for (UINT i = 0; i < nEntries && hwnd != NULL; i++, pw += 4, hwnd = ::GetWindow(hwnd, GW_HWNDNEXT)) {
    MoveSettings move = MoveHorizontalAndVertical(ratio(0), ratio(1));
    SizeSettings size = SizeHorizontalAndVertical(ratio(2), ratio(3));
    if (!move.IsNone() || !size.IsNone()) pLayout->AddItem(hwnd, move, size);
  }
  return TRUE;
}

// ---------------------------------------------------------------------
// CWnd

void CWnd::EnableDynamicLayout(BOOL bEnable) {
  delete m_pDynamicLayout;
  m_pDynamicLayout = NULL;
  if (!bEnable) return;
  m_pDynamicLayout = new CMFCDynamicLayout;
  if (m_hWnd != NULL) m_pDynamicLayout->Create(this);
}

void CWnd::InitDynamicLayout() {
  if (m_pDynamicLayout == NULL) return;
  if (m_pDynamicLayout->GetHostWnd() == NULL) m_pDynamicLayout->Create(this);
  m_pDynamicLayout->Adjust();
}

BOOL CWnd::LoadDynamicLayoutResource(LPCTSTR lpszResourceName) {
  if (m_hWnd == NULL || lpszResourceName == NULL) return FALSE;
  HINSTANCE hInst = AfxFindResourceHandle(lpszResourceName, RT_AFX_DIALOG_LAYOUT);
  HRSRC hRsrc = ::FindResource(hInst, lpszResourceName, RT_AFX_DIALOG_LAYOUT);
  if (hRsrc == NULL) return FALSE;
  HGLOBAL hGlobal = ::LoadResource(hInst, hRsrc);
  LPVOID lpResource = hGlobal != NULL ? ::LockResource(hGlobal) : NULL;
  if (lpResource == NULL) return FALSE;
  EnableDynamicLayout();
  BOOL bLoaded = CMFCDynamicLayout::LoadResource(this, lpResource, ::SizeofResource(hInst, hRsrc));
  // A layout in which nothing moves is none.
  if (!bLoaded || m_pDynamicLayout->IsEmpty()) EnableDynamicLayout(FALSE);
  return bLoaded;
}

void CWnd::ResizeDynamicLayout() {
  if (m_pDynamicLayout != NULL) m_pDynamicLayout->Adjust();
}

#endif  // !_AFX_WIN16
