// datarecovery.cpp - CDataRecoveryHandler (MFC 10): the record of the
// open documents, their autosave files, and opening them again when the
// restart manager starts the program again.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"

IMPLEMENT_DYNAMIC(CDataRecoveryHandler, CObject)

// What GetRecoveredDocumentTitle adds to a restored document's title.
static const TCHAR _afxRecoveredSuffix[] = _T(" [Recovered]");

CDataRecoveryHandler::CDataRecoveryHandler(DWORD dwRestartManagerSupportFlags,
                                           int nAutosaveInterval) {
  m_dwRestartManagerSupportFlags = dwRestartManagerSupportFlags;
  m_nAutosaveInterval = nAutosaveInterval;
  m_bSaveDocumentInfoOnIdle = FALSE;
  m_bShutdownByRestartManager = FALSE;
  m_bRestoringPreviousOpenDocs = FALSE;
  m_nTimerID = 0;
}

/// Stops the timer. When the run ends normally (not closed by the restart
/// manager, nor failing), the autosave files and the record of the run go
/// too: there is nothing to restore.
CDataRecoveryHandler::~CDataRecoveryHandler() {
  _StopTimer();
  if (!m_bShutdownByRestartManager) {
    POSITION pos = m_mapDocNameToAutosaveName.GetStartPosition();
    while (pos != NULL) {
      CString strDoc, strAutosave;
      m_mapDocNameToAutosaveName.GetNextAssoc(pos, strDoc, strAutosave);
      if (!strAutosave.IsEmpty()) ::DeleteFile(strAutosave);
    }
    DeleteAllAutosavedFiles();
    CWinApp* pApp = AfxGetApp();
    if (pApp != NULL && !m_strRestartIdentifier.IsEmpty())
      pApp->WriteProfileString(_SectionName(), NULL, NULL);
  }
}

/// Sets the autosave folder (the temporary folder, by default) and
/// starts the autosave timer when autosaving at an interval.
BOOL CDataRecoveryHandler::Initialize() {
  if (m_strAutosavePath.IsEmpty()) {
    TCHAR szTemp[MAX_PATH];
    DWORD n = ::GetTempPath(MAX_PATH, szTemp);
    if (n == 0 || n >= MAX_PATH) return FALSE;
    m_strAutosavePath = szTemp;
  }
  if (m_strAutosavePath.Right(1) != _T("\\") && m_strAutosavePath.Right(1) != _T("/"))
    m_strAutosavePath += _T("\\");
  _StartTimer();
  return TRUE;
}

void CDataRecoveryHandler::SetAutosaveInterval(int nAutosaveInterval) {
  m_nAutosaveInterval = nAutosaveInterval;
  _StopTimer();
  _StartTimer();
}

void CDataRecoveryHandler::SetAutosavePath(const CString& strAutosavePath) {
  m_strAutosavePath = strAutosavePath;
  if (!m_strAutosavePath.IsEmpty() && m_strAutosavePath.Right(1) != _T("\\") &&
      m_strAutosavePath.Right(1) != _T("/"))
    m_strAutosavePath += _T("\\");
}

void CDataRecoveryHandler::SetRestartIdentifier(const CString& strRestartIdentifier) {
  m_strRestartIdentifier = strRestartIdentifier;
}

void CDataRecoveryHandler::_StartTimer() {
  if (m_nTimerID != 0 || m_nAutosaveInterval <= 0) return;
  if (!(m_dwRestartManagerSupportFlags & AFX_RESTART_MANAGER_AUTOSAVE_AT_INTERVAL)) return;
  m_nTimerID = ::SetTimer(NULL, 0, (UINT)m_nAutosaveInterval, _AutosaveTimer);
}

void CDataRecoveryHandler::_StopTimer() {
  if (m_nTimerID != 0) ::KillTimer(NULL, m_nTimerID);
  m_nTimerID = 0;
}

