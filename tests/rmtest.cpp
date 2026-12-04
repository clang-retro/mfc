// rmtest.cpp - the restart manager and application recovery (MFC 10):
// the /RestartByRestartManager:<id> command line, registering with the
// restart manager, CDataRecoveryHandler keeping the record of the open
// documents (CDocument::OnDocumentEvent), autosaving a changed document
// without changing it, the restart manager closing the program
// (WM_QUERYENDSESSION with ENDSESSION_CLOSEAPP: no questions, the list
// and the autosave files kept), and the next run (ProcessShellCommand
// with RestartByRestartManager) restoring the autosaved document as
// "[Recovered]" and reopening the saved one. Then a run that ends
// normally leaves nothing behind.
#include <afxwin.h>
#include "rmtest.h"
#include "testutil.h"

class CNoteDoc : public CDocument {
  DECLARE_DYNCREATE(CNoteDoc)
public:
  CString m_strText;
  virtual BOOL OnNewDocument() {
    if (!CDocument::OnNewDocument()) return FALSE;
    m_strText = _T("new");
    return TRUE;
  }
  virtual void Serialize(CArchive& ar) {
    if (ar.IsStoring())
      ar << m_strText;
    else
      ar >> m_strText;
  }
};
IMPLEMENT_DYNCREATE(CNoteDoc, CDocument)

class CNoteView : public CView {
  DECLARE_DYNCREATE(CNoteView)
public:
  virtual void OnDraw(CDC*) {}
};
IMPLEMENT_DYNCREATE(CNoteView, CView)

// A handler that counts what it is told, and answers the restore
// question itself (yes) instead of asking.
class CTestHandler : public CDataRecoveryHandler {
public:
  int m_nCreate, m_nUpdate, m_nRemove, m_nQuery;
  CTestHandler(DWORD dwFlags, int nInterval)
      : CDataRecoveryHandler(dwFlags, nInterval), m_nCreate(0), m_nUpdate(0), m_nRemove(0),
        m_nQuery(0) {}
  virtual BOOL CreateDocumentInfo(CDocument* pDocument) {
    m_nCreate++;
    return CDataRecoveryHandler::CreateDocumentInfo(pDocument);
  }
  virtual BOOL UpdateDocumentInfo(CDocument* pDocument) {
    m_nUpdate++;
    return CDataRecoveryHandler::UpdateDocumentInfo(pDocument);
  }
  virtual BOOL RemoveDocumentInfo(CDocument* pDocument) {
    m_nRemove++;
    return CDataRecoveryHandler::RemoveDocumentInfo(pDocument);
  }
  virtual void QueryRestoreAutosavedDocuments() { m_nQuery++; }  // restore them all
  CString AutosaveOf(const CString& strName) {
    CString str;
    m_mapDocNameToAutosaveName.Lookup(strName, str);
    return str;
  }
  int DocCount() const { return (int)m_mapDocNameToDocumentPtr.GetCount(); }
};

static BOOL FileExists(LPCTSTR lpsz) {
  return ::GetFileAttributes(lpsz) != INVALID_FILE_ATTRIBUTES;
}

class CRmApp : public CWinApp {
public:
  CRmApp() {
    m_dwRestartManagerSupportFlags = AFX_RESTART_MANAGER_SUPPORT_ALL_ASPECTS;
    m_nAutosaveInterval = 60 * 60 * 1000;
  }
  virtual CDataRecoveryHandler* GetDataRecoveryHandler() {
    if (m_pDataRecoveryHandler == NULL && (SupportsRestartManager() || SupportsApplicationRecovery())) {
      m_pDataRecoveryHandler =
          new CTestHandler(m_dwRestartManagerSupportFlags, m_nAutosaveInterval);
      m_pDataRecoveryHandler->Initialize();
      m_pDataRecoveryHandler->SetAutosavePath(m_strDir);
    }
    return m_pDataRecoveryHandler;
  }
  CTestHandler* Handler() { return (CTestHandler*)GetDataRecoveryHandler(); }

  CString m_strDir;  // the test's folder: documents and autosave files
  CNoteDoc* FindDoc(LPCTSTR lpszTitlePrefix) {
    POSITION posT = GetFirstDocTemplatePosition();
    while (posT != NULL) {
      CDocTemplate* pTemplate = GetNextDocTemplate(posT);
      POSITION pos = pTemplate->GetFirstDocPosition();
      while (pos != NULL) {
        CDocument* pDoc = pTemplate->GetNextDoc(pos);
        if (pDoc->GetTitle().Left(lstrlen(lpszTitlePrefix)) == lpszTitlePrefix) return (CNoteDoc*)pDoc;
      }
    }
    return NULL;
  }
  int DocCount() {
    int n = 0;
    POSITION posT = GetFirstDocTemplatePosition();
    while (posT != NULL) {
      CDocTemplate* pTemplate = GetNextDocTemplate(posT);
      POSITION pos = pTemplate->GetFirstDocPosition();
      while (pos != NULL) {
        pTemplate->GetNextDoc(pos);
        n++;
      }
    }
    return n;
  }

