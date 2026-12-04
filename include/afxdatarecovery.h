// afxdatarecovery.h - CDataRecoveryHandler (MFC 10): the restart
// manager's side of the documents. It keeps a record of the open
// documents, saves the changed ones to autosave files (at an interval,
// when the restart manager closes the program, and when the program
// fails), and when the program starts again with
// /RestartByRestartManager:<id> it opens the documents again, the
// autosaved versions if the user wants them.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXDATARECOVERY_H__
#define __AFXDATARECOVERY_H__

#ifndef __AFXWIN_H__
#include <afxwin.h>
#endif

class CDataRecoveryHandler : public CObject {
  DECLARE_DYNAMIC(CDataRecoveryHandler)
public:
  CDataRecoveryHandler(DWORD dwRestartManagerSupportFlags, int nAutosaveInterval);
  virtual ~CDataRecoveryHandler();

  // Sets up the autosave folder and starts the autosave timer.
  virtual BOOL Initialize();

  // The record of the open documents, kept up by CDocument::OnDocumentEvent.
  virtual BOOL CreateDocumentInfo(CDocument* pDocument);
  virtual BOOL UpdateDocumentInfo(CDocument* pDocument);
  virtual BOOL RemoveDocumentInfo(CDocument* pDocument);

  // Saving the changed documents to their autosave files.
  virtual BOOL AutosaveDocumentInfo(CDocument* pDocument, BOOL bResetModifiedFlag = TRUE);
  virtual BOOL AutosaveAllDocumentInfo();
  virtual BOOL DeleteAutosavedFile(const CString& strAutosavedFile);
  virtual BOOL DeleteAllAutosavedFiles();
  virtual CString GenerateAutosaveFileName(const CString& strDocumentName) const;

  // The list of open documents, kept in the application's profile
  // (section RestartManager\<restart identifier>) for the next run.
  virtual BOOL SaveOpenDocumentList();
  virtual BOOL ReadOpenDocumentList();

  // After a restart: which autosaved documents to restore (by default the
  // user is asked), restoring them, and reopening the others.
  virtual void QueryRestoreAutosavedDocuments();
  virtual BOOL RestoreAutosavedDocuments();
  virtual BOOL ReopenPreviousDocuments();

  // The document's name in the list: its path, or its title before it
  // has one.
  virtual CString GetDocumentListName(CDocument* pDocument) const;
  virtual CString GetNormalDocumentTitle(CDocument* pDocument);
  virtual CString GetRecoveredDocumentTitle(const CString& strDocumentTitle) const;

  virtual int GetAutosaveInterval() const { return m_nAutosaveInterval; }
  virtual void SetAutosaveInterval(int nAutosaveInterval);
  virtual CString GetAutosavePath() const { return m_strAutosavePath; }
  virtual void SetAutosavePath(const CString& strAutosavePath);
  virtual CString GetRestartIdentifier() const { return m_strRestartIdentifier; }
  virtual void SetRestartIdentifier(const CString& strRestartIdentifier);
  virtual BOOL GetSaveDocumentInfoOnIdle() const { return m_bSaveDocumentInfoOnIdle; }
  virtual void SetSaveDocumentInfoOnIdle(BOOL bSaveOnIdle) { m_bSaveDocumentInfoOnIdle = bSaveOnIdle; }
  virtual BOOL GetShutdownByRestartManager() const { return m_bShutdownByRestartManager; }
  virtual void SetShutdownByRestartManager(BOOL bShutdownByRestartManager) {
    m_bShutdownByRestartManager = bShutdownByRestartManager;
  }

protected:
  // The list name the document was recorded under, or empty.
  CString _FindDocument(CDocument* pDocument) const;
  CString _SectionName() const;
  void _StartTimer();
  void _StopTimer();
  static void CALLBACK _AutosaveTimer(HWND hWnd, UINT nMsg, UINT_PTR nIDEvent, DWORD dwTime);

  CMapStringToPtr m_mapDocNameToDocumentPtr;     // the open documents
  CMapStringToString m_mapDocNameToAutosaveName;  // their autosave files
  CMapStringToPtr m_mapDocNameToRestoreBool;      // after a restart: restore it?
  CStringList m_lstAutosavesToDelete;             // autosaves read back and not restored
  CString m_strAutosavePath;
  CString m_strAutosavePathRestart;
  CString m_strRestartIdentifier;
  BOOL m_bSaveDocumentInfoOnIdle;
  BOOL m_bShutdownByRestartManager;
  BOOL m_bRestoringPreviousOpenDocs;
  DWORD m_dwRestartManagerSupportFlags;
  int m_nAutosaveInterval;
  UINT_PTR m_nTimerID;
};

#endif  // __AFXDATARECOVERY_H__