void CALLBACK CDataRecoveryHandler::_AutosaveTimer(HWND, UINT, UINT_PTR, DWORD) {
  CWinApp* pApp = AfxGetApp();
  CDataRecoveryHandler* pHandler = pApp != NULL ? pApp->m_pDataRecoveryHandler : NULL;
  if (pHandler != NULL) {
    pHandler->AutosaveAllDocumentInfo();
    pHandler->SaveOpenDocumentList();
  }
}

// ---------------------------------------------------------------------
// The record of the open documents

CString CDataRecoveryHandler::GetDocumentListName(CDocument* pDocument) const {
  if (pDocument == NULL) return CString();
  CString strName = pDocument->GetPathName();
  if (strName.IsEmpty()) strName = pDocument->GetTitle();
  return strName;
}

CString CDataRecoveryHandler::_FindDocument(CDocument* pDocument) const {
  POSITION pos = m_mapDocNameToDocumentPtr.GetStartPosition();
  while (pos != NULL) {
    CString strName;
    void* p;
    m_mapDocNameToDocumentPtr.GetNextAssoc(pos, strName, p);
    if (p == pDocument) return strName;
  }
  return CString();
}

// Whether the list's name is a file's path (rather than the title of a
// document never saved).
static BOOL _AfxIsPathName(const CString& str) {
  return str.FindOneOf(_T("\\/")) >= 0;
}

/// Records a new or opened document (once; an SDI document is used again).
BOOL CDataRecoveryHandler::CreateDocumentInfo(CDocument* pDocument) {
  if (pDocument == NULL) return FALSE;
  CString strOld = _FindDocument(pDocument);
  CString strName = GetDocumentListName(pDocument);
  if (!strOld.IsEmpty()) {
    if (strOld == strName) return TRUE;
    RemoveDocumentInfo(pDocument);
  }
  m_mapDocNameToDocumentPtr[strName] = pDocument;
  m_mapDocNameToAutosaveName[strName] = CString();
  m_bSaveDocumentInfoOnIdle = TRUE;
  return TRUE;
}

/// The document was saved: it goes under its (maybe new) path, and its
/// autosave file, now out of date, goes.
BOOL CDataRecoveryHandler::UpdateDocumentInfo(CDocument* pDocument) {
  if (pDocument == NULL) return FALSE;
  CString strOld = _FindDocument(pDocument);
  if (!strOld.IsEmpty()) {
    CString strAutosave;
    if (m_mapDocNameToAutosaveName.Lookup(strOld, strAutosave) && !strAutosave.IsEmpty())
      DeleteAutosavedFile(strAutosave);
    m_mapDocNameToDocumentPtr.RemoveKey(strOld);
    m_mapDocNameToAutosaveName.RemoveKey(strOld);
  }
  CString strName = GetDocumentListName(pDocument);
  m_mapDocNameToDocumentPtr[strName] = pDocument;
  m_mapDocNameToAutosaveName[strName] = CString();
  m_bSaveDocumentInfoOnIdle = TRUE;
  return TRUE;
}

/// The document was closed. Its autosave file goes too, except when the
/// restart manager is closing the program: the next run restores it.
BOOL CDataRecoveryHandler::RemoveDocumentInfo(CDocument* pDocument) {
  CString strName = _FindDocument(pDocument);
  if (strName.IsEmpty()) return FALSE;
  if (!m_bShutdownByRestartManager) {
    CString strAutosave;
    if (m_mapDocNameToAutosaveName.Lookup(strName, strAutosave) && !strAutosave.IsEmpty())
      DeleteAutosavedFile(strAutosave);
    m_mapDocNameToAutosaveName.RemoveKey(strName);
    m_mapDocNameToDocumentPtr.RemoveKey(strName);
    m_bSaveDocumentInfoOnIdle = TRUE;
  } else {
    // Keep the name and its autosave file in the list of the run.
    m_mapDocNameToDocumentPtr.RemoveKey(strName);
  }
  return TRUE;
}

// ---------------------------------------------------------------------
// Autosaving

