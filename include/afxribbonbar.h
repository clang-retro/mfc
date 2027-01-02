// afxribbonbar.h - CMFCRibbonBar, the Office 2007 style ribbon in place
// of a frame's menu and toolbars: a row with the application button, the
// quick access toolbar, a tab for each category and elements at the
// right; below it the active category's panels. The ribbon lays its
// panels out to its width, runs its elements' commands on its frame,
// takes their state from the frame's update handlers, and can be
// minimized to its tabs, a click on a tab then dropping its category
// down. Also the quick access toolbar's default state.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#ifndef __AFXRIBBONBAR_H__
#define __AFXRIBBONBAR_H__

#include <afxpane.h>
#include <afxribboncategory.h>
#include <afxribbonmainpanel.h>

#include <afxribbonkeytip.h>

// The resource type of the ribbon's XML (MFC 10): in the .rc file,
// IDR_RIBBON RT_RIBBON_XML "ribbon.mfcribbon-ms".
#ifndef RT_RIBBON
#define RT_RIBBON _T("RT_RIBBON_XML")
#endif
#ifndef AFX_IDW_RIBBON_BAR
#define AFX_IDW_RIBBON_BAR 0xE806
#endif

extern UINT AFX_WM_ON_CHANGE_RIBBON_CATEGORY;
extern UINT AFX_WM_ON_RIBBON_CUSTOMIZE;
extern UINT AFX_WM_ON_HIGHLIGHT_RIBBON_LIST_ITEM;
extern UINT AFX_WM_ON_BEFORE_SHOW_RIBBON_ITEM_MENU;

class CMFCRibbonBar;

// The commands a quick access toolbar can show, and which of them it
// shows to begin with.
class CMFCRibbonQuickAccessToolBarDefaultState {
public:
  CMFCRibbonQuickAccessToolBarDefaultState() {}
  void AddCommand(UINT uiCmd, BOOL bIsVisible = TRUE);
  void RemoveAll();
  void CopyFrom(const CMFCRibbonQuickAccessToolBarDefaultState& src);
  CArray<UINT, UINT> m_arCommands;
  CArray<BOOL, BOOL> m_arVisibleState;
};

// One quick access toolbar command: a small copy of a ribbon element.
class CMFCRibbonQuickAccessButton : public CMFCRibbonButton {
  DECLARE_DYNAMIC(CMFCRibbonQuickAccessButton)
public:
  CMFCRibbonQuickAccessButton(CMFCRibbonBaseElement* pOriginal);
  virtual CSize GetRegularSize(CDC* pDC);
  virtual CSize GetCompactSize(CDC* pDC) { return GetRegularSize(pDC); }
  virtual void OnDraw(CDC* pDC);
  virtual CString GetToolTipText() const;
  virtual BOOL CanBeAddedToQuickAccessToolBar() const { return FALSE; }
  virtual void OnClick(CPoint point);
};

// The ribbon's own buttons: the quick access toolbar's menu and the
// minimize button.
class _AfxRibbonSystemButton : public CMFCRibbonButton {
public:
  enum { kCustomizeQAT = 1, kMinimize = 2 };
  _AfxRibbonSystemButton(int nKind) : m_nKind(nKind) {}
  virtual CSize GetRegularSize(CDC* pDC);
  virtual CSize GetCompactSize(CDC* pDC) { return GetRegularSize(pDC); }
  virtual void OnDraw(CDC* pDC);
  virtual void OnClick(CPoint point);
  virtual CString GetToolTipText() const;
  virtual BOOL CanBeAddedToQuickAccessToolBar() const { return FALSE; }
  int m_nKind;
};

// A button of the caption that the ribbon draws in place of the frame's:
// minimize, maximize (restore when the frame is maximized) or close. A
// click sends the frame the command as WM_SYSCOMMAND.
class CMFCRibbonCaptionButton : public CMFCRibbonButton {
  DECLARE_DYNCREATE(CMFCRibbonCaptionButton)
public:
  // uiCmd: SC_MINIMIZE, SC_MAXIMIZE or SC_CLOSE. hwndMDIChild: the MDI
  // child the command goes to, or NULL for the frame.
  CMFCRibbonCaptionButton(UINT uiCmd = 0, HWND hwndMDIChild = NULL);
  virtual CSize GetRegularSize(CDC* pDC);
  virtual CSize GetCompactSize(CDC* pDC) { return GetRegularSize(pDC); }
  virtual void OnDraw(CDC* pDC);
  virtual void OnClick(CPoint point);
  virtual CString GetToolTipText() const;
  virtual BOOL CanBeAddedToQuickAccessToolBar() const { return FALSE; }
  virtual BOOL IsCaptionButton() const { return TRUE; }
  // The command, SC_RESTORE for the maximize button of a maximized window.
  UINT GetCommand() const;
  HWND GetMDIChild() const { return m_hwndMDIChild; }

protected:
  UINT m_uiCmd;
  HWND m_hwndMDIChild;
};

