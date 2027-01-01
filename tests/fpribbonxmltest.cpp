// fpribbonxmltest.cpp - the ribbon and its status bar from the ribbon
// designer's XML (an RT_RIBBON_XML resource): CMFCRibbonBar and
// CMFCRibbonStatusBar LoadFromResource build the application button,
// the main category, the categories with their panels and elements, a
// context category, the elements by the tabs, the quick access toolbar
// and the status bar's panes; SaveToXMLBuffer writes them back, and a
// second ribbon loaded from that buffer is the same. CMFCRibbonInfo,
// CMFCRibbonCollector and CMFCRibbonConstructor carry both bars too.
#include <afxwinappex.h>
#include <afxcontrolbars.h>
#include "fpribbonxmltest.h"
#include "testutil.h"

class CMainFrame : public CFrameWndEx {
public:
  CMFCRibbonBar m_wndRibbon;
  CMFCRibbonStatusBar m_wndStatusBar;
  BOOL m_bRibbonLoaded, m_bStatusLoaded;
  CMainFrame() : m_bRibbonLoaded(FALSE), m_bStatusLoaded(FALSE) {}

protected:
  afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CFrameWndEx::OnCreate(lpCreateStruct) == -1) return -1;
    if (!m_wndRibbon.Create(this)) return -1;
    m_bRibbonLoaded = m_wndRibbon.LoadFromResource(IDR_RIBBON);
    if (!m_wndStatusBar.Create(this)) return -1;
    m_bStatusLoaded = m_wndStatusBar.LoadFromResource(IDR_RIBBON);
    return 0;
  }
  DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CMainFrame, CFrameWndEx)
ON_WM_CREATE()
END_MESSAGE_MAP()

static CString Str(LPCTSTR psz) { return psz != NULL ? CString(psz) : CString(); }