/// The autosave file for a document: in the autosave folder, the
/// document's name and the restart identifier, with its extension.
CString CDataRecoveryHandler::GenerateAutosaveFileName(const CString& strDocumentName) const {
  CString strBase = strDocumentName;
  int iSlash = strBase.ReverseFind(_T('\\'));
  if (strBase.ReverseFind(_T('/')) > iSlash) iSlash = strBase.ReverseFind(_T('/'));
  if (iSlash >= 0) strBase = strBase.Mid(iSlash + 1);
  CString strExt;
  int iDot = strBase.ReverseFind(_T('.'));
  if (iDot > 0) {
    strExt = strBase.Mid(iDot);
    strBase = strBase.Left(iDot);
  }
  int iBad;
  while ((iBad = strBase.FindOneOf(_T(":*?\"<>|"))) >= 0) strBase.SetAt(iBad, _T('_'));
  CString strID = m_strRestartIdentifier.Left(8);
  if (strID.IsEmpty()) strID = _T("autosave");
  return m_strAutosavePath + strBase + _T(" (") + strID + _T(")") + strExt;
}

/// Saves a changed document to its autosave file. The document stays as
/// it was: its path, and changed (bResetModifiedFlag) or not.
BOOL CDataRecoveryHandler::AutosaveDocumentInfo(CDocument* pDocument, BOOL bResetModifiedFlag) {
  CString strName = _FindDocument(pDocument);
  if (strName.IsEmpty()) return FALSE;
  if (!pDocument->IsModified()) return TRUE;
  CString strAutosave;
  m_mapDocNameToAutosaveName.Lookup(strName, strAutosave);
  if (strAutosave.IsEmpty()) {
    // A document never saved takes its template's extension.
    CString strForName = strName;
    CDocTemplate* pTemplate = pDocument->GetDocTemplate();
    CString strExt;
    if (!_AfxIsPathName(strName) && pTemplate != NULL &&
        pTemplate->GetDocString(strExt, CDocTemplate::filterExt) && !strExt.IsEmpty()) {
      int iStart = 0;
      CString strFirst = strExt.Tokenize(_T(";"), iStart);
      if (!strFirst.IsEmpty() && strFirst[0] == _T('*')) strFirst = strFirst.Mid(1);
      if (strForName.Right(strFirst.GetLength()).CompareNoCase(strFirst) != 0) strForName += strFirst;
    }
    strAutosave = GenerateAutosaveFileName(strForName);
  }
  BOOL bModified = pDocument->IsModified();
  BOOL bOK = pDocument->OnSaveDocument(strAutosave);
  if (bResetModifiedFlag) pDocument->SetModifiedFlag(bModified);
  if (!bOK) return FALSE;
  m_mapDocNameToAutosaveName[strName] = strAutosave;
  return TRUE;
}

BOOL CDataRecoveryHandler::AutosaveAllDocumentInfo() {
  BOOL bOK = TRUE;
  CPtrArray arrDocs;
  POSITION pos = m_mapDocNameToDocumentPtr.GetStartPosition();
  while (pos != NULL) {
    CString strName;
    void* p;
    m_mapDocNameToDocumentPtr.GetNextAssoc(pos, strName, p);
    arrDocs.Add(p);
  }
  for (INT_PTR i = 0; i < arrDocs.GetSize(); i++) {
    if (!AutosaveDocumentInfo((CDocument*)arrDocs[i])) bOK = FALSE;
  }
  return bOK;
}

BOOL CDataRecoveryHandler::DeleteAutosavedFile(const CString& strAutosavedFile) {
  if (strAutosavedFile.IsEmpty()) return FALSE;
  return ::DeleteFile(strAutosavedFile);
}

/// Deletes the autosave files read back from the last run and not
/// restored.
BOOL CDataRecoveryHandler::DeleteAllAutosavedFiles() {
  BOOL bOK = TRUE;
  while (!m_lstAutosavesToDelete.IsEmpty()) {
    CString str = m_lstAutosavesToDelete.RemoveHead();
    if (::GetFileAttributes(str) != INVALID_FILE_ATTRIBUTES && !DeleteAutosavedFile(str)) bOK = FALSE;
  }
  return bOK;
}

