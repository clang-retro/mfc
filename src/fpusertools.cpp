// fpusertools.cpp - CUserTool and CUserToolsManager: the user's external
// tools, their menu items and their settings.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <afxwinappex.h>
#include <afxusertoolsmanager.h>
#include <afxsettingsstore.h>
#include <shellapi.h>
#include "afximpl.h"

CUserToolsManager* afxUserToolsManager = NULL;

// ---------------------------------------------------------------------
// CUserTool

IMPLEMENT_SERIAL(CUserTool, CObject, VERSIONABLE_SCHEMA | 1)

CUserTool::CUserTool() : m_uiCmdId(0), m_hIcon(NULL) {}

CUserTool::~CUserTool() { DeleteIcon(); }

void CUserTool::Serialize(CArchive& ar) {
  CObject::Serialize(ar);
  if (ar.IsStoring()) {
    ar << m_strLabel << m_strCommand << m_strArguments << m_strInitialDirectory << (DWORD)m_uiCmdId;
    return;
  }
  DWORD dwCmd;
  ar >> m_strLabel >> m_strCommand >> m_strArguments >> m_strInitialDirectory >> dwCmd;
  m_uiCmdId = dwCmd;
  DeleteIcon();
  m_hIcon = SetToolIcon();
}

BOOL CUserTool::Invoke() {
  if (m_strCommand.IsEmpty()) return FALSE;
  CWnd* pMain = AfxGetMainWnd();
  HINSTANCE h = ::ShellExecute(pMain != NULL ? pMain->GetSafeHwnd() : NULL, NULL, m_strCommand,
                               m_strArguments.IsEmpty() ? NULL : (LPCTSTR)m_strArguments,
                               m_strInitialDirectory.IsEmpty() ? NULL : (LPCTSTR)m_strInitialDirectory, SW_SHOWNORMAL);
  return (INT_PTR)h > 32;
}

void CUserTool::DrawToolIcon(CDC* pDC, const CRect& rectImage) {
  if (pDC == NULL) return;
  if (m_hIcon == NULL) m_hIcon = SetToolIcon();
  int cx = ::GetSystemMetrics(SM_CXSMICON), cy = ::GetSystemMetrics(SM_CYSMICON);
  ::DrawIconEx(pDC->GetSafeHdc(), rectImage.left + (rectImage.Width() - cx) / 2,
               rectImage.top + (rectImage.Height() - cy) / 2, m_hIcon, cx, cy, 0, NULL, DI_NORMAL);
}

BOOL CUserTool::CopyIconToClipboard() {
  if (m_hIcon == NULL) m_hIcon = SetToolIcon();
  int cx = ::GetSystemMetrics(SM_CXSMICON), cy = ::GetSystemMetrics(SM_CYSMICON);
  CWindowDC dcScreen(NULL);
  CDC dc;
  CBitmap bmp;
  if (!dc.CreateCompatibleDC(&dcScreen) || !bmp.CreateCompatibleBitmap(&dcScreen, cx, cy)) return FALSE;
  CBitmap* pOld = dc.SelectObject(&bmp);
  dc.FillSolidRect(0, 0, cx, cy, ::GetSysColor(COLOR_BTNFACE));
  DrawToolIcon(&dc, CRect(0, 0, cx, cy));
  dc.SelectObject(pOld);
  CWnd* pMain = AfxGetMainWnd();
  if (!::OpenClipboard(pMain != NULL ? pMain->GetSafeHwnd() : NULL)) return FALSE;
  ::EmptyClipboard();
  ::SetClipboardData(CF_BITMAP, bmp.Detach());
  ::CloseClipboard();
  return TRUE;
}

void CUserTool::SetCommand(LPCTSTR lpszCmd) {
  CString strCmd = lpszCmd != NULL ? lpszCmd : _T("");
  if (strCmd == m_strCommand) return;
  m_strCommand = strCmd;
  DeleteIcon();
  m_hIcon = SetToolIcon();
}

HICON CUserTool::SetToolIcon() {
  HICON hIcon = NULL;
  if (!m_strCommand.IsEmpty()) hIcon = ::ExtractIcon(AfxGetInstanceHandle(), m_strCommand, 0);
  if ((INT_PTR)hIcon <= 1) hIcon = LoadDefaultIcon();  // ExtractIcon gives 1 for a file without icons
  return hIcon;
}

HICON CUserTool::LoadDefaultIcon() { return ::LoadIcon(NULL, IDI_APPLICATION); }

void CUserTool::DeleteIcon() {
  if (m_hIcon != NULL && m_hIcon != LoadDefaultIcon()) ::DestroyIcon(m_hIcon);
  m_hIcon = NULL;
}

// ---------------------------------------------------------------------
// CUserToolsManager

static const TCHAR _afxUserToolsSection[] = _T("UserToolsManager");
static const TCHAR _afxUserToolsEntry[] = _T("Tools");