// The name of a context, in the caption that the ribbon draws, above the
// tabs of the context's categories. A click shows the context's first
// category.
class CMFCRibbonContextCaption : public CMFCRibbonButton {
  DECLARE_DYNCREATE(CMFCRibbonContextCaption)
  friend class CMFCRibbonBar;

public:
  CMFCRibbonContextCaption(LPCTSTR lpszName = NULL, UINT uiID = 0,
                           AFX_RibbonCategoryColor clrContext = AFX_CategoryColor_None);
  AFX_RibbonCategoryColor GetColor() const { return m_Color; }
  UINT GetContextId() const { return m_uiID; }
  // The right side of the context's last tab.
  int GetRightTabX() const { return m_nRightTabX; }
  virtual void OnDraw(CDC* pDC);
  virtual void OnClick(CPoint point);
  virtual BOOL CanBeAddedToQuickAccessToolBar() const { return FALSE; }

protected:
  UINT m_uiID;
  AFX_RibbonCategoryColor m_Color;
  int m_nRightTabX;
};

class CMFCRibbonBar : public CPane {
  DECLARE_DYNAMIC(CMFCRibbonBar)
  friend class CMFCRibbonCategory;
  friend class CMFCRibbonPanel;
  friend class CMFCRibbonBaseElement;
  friend class _AfxRibbonPopup;
  friend class _AfxRibbonSystemButton;
  friend class CMFCRibbonTab;

public:
  CMFCRibbonBar(BOOL bReplaceFrameCaption = TRUE);
  virtual ~CMFCRibbonBar();

  virtual BOOL Create(CWnd* pParentWnd, DWORD dwStyle = WS_CHILD | WS_VISIBLE | CBRS_TOP,
                      UINT nID = AFX_IDW_RIBBON_BAR);
  virtual BOOL CreateEx(CWnd* pParentWnd, DWORD dwCtrlStyle = 0, DWORD dwStyle = WS_CHILD | WS_VISIBLE | CBRS_TOP,
                        UINT nID = AFX_IDW_RIBBON_BAR);

  // ----- The application button and its menu.
  // The ribbon from its XML (MFC 10's ribbon designer format, AFX_RIBBON):
  // the application button, the main category, the categories with their
  // panels and elements, the context categories, the elements by the tabs
  // and the quick access toolbar. Loading replaces what the ribbon had.
  virtual BOOL LoadFromResource(UINT uiXMLResID, LPCTSTR lpszResType = RT_RIBBON,
                                HINSTANCE hInstance = NULL);
  virtual BOOL LoadFromResource(LPCTSTR lpszXMLResID, LPCTSTR lpszResType = RT_RIBBON,
                                HINSTANCE hInstance = NULL);
  virtual BOOL LoadFromBuffer(LPCTSTR lpszXMLBuffer);
  virtual BOOL LoadFromBuffer(LPBYTE lpBuffer, UINT nSize);
  // The ribbon as XML (UTF-8), in a buffer the caller frees with delete[];
  // gives its size.
  virtual UINT SaveToXMLBuffer(LPBYTE* ppBuffer) const;
  virtual BOOL SaveToXMLFile(LPCTSTR lpszFilePath) const;

  void SetApplicationButton(CMFCRibbonApplicationButton* pButton, CSize sizeButton);
  CMFCRibbonApplicationButton* GetApplicationButton() const { return m_pMainButton; }
  CMFCRibbonMainPanel* AddMainCategory(LPCTSTR lpszName, UINT uiSmallImagesResID, UINT uiLargeImagesResID,
                                       CSize sizeSmallImage = CSize(16, 16), CSize sizeLargeImage = CSize(32, 32),
                                       CRuntimeClass* pRTI = NULL);
  CMFCRibbonCategory* GetMainCategory() const { return m_pMainCategory; }