// ---------------------------------------------------------------------
// The list of the run, in the profile

CString CDataRecoveryHandler::_SectionName() const {
  return CString(_T("RestartManager\\")) + m_strRestartIdentifier;
}

/// Writes the open documents and their autosave files to the profile,
/// under the restart identifier.
BOOL CDataRecoveryHandler::SaveOpenDocumentList() {
  CWinApp* pApp = AfxGetApp();
  if (pApp == NULL || m_strRestartIdentifier.IsEmpty()) return FALSE;
  CString strSection = _SectionName();
  pApp->WriteProfileString(strSection, NULL, NULL);
  int i = 0;
  POSITION pos = m_mapDocNameToAutosaveName.GetStartPosition();
  while (pos != NULL) {
    CString strName, strAutosave, strEntry;
    m_mapDocNameToAutosaveName.GetNextAssoc(pos, strName, strAutosave);
    strEntry.Format(_T("Document%d"), i);
    pApp->WriteProfileString(strSection, strEntry, strName);
    strEntry.Format(_T("Autosave%d"), i);
    pApp->WriteProfileString(strSection, strEntry, strAutosave);
    i++;
  }
  return pApp->WriteProfileInt(strSection, _T("Count"), i);
}

/// Reads the documents of the last run (from SaveOpenDocumentList) and
/// takes the record out of the profile. FALSE when there is none.
BOOL CDataRecoveryHandler::ReadOpenDocumentList() {
  CWinApp* pApp = AfxGetApp();
  if (pApp == NULL || m_strRestartIdentifier.IsEmpty()) return FALSE;
  CString strSection = _SectionName();
  int nCount = (int)pApp->GetProfileInt(strSection, _T("Count"), -1);
  if (nCount < 0) return FALSE;
  m_mapDocNameToAutosaveName.RemoveAll();
  m_mapDocNameToRestoreBool.RemoveAll();
  for (int i = 0; i < nCount; i++) {
    CString strEntry;
    strEntry.Format(_T("Document%d"), i);
    CString strName = pApp->GetProfileString(strSection, strEntry);
    strEntry.Format(_T("Autosave%d"), i);
    CString strAutosave = pApp->GetProfileString(strSection, strEntry);
    if (strName.IsEmpty()) continue;
    if (!strAutosave.IsEmpty() && ::GetFileAttributes(strAutosave) == INVALID_FILE_ATTRIBUTES)
      strAutosave.Empty();
    m_mapDocNameToAutosaveName[strName] = strAutosave;
    m_mapDocNameToRestoreBool[strName] = (void*)(INT_PTR)(!strAutosave.IsEmpty());
    if (!strAutosave.IsEmpty()) m_lstAutosavesToDelete.AddTail(strAutosave);
  }
  pApp->WriteProfileString(strSection, NULL, NULL);
  return TRUE;
}

/// Asks the user whether to restore the autosaved versions (all of them
/// or none). A program can ask its own way, or not at all, by overriding
/// this and setting m_mapDocNameToRestoreBool.
void CDataRecoveryHandler::QueryRestoreAutosavedDocuments() {
  CString strList;
  int nAutosaved = 0;
  POSITION pos = m_mapDocNameToRestoreBool.GetStartPosition();
  while (pos != NULL) {
    CString strName;
    void* p;
    m_mapDocNameToRestoreBool.GetNextAssoc(pos, strName, p);
    if (p == NULL) continue;
    strList += _T("\n  ") + strName;
    nAutosaved++;
  }
  if (nAutosaved == 0) return;
  CString strPrompt = _T("The program closed with changes that were not saved. ")
                      _T("Restore the autosaved versions of these documents?\n") + strList;
  BOOL bRestore = AfxMessageBox(strPrompt, MB_YESNO | MB_ICONQUESTION) == IDYES;
  if (bRestore) return;
  pos = m_mapDocNameToRestoreBool.GetStartPosition();
  while (pos != NULL) {
    CString strName;
    void* p;
    m_mapDocNameToRestoreBool.GetNextAssoc(pos, strName, p);
    m_mapDocNameToRestoreBool[strName] = NULL;
  }
}