  void TestCommandLine() {
    TestLog("command line...");
    CCommandLineInfo info;
    info.ParseParam(_T("RestartByRestartManager:1234-ABCD"), TRUE, TRUE);
    CHECK(info.m_nShellCommand == CCommandLineInfo::RestartByRestartManager);
    CHECK(info.m_strRestartIdentifier == _T("1234-ABCD"));
    CCommandLineInfo info2;
    info2.ParseParam(_T("file.rmn"), FALSE, TRUE);
    CHECK(info2.m_nShellCommand == CCommandLineInfo::FileOpen);
    CHECK(info2.m_strRestartIdentifier.IsEmpty());

    CHECK(SupportsRestartManager() && SupportsApplicationRecovery());
    CHECK(SupportsAutosaveAtInterval() && SupportsAutosaveAtRestart());
    CHECK(ReopenPreviousFilesAtRestart() && RestoreAutosavedFilesAtRestart());
    CHECK((AFX_RESTART_MANAGER_SUPPORT_NO_AUTOSAVE & AFX_RESTART_MANAGER_AUTOSAVE_AT_INTERVAL) == 0);
  }

  // The first run: a document never saved and changed, a saved one.
  void TestFirstRun(CString& strID) {
    TestLog("first run...");
    CCommandLineInfo cmdInfo;  // a plain start: a new document
    CHECK(ProcessShellCommand(cmdInfo));
    CTestHandler* pHandler = Handler();
    CHECK(pHandler != NULL && m_pDataRecoveryHandler == pHandler);
    strID = pHandler->GetRestartIdentifier();
    CHECK(strID.GetLength() == 36);  // a new GUID
    CHECK(pHandler->m_nCreate == 1);
    CNoteDoc* pNew = FindDoc(_T("Note"));
    CHECK(pNew != NULL);
    if (pNew == NULL) return;
    CString strNewName = pNew->GetTitle();
    CHECK(pHandler->GetDocumentListName(pNew) == strNewName);

    // A second document, saved under a name.
    OnFileNew();
    CHECK(pHandler->m_nCreate == 2);
    CNoteDoc* pSaved = (CNoteDoc*)((CMDIFrameWnd*)m_pMainWnd)->MDIGetActive()->GetActiveDocument();
    CHECK(pSaved != NULL && pSaved != pNew);
    CString strPath = m_strDir + _T("saved.rmn");
    pSaved->m_strText = _T("saved text");
    CHECK(pSaved->DoSave(strPath));
    CHECK(pHandler->m_nUpdate == 1);
    CHECK(pHandler->GetDocumentListName(pSaved).CompareNoCase(strPath) == 0);

    // Autosaving: only the changed document; it stays changed and
    // untitled.
    pNew->m_strText = _T("unsaved work");
    pNew->SetModifiedFlag();
    CHECK(pHandler->AutosaveAllDocumentInfo());
    CString strAutosave = pHandler->AutosaveOf(strNewName);
    TestLog("autosave: %s", (LPCSTR)CStringA(strAutosave));
    CHECK(!strAutosave.IsEmpty() && FileExists(strAutosave));
    CHECK(strAutosave.Right(4) == _T(".rmn"));  // the template's extension
    CHECK(strAutosave.Find(strID.Left(8)) >= 0);
    CHECK(pNew->IsModified() && pNew->GetPathName().IsEmpty());
    CHECK(pHandler->AutosaveOf(pHandler->GetDocumentListName(pSaved)).IsEmpty());

    // The restart manager closes the program: no questions (a changed
    // document would ask), the list and the autosave file are kept.
    TestLog("closed by the restart manager...");
    LRESULT lResult = m_pMainWnd->SendMessage(WM_QUERYENDSESSION, 0, 0x00000001 /*ENDSESSION_CLOSEAPP*/);
    CHECK(lResult == TRUE);
    CHECK(pHandler->GetShutdownByRestartManager());
    CString strSection = _T("RestartManager\\") + strID;
    CHECK(GetProfileInt(strSection, _T("Count"), -1) == 2);
    CloseAllDocuments(TRUE);
    CHECK(DocCount() == 0);
    CHECK(pHandler->m_nRemove == 2);
    CHECK(FileExists(strAutosave));
    m_strAutosave = strAutosave;
    m_strNewName = strNewName;
    m_strSavedPath = strPath;

    // The run ends: the handler goes, keeping the record.
    delete m_pDataRecoveryHandler;
    m_pDataRecoveryHandler = NULL;
    CHECK(GetProfileInt(strSection, _T("Count"), -1) == 2);
    CHECK(FileExists(strAutosave));
  }