  // ----- The categories.
  CMFCRibbonCategory* AddCategory(LPCTSTR lpszName, UINT uiSmallImagesResID, UINT uiLargeImagesResID,
                                  CSize sizeSmallImage = CSize(16, 16), CSize sizeLargeImage = CSize(32, 32),
                                  int nInsertAt = -1, CRuntimeClass* pRTI = NULL);
  CMFCRibbonCategory* AddContextCategory(LPCTSTR lpszName, LPCTSTR lpszContextName, UINT uiContextID,
                                         AFX_RibbonCategoryColor clrContext, UINT uiSmallImagesResID,
                                         UINT uiLargeImagesResID, CSize sizeSmallImage = CSize(16, 16),
                                         CSize sizeLargeImage = CSize(32, 32), CRuntimeClass* pRTI = NULL);
  CMFCRibbonCategory* AddQATOnlyCategory(LPCTSTR lpszName, UINT uiSmallImagesResID,
                                         CSize sizeSmallImage = CSize(16, 16));
  int GetCategoryCount() const { return (int)m_arCategories.GetSize(); }
  int GetVisibleCategoryCount() const;
  CMFCRibbonCategory* GetCategory(int nIndex) const;
  int GetCategoryIndex(CMFCRibbonCategory* pCategory) const;
  void ShowCategory(int nIndex, BOOL bShow = TRUE);
  void ShowContextCategories(UINT uiContextID, BOOL bShow = TRUE);
  BOOL HideAllContextCategories();
  BOOL ActivateContextCategory(UINT uiContextID);
  BOOL RemoveCategory(int nIndex);
  void RemoveAllCategories();
  virtual BOOL SetActiveCategory(CMFCRibbonCategory* pCategory, BOOL bForceRestore = FALSE);
  CMFCRibbonCategory* GetActiveCategory() const { return m_pActiveCategory; }
  int GetContextName(UINT uiContextID, CString& strName) const;

  // ----- The elements at the right of the tabs.
  void AddToTabs(CMFCRibbonBaseElement* pElement);
  void RemoveAllFromTabs();
  int GetTabElementCount() const { return (int)m_arTabElements.GetSize(); }

  // ----- The quick access toolbar.
  void SetQuickAccessDefaultState(const CMFCRibbonQuickAccessToolBarDefaultState& state);
  void SetQuickAccessCommands(const CList<UINT, UINT>& lstCommands, BOOL bRecalcLayout = TRUE);
  void GetQuickAccessCommands(CList<UINT, UINT>& lstCommands);
  BOOL IsQuickAccessToolbarOnTop() const { return m_bQuickAccessToolbarOnTop; }
  void SetQuickAccessToolbarOnTop(BOOL bOnTop);
  int GetQuickAccessElementCount() const { return (int)m_arQAT.GetSize(); }
  CMFCRibbonBaseElement* GetQuickAccessElement(int nIndex) const;
  const CMFCRibbonQuickAccessToolBarDefaultState& _GetQATDefaultState() const { return m_QATDefaultState; }
  // The Customize window: the frame gets AFX_WM_ON_RIBBON_CUSTOMIZE first,
  // and shows its own window when it returns non-zero.
  virtual void OnCustomizeQAT();

  // ----- Finding elements.
  CMFCRibbonBaseElement* FindByID(UINT uiCmdID, BOOL bVisibleOnly = TRUE, BOOL bExcludeQAT = FALSE) const;
  CMFCRibbonBaseElement* FindByData(DWORD_PTR dwData, BOOL bVisibleOnly = TRUE) const;
  void GetElementsByID(UINT uiCmdID, CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arButtons);
  void GetItemIDsList(CList<UINT, UINT>& lstItems, BOOL bHiddenOnly = FALSE) const;
  BOOL SetElementKeys(UINT uiCmdID, LPCTSTR lpszKeys, LPCTSTR lpszMenuKeys = NULL);
  CMFCRibbonBaseElement* HitTest(CPoint point, BOOL bCheckActiveCategory = FALSE, BOOL bCheckPanelCaption = FALSE);

  // ----- Options.
  void EnableToolTips(BOOL bEnable = TRUE, BOOL bEnableDescr = TRUE);
  BOOL IsToolTipEnabled() const { return m_bToolTip; }
  BOOL IsToolTipDescrEnabled() const { return m_bToolTipDescr; }
  void EnableKeyTips(BOOL bEnable = TRUE) { m_bKeyTips = bEnable; }
  BOOL IsKeyTipEnabled() const { return m_bKeyTips; }