/// Opens the autosaved versions picked for restoring, under their
/// documents' names and with "[Recovered]" in the title, changed. TRUE
/// when one was opened.
BOOL CDataRecoveryHandler::RestoreAutosavedDocuments() {
  CWinApp* pApp = AfxGetApp();
  if (pApp == NULL) return FALSE;
  BOOL bOpened = FALSE;
  CStringArray arrNames;
  POSITION pos = m_mapDocNameToRestoreBool.GetStartPosition();
  while (pos != NULL) {
    CString strName;
    void* p;
    m_mapDocNameToRestoreBool.GetNextAssoc(pos, strName, p);
    if (p != NULL) arrNames.Add(strName);
  }
  m_bRestoringPreviousOpenDocs = TRUE;
  for (INT_PTR i = 0; i < arrNames.GetSize(); i++) {
    CString strName = arrNames[i];
    CString strAutosave;
    if (!m_mapDocNameToAutosaveName.Lookup(strName, strAutosave) || strAutosave.IsEmpty()) continue;
    CDocument* pDoc = pApp->OpenDocumentFile(strAutosave, FALSE);
    if (pDoc == NULL) {
      m_mapDocNameToRestoreBool[strName] = NULL;  // reopen the saved one
      continue;
    }
    // The document is its own again: its path (or none), its title.
    RemoveDocumentInfo(pDoc);
    if (_AfxIsPathName(strName)) {
      pDoc->SetPathName(strName, FALSE);
    } else {
      pDoc->ClearPathName();
      pDoc->SetTitle(strName);
    }
    pDoc->SetTitle(GetRecoveredDocumentTitle(pDoc->GetTitle()));
    pDoc->SetModifiedFlag(TRUE);
    m_mapDocNameToDocumentPtr[strName] = pDoc;
    m_mapDocNameToAutosaveName[strName] = CString();
    DeleteAutosavedFile(strAutosave);
    bOpened = TRUE;
  }
  m_bRestoringPreviousOpenDocs = FALSE;
  return bOpened;
}

/// Opens the documents of the last run that were not restored from their
/// autosaved versions: those with a path that is still there. TRUE when
/// one was opened.
BOOL CDataRecoveryHandler::ReopenPreviousDocuments() {
  CWinApp* pApp = AfxGetApp();
  if (pApp == NULL) return FALSE;
  BOOL bOpened = FALSE;
  CStringArray arrNames;
  POSITION pos = m_mapDocNameToAutosaveName.GetStartPosition();
  while (pos != NULL) {
    CString strName, strAutosave;
    m_mapDocNameToAutosaveName.GetNextAssoc(pos, strName, strAutosave);
    void* p = NULL;
    if (m_mapDocNameToDocumentPtr.Lookup(strName, p)) continue;  // restored
    arrNames.Add(strName);
  }
  for (INT_PTR i = 0; i < arrNames.GetSize(); i++) {
    m_mapDocNameToAutosaveName.RemoveKey(arrNames[i]);
    if (!_AfxIsPathName(arrNames[i]) || ::GetFileAttributes(arrNames[i]) == INVALID_FILE_ATTRIBUTES)
      continue;
    if (pApp->OpenDocumentFile(arrNames[i]) != NULL) bOpened = TRUE;
  }
  return bOpened;
}

CString CDataRecoveryHandler::GetRecoveredDocumentTitle(const CString& strDocumentTitle) const {
  return strDocumentTitle + _afxRecoveredSuffix;
}

/// The document's title without "[Recovered]".
CString CDataRecoveryHandler::GetNormalDocumentTitle(CDocument* pDocument) {
  if (pDocument == NULL) return CString();
  CString strTitle = pDocument->GetTitle();
  int nSuffix = lstrlen(_afxRecoveredSuffix);
  if (strTitle.GetLength() >= nSuffix && strTitle.Right(nSuffix) == _afxRecoveredSuffix)
    strTitle = strTitle.Left(strTitle.GetLength() - nSuffix);
  return strTitle;
}