// What the loaded ribbon has; the same for the window's ribbon and for
// the one loaded from the saved XML.
static void CheckRibbon(CMFCRibbonBar& ribbon, LPCTSTR lpszWhich) {
  TestLog("%s ribbon...", (LPCSTR)CStringA(lpszWhich));

  // The application button.
  CMFCRibbonApplicationButton* pMainButton = ribbon.GetApplicationButton();
  CHECK(pMainButton != NULL);
  if (pMainButton != NULL) {
    CHECK(pMainButton->GetID() == ID_MAIN);
    CHECK(Str(pMainButton->GetText()) == _T("File"));
    CHECK(Str(pMainButton->GetKeys()) == _T("F"));
  }

  // The main category: New, the recent files, Exit at the bottom.
  CMFCRibbonCategory* pMain = ribbon.GetMainCategory();
  CHECK(pMain != NULL);
  if (pMain != NULL && pMain->GetPanelCount() == 1) {
    CMFCRibbonMainPanel* pPanel = DYNAMIC_DOWNCAST(CMFCRibbonMainPanel, pMain->GetPanel(0));
    CHECK(pPanel != NULL);
    if (pPanel != NULL) {
      CHECK(Str(pPanel->GetRecentFilesLabel()) == _T("Recent Documents"));
      CHECK(pMain->FindByID(ID_NEWDOC, FALSE) != NULL);
      CMFCRibbonBaseElement* pNew = pMain->FindByID(ID_NEWDOC, FALSE);
      CHECK(pNew != NULL && Str(pNew->GetText()) == _T("&New"));
      CMFCRibbonBaseElement* pExit = pMain->FindByID(ID_EXIT, FALSE);
      CHECK(pExit != NULL && pExit->IsKindOf(RUNTIME_CLASS(CMFCRibbonMainPanelButton)));
    }
  } else {
    CHECK(!"main category with one panel");
  }

  // Home, View, then the context category.
  CHECK(ribbon.GetCategoryCount() == 3);
  if (ribbon.GetCategoryCount() != 3) return;
  CMFCRibbonCategory* pHome = ribbon.GetCategory(0);
  CMFCRibbonCategory* pView = ribbon.GetCategory(1);
  CMFCRibbonCategory* pFormat = ribbon.GetCategory(2);
  CHECK(Str(pHome->GetName()) == _T("&Home"));
  CHECK(Str(pView->GetName()) == _T("&View"));
  CHECK(pHome->GetContextID() == 0 && pView->GetContextID() == 0);
  CHECK(Str(pFormat->GetName()) == _T("Format"));
  CHECK(pFormat->GetContextID() == ID_CONTEXT_PICTURE);
  CHECK(pFormat->GetTabColor() == AFX_CategoryColor_Orange);
  CString strContext;
  ribbon.GetContextName(ID_CONTEXT_PICTURE, strContext);
  CHECK(strContext == _T("Picture Tools"));
  CHECK(pHome->GetSmallImages().GetCount() > 0);

  // Home's panels.
  CHECK(pHome->GetPanelCount() == 4);
  if (pHome->GetPanelCount() != 4) return;
  CMFCRibbonPanel* pClip = pHome->GetPanel(0);
  CHECK(Str(pClip->GetName()) == _T("Clipboard"));
  CHECK(pClip->GetLaunchButton().GetID() == ID_CLIP_LAUNCH);
  CHECK(pClip->GetCount() == 3);
  CMFCRibbonButton* pPaste = DYNAMIC_DOWNCAST(CMFCRibbonButton, pClip->GetElement(0));
  CHECK(pPaste != NULL);
  if (pPaste != NULL) {
    CHECK(pPaste->GetID() == ID_PASTE);
    CHECK(Str(pPaste->GetKeys()) == _T("V"));
    CHECK(pPaste->IsDefaultCommand());
    CHECK(pPaste->GetSubItems().GetSize() == 2);
    if (pPaste->GetSubItems().GetSize() == 2) CHECK(pPaste->GetSubItems()[1]->GetID() == ID_PASTE_SPECIAL);
    CHECK(pPaste->GetToolTipText() == _T("Paste the clipboard"));
  }
  CMFCRibbonBaseElement* pCopy = pHome->FindByID(ID_COPY, FALSE);
  CHECK(pCopy != NULL && pCopy->GetDescription() == _T("Copy the <selection>"));

  CMFCRibbonPanel* pFont = pHome->GetPanel(1);
  CHECK(Str(pFont->GetName()) == _T("Font"));
  CHECK(pFont->GetCount() == 3);
  CMFCRibbonComboBox* pSize = DYNAMIC_DOWNCAST(CMFCRibbonComboBox, pHome->FindByID(ID_SIZE, FALSE));
  CHECK(pSize != NULL);
  if (pSize != NULL) {
    CHECK(pSize->GetCount() == 3);
    if (pSize->GetCount() == 3) CHECK(Str(pSize->GetItem(2)) == _T("12"));
  }
  CMFCRibbonButtonsGroup* pGroup = DYNAMIC_DOWNCAST(CMFCRibbonButtonsGroup, pFont->GetElement(1));
  CHECK(pGroup != NULL && pGroup->GetCount() == 3);
  if (pGroup != NULL && pGroup->GetCount() == 3) CHECK(pGroup->GetButton(2)->GetID() == ID_UNDERLINE);
  CMFCRibbonColorButton* pColor = DYNAMIC_DOWNCAST(CMFCRibbonColorButton, pHome->FindByID(ID_COLOR, FALSE));
  CHECK(pColor != NULL && pColor->GetAutomaticColor() == RGB(0, 0, 0));

  CMFCRibbonPanel* pOptions = pHome->GetPanel(2);
  CHECK(pOptions->GetCount() == 4);
  CHECK(DYNAMIC_DOWNCAST(CMFCRibbonCheckBox, pHome->FindByID(ID_RULER, FALSE)) != NULL);
  if (pOptions->GetCount() == 4) CHECK(pOptions->GetElement(1)->IsSeparator());
  CMFCRibbonEdit* pName = DYNAMIC_DOWNCAST(CMFCRibbonEdit, pHome->FindByID(ID_NAME, FALSE));
  CHECK(pName != NULL && pName->GetEditText() == _T("one") && !pName->HasSpinButtons());
  CMFCRibbonEdit* pCount = DYNAMIC_DOWNCAST(CMFCRibbonEdit, pHome->FindByID(ID_COUNT, FALSE));
  CHECK(pCount != NULL);
  if (pCount != NULL) {
    CHECK(pCount->GetEditText() == _T("5"));
    CHECK(pCount->HasSpinButtons() && pCount->GetRangeMin() == 0 && pCount->GetRangeMax() == 10);
  }
  CMFCRibbonGallery* pGallery = DYNAMIC_DOWNCAST(CMFCRibbonGallery, pHome->FindByID(ID_STYLES, FALSE));
  CHECK(pGallery != NULL);
  if (pGallery != NULL) {
    CHECK(pGallery->GetIconsInRow() == 3);
    CHECK(pGallery->GetCount() > 0);
  }

  // View's panels.
  CHECK(pView->GetPanelCount() == 2);
  CMFCRibbonSlider* pZoom = DYNAMIC_DOWNCAST(CMFCRibbonSlider, pView->FindByID(ID_ZOOM, FALSE));
  CHECK(pZoom != NULL);
  if (pZoom != NULL) CHECK(pZoom->GetRangeMax() == 200 && pZoom->GetPos() == 100);
  CMFCRibbonProgressBar* pProgress = DYNAMIC_DOWNCAST(CMFCRibbonProgressBar, pView->FindByID(ID_PROGRESS, FALSE));
  CHECK(pProgress != NULL && pProgress->GetPos() == 40);
  CHECK(DYNAMIC_DOWNCAST(CMFCRibbonUndoButton, pView->FindByID(ID_UNDO, FALSE)) != NULL);
  CMFCRibbonLinkCtrl* pLink = DYNAMIC_DOWNCAST(CMFCRibbonLinkCtrl, pView->FindByID(ID_LINK, FALSE));
  CHECK(pLink != NULL && Str(pLink->GetLink()) == _T("https://example.com/help"));
  if (pView->GetPanelCount() == 2 && pView->GetPanel(0)->GetCount() == 3)
    CHECK(pView->GetPanel(0)->GetElement(2)->IsKindOf(RUNTIME_CLASS(CMFCRibbonLabel)));
  else
    CHECK(!"zoom panel with three elements");

  // The context category's button.
  CHECK(pFormat->FindByID(ID_PICTURE_CROP, FALSE) != NULL);

  // By the tabs: About.
  CHECK(ribbon.GetTabElementCount() == 1);
}