  // ----- Key tips. Alt or F10 shows a label with keys over each tab and
  // the commands of the top row (level 0). A tab's keys open its
  // category's commands (level 1); a command's keys run it. Escape goes
  // back a level. Elements with no keys get keys from their text.
  BOOL ShowKeyTips();
  void HideKeyTips();
  // -1 when no key tips show; else 0 (the top row) or 1 (a category).
  int GetKeyboardNavigationLevel() const { return m_nKeyTipsLevel; }
  int GetKeyTipCount() const { return (int)m_arKeyTips.GetSize(); }
  CMFCRibbonKeyTip* GetKeyTip(int nIndex) const;
  // The key tip with these keys, or NULL.
  CMFCRibbonKeyTip* FindKeyTip(LPCTSTR lpszKeys) const;
  // Takes a typed key while the key tips show.
  BOOL TranslateChar(UINT nChar);
  virtual BOOL OnSysKeyDown(CFrameWnd* pFrameWnd, WPARAM wParam, LPARAM lParam);
  virtual BOOL OnSysKeyUp(CFrameWnd* pFrameWnd, WPARAM wParam, LPARAM lParam);
  // The frame's messages before they go on: the keys of the key tips.
  BOOL _ProcessKeyTips(MSG* pMsg);
  void EnablePrintPreview(BOOL bEnable = TRUE) { m_bPrintPreview = bEnable; }
  BOOL IsPrintPreviewEnabled() const { return m_bPrintPreview; }
  // TRUE while the ribbon draws the frame's caption: the constructor asked
  // for it, the visual manager draws captions, and the frame is top level.
  BOOL IsReplaceFrameCaption() const { return m_bCaptionReplaced; }
  // Tells the ribbon that the frame's title or state changed; nActive is
  // 1 or 0 when the frame becomes active or inactive, else -1.
  void _OnFrameChanged(int nActive = -1);
  BOOL _IsFrameActive() const { return m_bFrameActive; }
  void SetWindows7Look(BOOL bWindows7Look, BOOL bRecalc = TRUE);
  BOOL IsWindows7Look() const { return m_bWindows7Look; }
  void ToggleMimimizeState();
  BOOL IsMinimized() const { return m_bMinimized; }
  void SetMaximizeMode(BOOL bMax, CWnd* pWnd = NULL) { (void)bMax, (void)pWnd; }
  BOOL IsMainRibbonBar() const { return TRUE; }

  // ----- Layout.
  virtual void RecalcLayout();
  void ForceRecalcLayout();
  int GetCaptionHeight() const { return m_nCaptionHeight; }
  CRect _GetCaptionRect() const { return m_rectCaption; }
  CRect _GetCaptionTextRect() const { return m_rectCaptionText; }
  int GetCaptionButtonCount() const { return 3; }
  CMFCRibbonCaptionButton* GetCaptionButton(int nIndex);
  int GetTabsHeight() const { return m_nTabsHeight; }
  int GetCategoryHeight() const { return m_nCategoryHeight; }
  int _GetRowHeight() const { return m_nRowHeight; }
  CRect _GetCategoryRect() const { return m_rectCategory; }

  virtual CSize CalcFixedLayout(BOOL bStretch, BOOL bHorz);
  virtual void OnUpdateCmdUI(CFrameWnd* pTarget, BOOL bDisableIfNoHndler);
  virtual BOOL OnShowRibbonContextMenu(CWnd* pWnd, int x, int y, CMFCRibbonBaseElement* pHit);
  virtual BOOL OnShowRibbonQATMenu(CWnd* pWnd, int x, int y, CMFCRibbonBaseElement* pHit);
  virtual BOOL AllowShowOnPaneMenu() const { return FALSE; }
  virtual BOOL CanFloat() const { return FALSE; }
  virtual void DoPaint(CDC* pDC);

  // ----- For the elements.
  void _RunCommand(UINT nID);
  CFrameWnd* _GetFrame() const;
  CMFCRibbonBaseElement* _GetPressed() const { return m_pPressed; }
  void _PopupCategory(CMFCRibbonCategory* pCategory);
  void _PopupPanel(CMFCRibbonPanel* pPanel);
  void _OnElementDestroyed(CMFCRibbonBaseElement* pElem);
  HMENU _GetSavedMenu() const { return m_hMenuSaved; }
  // The fonts and sizes the ribbon draws with.
  static CFont* AFXAPI _GetFont();
  void _DrawRibbon(CDC* pDC, BOOL bCategory);