  // The next run, started by the restart manager.
  void TestRestart(const CString& strID) {
    TestLog("restart...");
    CCommandLineInfo cmdInfo;
    CString strParam = _T("RestartByRestartManager:") + strID;
    cmdInfo.ParseParam(strParam, TRUE, TRUE);
    CHECK(ProcessShellCommand(cmdInfo));
    CTestHandler* pHandler = Handler();
    CHECK(pHandler->GetRestartIdentifier() == strID);  // the same run's
    CHECK(pHandler->m_nQuery == 1);
    CHECK(DocCount() == 2);  // restored and reopened, no new one

    CNoteDoc* pRestored = FindDoc(m_strNewName);
    CHECK(pRestored != NULL);
    if (pRestored != NULL) {
      CHECK(pRestored->GetTitle() == m_strNewName + _T(" [Recovered]"));
      CHECK(pHandler->GetNormalDocumentTitle(pRestored) == m_strNewName);
      CHECK(pRestored->m_strText == _T("unsaved work"));
      CHECK(pRestored->IsModified());
      CHECK(pRestored->GetPathName().IsEmpty());
    }
    CNoteDoc* pSaved = FindDoc(_T("saved"));
    CHECK(pSaved != NULL);
    if (pSaved != NULL) {
      CHECK(pSaved->GetPathName().CompareNoCase(m_strSavedPath) == 0);
      CHECK(pSaved->m_strText == _T("saved text"));
      CHECK(!pSaved->IsModified());
    }
    CHECK(!FileExists(m_strAutosave));  // read back
    CHECK(GetProfileInt(_T("RestartManager\\") + strID, _T("Count"), -1) == -1);
    CHECK(pHandler->DocCount() == 2);

    // This run ends normally: no record and no autosave file is left.
    if (pRestored != NULL) {
      CHECK(pHandler->AutosaveDocumentInfo(pRestored));
      m_strAutosave = pHandler->AutosaveOf(m_strNewName);
      CHECK(FileExists(m_strAutosave));
    }
    CHECK(pHandler->SaveOpenDocumentList());
    CHECK(GetProfileInt(_T("RestartManager\\") + strID, _T("Count"), -1) == 2);
    CloseAllDocuments(TRUE);
    CHECK(!FileExists(m_strAutosave));
    delete m_pDataRecoveryHandler;
    m_pDataRecoveryHandler = NULL;
    CHECK(GetProfileInt(_T("RestartManager\\") + strID, _T("Count"), -1) == -1);
  }

  // A restart with nothing recorded: a new document instead.
  void TestEmptyRestart() {
    TestLog("restart with no record...");
    CCommandLineInfo cmdInfo;
    cmdInfo.ParseParam(_T("RestartByRestartManager:00000000-NONE"), TRUE, TRUE);
    CHECK(ProcessShellCommand(cmdInfo));
    CHECK(DocCount() == 1);
    CloseAllDocuments(TRUE);
    delete m_pDataRecoveryHandler;
    m_pDataRecoveryHandler = NULL;
  }

  CString m_strAutosave, m_strNewName, m_strSavedPath;

  virtual BOOL InitInstance() {
    TestOpenLog(_T("rmtest.log"));
    SetRegistryKey(_T("clang-retro MFC tests"));
    m_strDir = TestOutPath(_T(""));
    AddDocTemplate(new CMultiDocTemplate(IDR_NOTETYPE, RUNTIME_CLASS(CNoteDoc),
                                         RUNTIME_CLASS(CMDIChildWnd), RUNTIME_CLASS(CNoteView)));
    CMDIFrameWnd* pFrame = new CMDIFrameWnd;
    if (!pFrame->LoadFrame(IDR_MAINFRAME)) {
      TestLog("LoadFrame failed");
      g_nFailures++;
      return FALSE;
    }
    m_pMainWnd = pFrame;
    pFrame->ShowWindow(SW_SHOW);

    TestCommandLine();
    CString strID;
    TestFirstRun(strID);
    if (!strID.IsEmpty()) TestRestart(strID);
    TestEmptyRestart();
    ::DeleteFile(m_strSavedPath);

    pFrame->DestroyWindow();
    m_pMainWnd = NULL;
    return FALSE;
  }
  virtual int ExitInstance() {
    CWinApp::ExitInstance();
    return TestFinish();
  }
};

CRmApp theApp;