CUserToolsManager::CUserToolsManager()
    : m_uiCmdToolsDummy(0), m_uiCmdFirst(0), m_uiCmdLast(0), m_pToolRTC(RUNTIME_CLASS(CUserTool)),
      m_uiArgumentsMenuID(0), m_uiInitialDirMenuID(0) {}

CUserToolsManager::CUserToolsManager(const UINT uiCmdToolsDummy, const UINT uiCmdFirst, const UINT uiCmdLast,
                                     CRuntimeClass* pToolRTC, UINT uArgMenuID, UINT uInitDirMenuID)
    : m_uiCmdToolsDummy(uiCmdToolsDummy), m_uiCmdFirst(uiCmdFirst), m_uiCmdLast(uiCmdLast),
      m_pToolRTC(pToolRTC != NULL ? pToolRTC : RUNTIME_CLASS(CUserTool)), m_strFilter(_T("Executable Files (*.exe)|*.exe||")),
      m_strDefExt(_T("*.exe")), m_uiArgumentsMenuID(uArgMenuID), m_uiInitialDirMenuID(uInitDirMenuID) {
  ASSERT(m_pToolRTC->IsDerivedFrom(RUNTIME_CLASS(CUserTool)));
  afxUserToolsManager = this;
}

CUserToolsManager::~CUserToolsManager() {
  RemoveAll();
  if (afxUserToolsManager == this) afxUserToolsManager = NULL;
}

void CUserToolsManager::RemoveAll() {
  while (!m_lstUserTools.IsEmpty()) delete m_lstUserTools.RemoveHead();
}

// The registry path of the tools: the application's settings path (or
// lpszProfileName) and the manager's subkey.
static CString _AfxUserToolsPath(LPCTSTR lpszProfileName) {
  CString str;
  if (lpszProfileName != NULL && *lpszProfileName) {
    str = lpszProfileName;
  } else {
    CWinAppEx* pApp = DYNAMIC_DOWNCAST(CWinAppEx, AfxGetApp());
    str = pApp != NULL ? pApp->GetRegSectionPath() : AFXGetRegPath(_T(""));
  }
  if (str.Right(1) != _T("\\")) str += _T("\\");
  return str + _afxUserToolsSection;
}

BOOL CUserToolsManager::LoadState(LPCTSTR lpszProfileName) {
  CSettingsStoreSP sp;
  CSettingsStore& reg = sp.Create(FALSE, TRUE);
  if (!reg.Open(_AfxUserToolsPath(lpszProfileName))) return FALSE;
  return reg.Read(_afxUserToolsEntry, *this);
}

BOOL CUserToolsManager::SaveState(LPCTSTR lpszProfileName) {
  CSettingsStoreSP sp;
  CSettingsStore& reg = sp.Create(FALSE, FALSE);
  return reg.CreateKey(_AfxUserToolsPath(lpszProfileName)) && reg.Write(_afxUserToolsEntry, *this);
}

void CUserToolsManager::Serialize(CArchive& ar) {
  if (ar.IsStoring()) {
    ar << (DWORD)m_lstUserTools.GetCount();
    for (POSITION pos = m_lstUserTools.GetHeadPosition(); pos != NULL;) m_lstUserTools.GetNext(pos)->Serialize(ar);
    return;
  }
  RemoveAll();
  DWORD dwCount;
  ar >> dwCount;
  for (DWORD i = 0; i < dwCount; i++) {
    CUserTool* pTool = (CUserTool*)m_pToolRTC->CreateObject();
    if (pTool == NULL) AfxThrowArchiveException(CArchiveException::badClass);
    pTool->Serialize(ar);
    // A tool outside the range (the range changed) gets a free ID.
    if (!IsUserToolCmd(pTool->m_uiCmdId) || FindTool(pTool->m_uiCmdId) != NULL) pTool->m_uiCmdId = 0;
    m_lstUserTools.AddTail(pTool);
  }
  for (POSITION pos = m_lstUserTools.GetHeadPosition(); pos != NULL;) {
    CUserTool* pTool = (CUserTool*)m_lstUserTools.GetNext(pos);
    for (UINT id = m_uiCmdFirst; pTool->m_uiCmdId == 0 && id <= m_uiCmdLast; id++)
      if (FindTool(id) == NULL) pTool->m_uiCmdId = id;
  }
}

CUserTool* CUserToolsManager::CreateNewTool() {
  for (UINT id = m_uiCmdFirst; id <= m_uiCmdLast && id != 0; id++) {
    if (FindTool(id) != NULL) continue;
    CUserTool* pTool = (CUserTool*)m_pToolRTC->CreateObject();
    if (pTool == NULL) return NULL;
    pTool->m_uiCmdId = id;
    m_lstUserTools.AddTail(pTool);
    return pTool;
  }
  return NULL;
}

BOOL CUserToolsManager::RemoveTool(CUserTool* pTool) {
  POSITION pos = m_lstUserTools.Find(pTool);
  if (pos == NULL) return FALSE;
  m_lstUserTools.RemoveAt(pos);
  delete pTool;
  return TRUE;
}