  friend class _AfxRibbonXml;  // the ribbon XML (LoadFromResource, SaveToXMLBuffer)
protected:
  CMFCRibbonApplicationButton* m_pXmlMainButton = NULL;  // made by LoadFromBuffer, owned
  CMFCRibbonCategory* _NewCategory(CRuntimeClass* pRTI);
  void _UpdateQAT();
  void _LayoutTabsRow(CDC* pDC);
  virtual CMFCRibbonBaseElement* _ElementAt(CPoint point);
  void _SetHot(CMFCRibbonBaseElement* pElem);
  void _ShowCategoryWindows();
  // Takes the frame's caption when it can, or gives it back.
  void _UpdateCaption();
  int _CalcCaptionHeight() const;
  void _LayoutCaption(CDC* pDC);

  afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
  afx_msg void OnDestroy();
  afx_msg void OnSize(UINT nType, int cx, int cy);
  afx_msg void OnMouseMove(UINT nFlags, CPoint point);
  afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
  afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
  afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);
  afx_msg void OnRButtonUp(UINT nFlags, CPoint point);
  afx_msg void OnCancelMode();
  afx_msg void OnTimer(UINT_PTR nIDEvent);
  afx_msg LRESULT OnMouseLeave(WPARAM wParam, LPARAM lParam);
  afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
  afx_msg BOOL OnToolTipText(UINT id, NMHDR* pNMHDR, LRESULT* pResult);
  virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
  virtual BOOL PreTranslateMessage(MSG* pMsg);
  DECLARE_MESSAGE_MAP()

  CArray<CMFCRibbonCategory*, CMFCRibbonCategory*> m_arCategories;
  CMFCRibbonCategory* m_pMainCategory;
  CMFCRibbonCategory* m_pActiveCategory;
  CMFCRibbonApplicationButton* m_pMainButton;
  CSize m_sizeMainButton;
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> m_arTabElements;
  CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> m_arQAT;
  CMFCRibbonQuickAccessToolBarDefaultState m_QATDefaultState;
  CList<UINT, UINT> m_lstQATCommands;
  _AfxRibbonSystemButton m_btnQATMenu, m_btnMinimize;
  CMFCRibbonBaseElement* m_pHot;
  CMFCRibbonBaseElement* m_pPressed;
  CRect m_rectTabs, m_rectCategory, m_rectQAT;
  int m_nTabsHeight, m_nCategoryHeight, m_nRowHeight;
  BOOL m_bToolTip, m_bToolTipDescr, m_bKeyTips, m_bPrintPreview, m_bQuickAccessToolbarOnTop, m_bWindows7Look;
  BOOL m_bMinimized, m_bTracking, m_bReplaceFrameCaption;
  // The caption in place of the frame's: its height, its row, the title's
  // place and the frame's buttons.
  BOOL m_bCaptionReplaced, m_bFrameActive;
  int m_nCaptionHeight;
  CRect m_rectCaption, m_rectCaptionText;
  CMFCRibbonCaptionButton m_btnSysMin, m_btnSysMax, m_btnSysClose;
  // The names of the contexts that show, over their tabs.
  CArray<CMFCRibbonContextCaption*, CMFCRibbonContextCaption*> m_arContextCaptions;
  HMENU m_hMenuSaved;
  CToolTipCtrl* m_pToolTip;
  CMFCRibbonBaseElement* m_pToolTipElem;

  // The key tips that show, their level, and the keys typed so far.
  void _ShowKeyTips(int nLevel);
  void _AddKeyTip(CMFCRibbonBaseElement* pElem, LPCTSTR lpszKeys, CMapStringToPtr& mapUsed);
  // The keys that are not used yet for an element with text strText.
  static CString _MakeKeys(const CString& strText, CMapStringToPtr& mapUsed);
  // Runs the element that its keys chose.
  void _OnKeyTip(CMFCRibbonKeyTip* pKeyTip);
  CArray<CMFCRibbonKeyTip*, CMFCRibbonKeyTip*> m_arKeyTips;
  int m_nKeyTipsLevel;
  CString m_strKeyTipPrefix;
  BOOL m_bAltDown;
};

#endif  // __AFXRIBBONBAR_H__
