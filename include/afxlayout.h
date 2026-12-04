// afxlayout.h - dynamic layout (MFC 14): CMFCDynamicLayout moves and
// sizes the child windows of a dialog, form view or other window when it
// is resized, each by a percentage of the change in the host's size.
// A dialog takes its layout from the AFX_DIALOG_LAYOUT resource of the
// same name as its template (one entry for each control, in template
// order: move x, move y, size x, size y, after a version word of 0), or
// the program adds items itself after CWnd::EnableDynamicLayout.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXLAYOUT_H__
#define __AFXLAYOUT_H__

#ifndef __AFXWIN_H__
#include <afxwin.h>
#endif
#include <afxtempl.h>

// The resource type of a dialog's layout.
#define RT_AFX_DIALOG_LAYOUT _T("AFX_DIALOG_LAYOUT")

class CMFCDynamicLayout : public CObject {
  DECLARE_DYNAMIC(CMFCDynamicLayout)
public:
  // How far an item moves, in percent of the change in the host's width
  // and height (0 to 100).
  struct MoveSettings {
    MoveSettings() : m_nXRatio(0), m_nYRatio(0) {}
    BOOL IsHorizontal() const { return m_nXRatio > 0; }
    BOOL IsVertical() const { return m_nYRatio > 0; }
    BOOL IsNone() const { return !IsHorizontal() && !IsVertical(); }
    int m_nXRatio;
    int m_nYRatio;
  };
  // How much an item grows, in percent of the change in the host's size.
  struct SizeSettings {
    SizeSettings() : m_nXRatio(0), m_nYRatio(0) {}
    BOOL IsHorizontal() const { return m_nXRatio > 0; }
    BOOL IsVertical() const { return m_nYRatio > 0; }
    BOOL IsNone() const { return !IsHorizontal() && !IsVertical(); }
    int m_nXRatio;
    int m_nYRatio;
  };

  static MoveSettings MoveNone() { return MoveSettings(); }
  static MoveSettings MoveHorizontal(int nRatio) { return MoveHorizontalAndVertical(nRatio, 0); }
  static MoveSettings MoveVertical(int nRatio) { return MoveHorizontalAndVertical(0, nRatio); }
  static MoveSettings MoveHorizontalAndVertical(int nXRatio, int nYRatio) {
    MoveSettings s;
    s.m_nXRatio = _Clamp(nXRatio);
    s.m_nYRatio = _Clamp(nYRatio);
    return s;
  }
  static SizeSettings SizeNone() { return SizeSettings(); }
  static SizeSettings SizeHorizontal(int nRatio) { return SizeHorizontalAndVertical(nRatio, 0); }
  static SizeSettings SizeVertical(int nRatio) { return SizeHorizontalAndVertical(0, nRatio); }
  static SizeSettings SizeHorizontalAndVertical(int nXRatio, int nYRatio) {
    SizeSettings s;
    s.m_nXRatio = _Clamp(nXRatio);
    s.m_nYRatio = _Clamp(nYRatio);
    return s;
  }

  CMFCDynamicLayout();
  virtual ~CMFCDynamicLayout();

  // Takes the host's client size now as the size the items are laid out
  // for, and as the least size they follow.
  BOOL Create(CWnd* pHostWnd);
  // Moves and sizes the items for the host's size now.
  void Adjust();

  // An item already in the layout is not added again.
  BOOL AddItem(HWND hwnd, MoveSettings moveSettings, SizeSettings sizeSettings);
  BOOL AddItem(UINT nID, MoveSettings moveSettings, SizeSettings sizeSettings);
  BOOL HasItem(HWND hwnd);
  BOOL IsEmpty();

  CWnd* GetHostWnd() { return m_pHostWnd; }
  void GetHostWndRect(CRect& rect);

  // Below the least size the items keep their places.
  void SetMinSize(const CSize& size) { m_MinSize = size; }
  CSize GetMinSize() const { return m_MinSize; }

  // Makes the host's layout from an AFX_DIALOG_LAYOUT resource: the
  // host's child windows, in order, take the entries. FALSE for a
  // resource that is not one.
  static BOOL AFXAPI LoadResource(CWnd* pHostWnd, LPVOID lpResource, DWORD dwSize);

protected:
  struct Item {
    HWND m_hwnd;
    MoveSettings m_moveSettings;
    SizeSettings m_sizeSettings;
    CRect m_rectInit;  // where it is at the host's first size
  };
  static int _Clamp(int n) { return n < 0 ? 0 : n > 100 ? 100 : n; }
  CSize _GetDelta();

  CWnd* m_pHostWnd;
  CSize m_sizeInit;  // the host's client size the items were laid out for
  CSize m_MinSize;
  CArray<Item, const Item&> m_listWnd;
};

#endif  // __AFXLAYOUT_H__