BOOL CUserToolsManager::MoveToolUp(CUserTool* pTool) {
  POSITION pos = m_lstUserTools.Find(pTool);
  if (pos == NULL) return FALSE;
  POSITION posPrev = pos;
  m_lstUserTools.GetPrev(posPrev);
  if (posPrev == NULL) return FALSE;
  m_lstUserTools.RemoveAt(pos);
  m_lstUserTools.InsertBefore(posPrev, pTool);
  return TRUE;
}

BOOL CUserToolsManager::MoveToolDown(CUserTool* pTool) {
  POSITION pos = m_lstUserTools.Find(pTool);
  if (pos == NULL) return FALSE;
  POSITION posNext = pos;
  m_lstUserTools.GetNext(posNext);
  if (posNext == NULL) return FALSE;
  m_lstUserTools.RemoveAt(pos);
  m_lstUserTools.InsertAfter(posNext, pTool);
  return TRUE;
}

BOOL CUserToolsManager::InvokeTool(UINT uiCmdId) {
  CUserTool* pTool = FindTool(uiCmdId);
  return pTool != NULL && pTool->Invoke();
}

CUserTool* CUserToolsManager::FindTool(UINT uiCmdId) const {
  for (POSITION pos = m_lstUserTools.GetHeadPosition(); pos != NULL;) {
    CUserTool* pTool = (CUserTool*)m_lstUserTools.GetNext(pos);
    if (pTool->m_uiCmdId == uiCmdId) return pTool;
  }
  return NULL;
}

// ---------------------------------------------------------------------
// The frames' part.

BOOL AFXAPI _AfxUserToolsCmdMsg(CCmdTarget* pTarget, UINT nID, int nCode, void* pExtra,
                                AFX_CMDHANDLERINFO* pHandlerInfo) {
  if (afxUserToolsManager == NULL) return FALSE;
  if (nCode != CN_COMMAND && nCode != (int)CN_UPDATE_COMMAND_UI) return FALSE;
  BOOL bDummy = nID == afxUserToolsManager->GetToolsEntryCmd();
  if (!bDummy && afxUserToolsManager->FindTool(nID) == NULL) return FALSE;
  if (nCode == (int)CN_UPDATE_COMMAND_UI) {
    CCmdUI* pCmdUI = (CCmdUI*)pExtra;
    if (pCmdUI == NULL) return FALSE;
    pCmdUI->Enable(!bDummy);  // the dummy shows only when there are no tools
    return TRUE;
  }
  if (bDummy) return FALSE;
  if (pHandlerInfo != NULL) {
    pHandlerInfo->pTarget = pTarget;
    pHandlerInfo->pmf = NULL;
    return TRUE;
  }
  afxUserToolsManager->InvokeTool(nID);
  return TRUE;
}

void AFXAPI _AfxExpandUserToolsMenu(CMenu* pMenu) {
  if (afxUserToolsManager == NULL || pMenu == NULL) return;
  UINT nDummy = afxUserToolsManager->GetToolsEntryCmd();
  // The tools' place: the dummy, or the items of the tools that the
  // menu showed before.
  // The dummy's text is kept for when the last tool goes.
  static CString strDummy;
  int iFirst = -1;
  for (int i = pMenu->GetMenuItemCount() - 1; i >= 0; i--) {
    UINT nID = pMenu->GetMenuItemID(i);
    if (nID != nDummy && !afxUserToolsManager->IsUserToolCmd(nID)) continue;
    if (nID == nDummy) pMenu->GetMenuString(i, strDummy, MF_BYPOSITION);
    pMenu->DeleteMenu(i, MF_BYPOSITION);
    iFirst = i;
  }
  if (iFirst < 0) return;
  const CObList& lstTools = afxUserToolsManager->GetUserTools();
  int i = iFirst;
  for (POSITION pos = lstTools.GetHeadPosition(); pos != NULL; i++) {
    CUserTool* pTool = (CUserTool*)lstTools.GetNext(pos);
    pMenu->InsertMenu(i, MF_BYPOSITION | MF_STRING, pTool->GetCommandId(), pTool->m_strLabel);
  }
  // No tools: the dummy keeps the place, disabled.
  if (lstTools.IsEmpty()) pMenu->InsertMenu(iFirst, MF_BYPOSITION | MF_STRING | MF_GRAYED, nDummy, strDummy);
}

void CWinAppEx::EnableUserTools(const UINT uiCmdToolsDummy, const UINT uiCmdFirst, const UINT uiCmdLast,
                                CRuntimeClass* pToolRTC, UINT uArgMenuID, UINT uInitDirMenuID) {
  if (afxUserToolsManager != NULL) return;
  new CUserToolsManager(uiCmdToolsDummy, uiCmdFirst, uiCmdLast, pToolRTC, uArgMenuID, uInitDirMenuID);
}