static void CheckStatusBar(CMFCRibbonStatusBar& bar, LPCTSTR lpszWhich) {
  TestLog("%s status bar...", (LPCSTR)CStringA(lpszWhich));
  CHECK(bar.GetCount() == 1);
  CHECK(bar.GetExCount() == 2);
  CMFCRibbonStatusBarPane* pPane1 = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, bar.FindElement(ID_PANE1));
  CHECK(pPane1 != NULL && Str(pPane1->GetText()) == _T("Pane 1"));
  if (pPane1 != NULL) CHECK(Str(bar.GetLabel(pPane1)) == _T("Pane 1"));
  CHECK(DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, bar.FindElement(ID_PANE2)) != NULL);
  CMFCRibbonSlider* pZoom = DYNAMIC_DOWNCAST(CMFCRibbonSlider, bar.FindElement(ID_SBZOOM));
  CHECK(pZoom != NULL);
  if (pZoom != NULL) CHECK(Str(bar.GetLabel(pZoom)) == _T("Zoom"));
}

static CStringA BufferText(LPBYTE p, UINT n) { return p != NULL ? CStringA((LPCSTR)p, (int)n) : CStringA(); }

static void TestRibbonXml() {
  TestLog("ribbon from XML...");
  CMainFrame* pFrame = new CMainFrame;
  if (!pFrame->LoadFrame(IDR_MAINFRAME, WS_OVERLAPPEDWINDOW)) {
    TestLog("LoadFrame failed");
    g_nFailures++;
    return;
  }
  AfxGetApp()->m_pMainWnd = pFrame;
  pFrame->SetWindowPos(NULL, 0, 0, 900, 480, SWP_NOZORDER | SWP_NOACTIVATE);
  pFrame->ShowWindow(SW_SHOW);
  pFrame->UpdateWindow();
  pFrame->RecalcLayout();

  CHECK(pFrame->m_bRibbonLoaded);
  CHECK(pFrame->m_bStatusLoaded);
  CMFCRibbonBar& ribbon = pFrame->m_wndRibbon;
  CheckRibbon(ribbon, _T("resource"));
  CheckStatusBar(pFrame->m_wndStatusBar, _T("resource"));

  // The quick access toolbar: New and Cut show, Paste does not.
  CList<UINT, UINT> lstQAT;
  ribbon.GetQuickAccessCommands(lstQAT);
  CHECK(lstQAT.GetCount() == 2);
  if (lstQAT.GetCount() == 2) CHECK(lstQAT.GetHead() == ID_NEWDOC && lstQAT.GetTail() == ID_CUT);

  // The context category shows with its context.
  CMFCRibbonCategory* pFormat = ribbon.GetCategory(2);
  CHECK(pFormat != NULL && !pFormat->IsVisible());
  ribbon.ShowContextCategories(ID_CONTEXT_PICTURE);
  ribbon.ForceRecalcLayout();
  CHECK(pFormat != NULL && pFormat->IsVisible());
  CHECK(ribbon.ActivateContextCategory(ID_CONTEXT_PICTURE));
  CHECK(ribbon.GetActiveCategory() == pFormat);
  pFrame->UpdateWindow();
  TestSaveWindowBitmap(pFrame->m_hWnd, _T("fpribbonxml.bmp"));
  ribbon.ShowContextCategories(ID_CONTEXT_PICTURE, FALSE);
  ribbon.SetActiveCategory(ribbon.GetCategory(0));
  ribbon.ForceRecalcLayout();

  // The ribbon written back: it reads the same, and writes the same.
  TestLog("ribbon to XML...");
  LPBYTE pBuffer = NULL;
  UINT nSize = ribbon.SaveToXMLBuffer(&pBuffer);
  CHECK(pBuffer != NULL && nSize > 0);
  CStringA strXml = BufferText(pBuffer, nSize);
  CHECK(strXml.Find("<AFX_RIBBON>") >= 0);
  CHECK(strXml.Find("<RIBBON_BAR>") >= 0);
  CHECK(strXml.Find("&amp;Home") >= 0);
  CHECK(strXml.Find("Copy the &lt;selection&gt;") >= 0);

  CMFCRibbonBar ribbon2;
  CHECK(ribbon2.LoadFromBuffer(pBuffer, nSize));
  CheckRibbon(ribbon2, _T("saved"));
  LPBYTE pBuffer2 = NULL;
  UINT nSize2 = ribbon2.SaveToXMLBuffer(&pBuffer2);
  CStringA strXml2 = BufferText(pBuffer2, nSize2);
  CHECK(strXml2 == strXml);
  if (strXml2 != strXml) {
    TestLog("first:\n%s", (LPCSTR)strXml);
    TestLog("second:\n%s", (LPCSTR)strXml2);
  }
  delete[] pBuffer2;
  delete[] pBuffer;

  // A text buffer loads too, and so does the status bar's own XML.
  CString strText(strXml);
  CMFCRibbonBar ribbon3;
  CHECK(ribbon3.LoadFromBuffer((LPCTSTR)strText));
  CHECK(ribbon3.GetCategoryCount() == 3);

  pBuffer = NULL;
  nSize = pFrame->m_wndStatusBar.SaveToXMLBuffer(&pBuffer);
  CHECK(pBuffer != NULL && BufferText(pBuffer, nSize).Find("<STATUSBAR>") >= 0);
  CMFCRibbonStatusBar status2;
  CHECK(status2.LoadFromBuffer(pBuffer, nSize));
  CheckStatusBar(status2, _T("saved"));
  delete[] pBuffer;

  // CMFCRibbonInfo: the collector puts both bars in, Write gives one
  // document, Read takes it back, and the constructor builds the same bars.
  TestLog("ribbon info...");
  CMFCRibbonInfo info;
  CHECK(!info.HasRibbonBar() && !info.HasStatusBar());
  CMFCRibbonCollector collector(info);
  collector.CollectRibbonBar(ribbon);
  collector.CollectStatusBar(pFrame->m_wndStatusBar);
  CHECK(info.HasRibbonBar() && info.HasStatusBar());
  LPBYTE pInfo = NULL;
  UINT nInfo = info.Write(pInfo);
  CStringA strInfo = BufferText(pInfo, nInfo);
  CHECK(strInfo.Find("<RIBBON_BAR>") >= 0 && strInfo.Find("<STATUSBAR>") >= 0);
  CMFCRibbonInfo info2;
  CHECK(info2.Read(pInfo, nInfo));
  CHECK(info2.m_strRibbonBar == info.m_strRibbonBar && info2.m_strStatusBar == info.m_strStatusBar);
  delete[] pInfo;
  CMFCRibbonConstructor constructor(info2);
  CMFCRibbonBar ribbon5;
  CHECK(constructor.ConstructRibbonBar(ribbon5));
  CheckRibbon(ribbon5, _T("constructed"));
  CMFCRibbonStatusBar status5;
  CHECK(constructor.ConstructStatusBar(status5));
  CheckStatusBar(status5, _T("constructed"));
  CMFCRibbonInfo infoEmpty;
  CHECK(!infoEmpty.Read((LPBYTE)"<AFX_RIBBON><HEADER/></AFX_RIBBON>", 34));
  CHECK(!CMFCRibbonConstructor(infoEmpty).ConstructRibbonBar(ribbon5));

  // The file.
  CHECK(ribbon.SaveToXMLFile(_T("fpribbonxml-saved.xml")));
  CFileStatus st;
  CHECK(CFile::GetStatus(_T("fpribbonxml-saved.xml"), st) && st.m_size > 0);
  ::DeleteFile(_T("fpribbonxml-saved.xml"));

  // Not XML, or not a ribbon: nothing loads.
  CMFCRibbonBar ribbon4;
  CHECK(!ribbon4.LoadFromBuffer(_T("not xml")));
  CHECK(!ribbon4.LoadFromBuffer(_T("<AFX_RIBBON><HEADER/></AFX_RIBBON>")));
  CHECK(!ribbon4.LoadFromResource(999));

  pFrame->DestroyWindow();
}

class CTestApp : public CWinAppEx {
public:
  virtual BOOL InitInstance() {
    TestOpenLog(_T("fpribbonxmltest.log"));
    CWinAppEx::InitInstance();
    ::InitCommonControls();
    TestRibbonXml();
    return FALSE;
  }
  virtual int ExitInstance() {
    CWinAppEx::ExitInstance();
    return TestFinish();
  }
};

CTestApp theApp;
