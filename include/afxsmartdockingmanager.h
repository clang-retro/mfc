// afxsmartdockingmanager.h - smart docking: while a floating pane is
// dragged, markers over the frame show where it can dock, and a shaded
// area shows where it goes. Four markers sit at the edges of the frame's
// client area. A group of five sits over the pane under the mouse, or
// over the client area: its arms dock beside it, and its center puts
// the dragged pane on a tab with it.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXSMARTDOCKINGMANAGER_H__
#define __AFXSMARTDOCKINGMANAGER_H__

#ifndef __AFXWIN_H__
#include <afxwin.h>
#endif
#include <afxbasepane.h>

class CDockablePane;

enum AFX_SD_MARKER_LOCATION {
  sdNONE = -1,
  sdLEFT,
  sdRIGHT,
  sdTOP,
  sdBOTTOM,
  sdCLEFT,
  sdCRIGHT,
  sdCTOP,
  sdCBOTTOM,
  sdCMIDDLE
};
#define AFX_SD_MARKERS_NUM 9

// The look of the markers. CDockingManager::SetSmartDockingParams sets it.
class CSmartDockingInfo : public CObject {
public:
  CSmartDockingInfo();
  void CopyTo(CSmartDockingInfo& params) const;

  CSize m_sizeTotal;           // the size of the central group
  int m_nCentralGroupOffset;   // the room between its markers
  COLORREF m_clrTransparent;   // not drawn, in marker bitmaps
  COLORREF m_clrToneSrc, m_clrToneDest;
  COLORREF m_clrBaseBackground, m_clrBaseBorder;
  COLORREF m_clrHighlight;     // a marker under the mouse
  COLORREF m_clrPlace;         // the shaded area where the pane goes
  BOOL m_bUseThemeColorInShading;
  BYTE m_nPlaceAlpha;          // the shaded area's opacity, 0 to 255
  UINT m_uiMarkerBmpResID[AFX_SD_MARKERS_NUM];
  UINT m_uiMarkerLightBmpResID[AFX_SD_MARKERS_NUM];
  UINT m_uiBaseBmpResID;
};

// One marker: an arrow in a square, in a top-level window of its own.
class CSmartDockingStandaloneGuide : public CWnd {
  DECLARE_DYNAMIC(CSmartDockingStandaloneGuide)
public:
  CSmartDockingStandaloneGuide();
  virtual ~CSmartDockingStandaloneGuide();

  BOOL Create(AFX_SD_MARKER_LOCATION nLocation, CWnd* pwndOwner);
  void ShowAt(CPoint ptCenter);
  void Hide();
  void Highlight(BOOL bHighlight);
  BOOL IsHighlighted() const { return m_bHighlighted; }
  BOOL IsPtIn(CPoint ptScreen) const;
  AFX_SD_MARKER_LOCATION GetLocation() const { return m_nLocation; }

  static const int m_nSize;

protected:
  afx_msg void OnPaint();
  afx_msg BOOL OnEraseBkgnd(CDC* pDC);
  DECLARE_MESSAGE_MAP()

  AFX_SD_MARKER_LOCATION m_nLocation;
  BOOL m_bHighlighted;
};

// The central group: four arms and a center, over a pane or the client
// area. The center is there only over a pane.
class CSmartDockingGroupGuide : public CWnd {
  DECLARE_DYNAMIC(CSmartDockingGroupGuide)
public:
  CSmartDockingGroupGuide();
  virtual ~CSmartDockingGroupGuide();

  BOOL Create(CWnd* pwndOwner);
  void ShowAt(CRect rectTarget, BOOL bCenter);
  void Hide();
  AFX_SD_MARKER_LOCATION HitTest(CPoint ptScreen) const;
  void Highlight(AFX_SD_MARKER_LOCATION nLocation);
  AFX_SD_MARKER_LOCATION GetHighlighted() const { return m_nHighlighted; }
  // A part's rectangle, in the group's client coordinates.
  CRect GetPartRect(AFX_SD_MARKER_LOCATION nLocation) const;

protected:
  afx_msg void OnPaint();
  afx_msg BOOL OnEraseBkgnd(CDC* pDC);
  DECLARE_MESSAGE_MAP()

  AFX_SD_MARKER_LOCATION m_nHighlighted;
  BOOL m_bCenter;
};

// The shaded area where the pane goes.
class CSmartDockingHighlighterWnd : public CWnd {
  DECLARE_DYNAMIC(CSmartDockingHighlighterWnd)
public:
  CSmartDockingHighlighterWnd();
  BOOL Create(CWnd* pwndOwner);
  void ShowAt(CRect rectScreen);
  void ShowTabbedAt(CRect rectScreen, CRect rectTab);
  void Hide();
  CRect GetPlace() const { return m_rectPlace; }

protected:
  afx_msg void OnPaint();
  afx_msg BOOL OnEraseBkgnd(CDC* pDC);
  DECLARE_MESSAGE_MAP()

  CRect m_rectPlace, m_rectTab;  // the tab, in client coordinates, or empty
};

class CSmartDockingManager : public CObject {
public:
  CSmartDockingManager();
  virtual ~CSmartDockingManager();

  void Create(CFrameWnd* pwndOwner, CRuntimeClass* pSDMarkerClass = NULL, CRuntimeClass* pCentralGroupClass = NULL);
  void Destroy();

  // A drag starts and stops.
  void Start(CWnd* pDockingWnd);
  void Stop();
  BOOL IsStarted() const { return m_bStarted; }
  void Show(BOOL bShow = TRUE);

  // The mouse moved during the drag, or the frame's layout changed.
  void OnMouseMove(CPoint point);
  void OnPosChange();

  // Where a drop would dock the pane.
  AFX_SD_MARKER_LOCATION GetHighlightedGuideNo() const { return m_nHighlighted; }
  CDockablePane* GetTargetPane() const { return m_pTargetPane; }

  void ShowPlaceAt(CRect rect);
  void HidePlace();
  void ShowTabbedPlaceAt(CRect rect, int nTabXOffset, int nTabWidth, int nTabHeight);

  CFrameWnd* GetDockSite() const { return m_pwndOwner; }
  CWnd* GetDockingWnd() const { return m_pDockingWnd; }
  void SetOuterRect(CRect rcOuter) { m_rcOuter = rcOuter; }
  CRect GetOuterRect() const { return m_rcOuter; }

protected:
  CDockablePane* _PaneAt(CPoint ptScreen) const;
  CRect _PlaceFor(AFX_SD_MARKER_LOCATION nLocation) const;

  CFrameWnd* m_pwndOwner;
  CWnd* m_pDockingWnd;
  CSmartDockingStandaloneGuide* m_arMarkers[4];
  CSmartDockingGroupGuide* m_pCentralGroup;
  CSmartDockingHighlighterWnd m_wndPlace;
  CDockablePane* m_pTargetPane;
  AFX_SD_MARKER_LOCATION m_nHighlighted;
  CRect m_rcOuter;         // the frame's client area, in screen coordinates
  CRect m_rcClientArea;    // the area the docked panes leave, in screen coordinates
  BOOL m_bStarted, m_bCreated, m_bShown;
};

#endif  // __AFXSMARTDOCKINGMANAGER_H__
