// oledlg.h - the OLE common dialogs: Insert Object, Paste Special, Edit
// Links, Change Icon, Convert and Busy, and the verb menu helper.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef _WINPORT_OLEDLG_H
#define _WINPORT_OLEDLG_H

#include <windows.h>
#include <ole2.h>
#include <commdlg.h>
#include <prsht.h>

typedef UINT(CALLBACK* LPFNOLEUIHOOK)(HWND, UINT, WPARAM, LPARAM);

// Results
#define OLEUI_FALSE 0
#define OLEUI_SUCCESS 1
#define OLEUI_OK 1
#define OLEUI_CANCEL 2
#define OLEUI_ERR_STANDARDMIN 100
#define OLEUI_ERR_OLEMEMALLOC 100
#define OLEUI_ERR_STRUCTURENULL 101
#define OLEUI_ERR_STRUCTUREINVALID 102
#define OLEUI_ERR_CBSTRUCTINCORRECT 103
#define OLEUI_ERR_HWNDOWNERINVALID 104
#define OLEUI_ERR_LPSZCAPTIONINVALID 105
#define OLEUI_ERR_LPFNHOOKINVALID 106
#define OLEUI_ERR_HINSTANCEINVALID 107
#define OLEUI_ERR_LPSZTEMPLATEINVALID 108
#define OLEUI_ERR_HRESOURCEINVALID 109
#define OLEUI_ERR_FINDTEMPLATEFAILURE 110
#define OLEUI_ERR_LOADTEMPLATEFAILURE 111
#define OLEUI_ERR_DIALOGFAILURE 112
#define OLEUI_ERR_LOCALMEMALLOC 113
#define OLEUI_ERR_GLOBALMEMALLOC 114
#define OLEUI_ERR_LOADSTRING 115
#define OLEUI_ERR_STANDARDMAX 116
#define OLEUI_BZERR_HTASKINVALID (OLEUI_ERR_STANDARDMAX + 0)
#define OLEUI_BZ_SWITCHTOSELECTED (OLEUI_ERR_STANDARDMAX + 1)
#define OLEUI_BZ_RETRYSELECTED (OLEUI_ERR_STANDARDMAX + 2)
#define OLEUI_BZ_CALLUNBLOCKED (OLEUI_ERR_STANDARDMAX + 3)

// Insert Object
#define IOF_SHOWHELP 0x00000001L
#define IOF_SELECTCREATENEW 0x00000002L
#define IOF_SELECTCREATEFROMFILE 0x00000004L
#define IOF_CHECKLINK 0x00000008L
#define IOF_CHECKDISPLAYASICON 0x00000010L
#define IOF_CREATENEWOBJECT 0x00000020L
#define IOF_CREATEFILEOBJECT 0x00000040L
#define IOF_CREATELINKOBJECT 0x00000080L
#define IOF_DISABLELINK 0x00000100L
#define IOF_VERIFYSERVERSEXIST 0x00000200L
#define IOF_DISABLEDISPLAYASICON 0x00000400L
#define IOF_HIDECHANGEICON 0x00000800L
#define IOF_SHOWINSERTCONTROL 0x00001000L
#define IOF_SELECTCREATECONTROL 0x00002000L

// Paste Special
#define PSF_SHOWHELP 0x00000001L
#define PSF_SELECTPASTE 0x00000002L
#define PSF_SELECTPASTELINK 0x00000004L
#define PSF_CHECKDISPLAYASICON 0x00000008L
#define PSF_DISABLEDISPLAYASICON 0x00000010L
#define PSF_HIDECHANGEICON 0x00000020L
#define PSF_STAYONCLIPBOARDCHANGE 0x00000040L
#define PSF_NOREFRESHDATAOBJECT 0x00000080L
#define OLEUIPASTE_PASTEONLY 0
#define OLEUIPASTE_LINKTYPE1 1
#define OLEUIPASTE_LINKTYPE2 2
#define OLEUIPASTE_LINKTYPE3 4
#define OLEUIPASTE_LINKTYPE4 8
#define OLEUIPASTE_LINKTYPE5 16
#define OLEUIPASTE_LINKTYPE6 32
#define OLEUIPASTE_LINKTYPE7 64
#define OLEUIPASTE_LINKTYPE8 128
#define OLEUIPASTE_PASTE 512
#define OLEUIPASTE_LINKANYTYPE 1024
#define OLEUIPASTE_ENABLEICON 2048

// Edit Links
#define ELF_SHOWHELP 0x00000001L
#define ELF_DISABLEUPDATENOW 0x00000002L
#define ELF_DISABLEOPENSOURCE 0x00000004L
#define ELF_DISABLECHANGESOURCE 0x00000008L
#define ELF_DISABLECANCELLINK 0x00000010L

// Change Icon
#define CIF_SHOWHELP 0x00000001L
#define CIF_SELECTCURRENT 0x00000002L
#define CIF_SELECTDEFAULT 0x00000004L
#define CIF_SELECTFROMFILE 0x00000008L
#define CIF_USEICONEXE 0x00000010L

// Convert
#define CF_SHOWHELPBUTTON 0x00000001L
#define CF_SETCONVERTDEFAULT 0x00000002L
#define CF_SETACTIVATEDEFAULT 0x00000004L
#define CF_SELECTCONVERTTO 0x00000008L
#define CF_SELECTACTIVATEAS 0x00000010L
#define CF_DISABLEDISPLAYASICON 0x00000020L
#define CF_DISABLEACTIVATEAS 0x00000040L
#define CF_HIDECHANGEICON 0x00000080L
#define CF_CONVERTONLY 0x00000100L

// Busy
#define BZ_DISABLECANCELBUTTON 0x00000001L
#define BZ_DISABLESWITCHTOBUTTON 0x00000002L
#define BZ_DISABLERETRYBUTTON 0x00000004L
#define BZ_NOTRESPONDINGDIALOG 0x00000008L

typedef struct tagOLEUIPASTEENTRYA {
  FORMATETC fmtetc;
  LPCSTR lpstrFormatName;
  LPCSTR lpstrResultText;
  DWORD dwFlags;
  DWORD dwScratchSpace;
} OLEUIPASTEENTRYA, *POLEUIPASTEENTRYA, *LPOLEUIPASTEENTRYA;

#ifdef __cplusplus
interface IOleUILinkContainerA : public IUnknown {
  STDMETHOD_(DWORD, GetNextLink)(DWORD dwLink) = 0;
  STDMETHOD(SetLinkUpdateOptions)(DWORD dwLink, DWORD dwUpdateOpt) = 0;
  STDMETHOD(GetLinkUpdateOptions)(DWORD dwLink, DWORD* lpdwUpdateOpt) = 0;
  STDMETHOD(SetLinkSource)(DWORD dwLink, LPSTR lpszDisplayName, ULONG lenFileName, ULONG* pchEaten,
                           BOOL fValidateSource) = 0;
  STDMETHOD(GetLinkSource)(DWORD dwLink, LPSTR* lplpszDisplayName, ULONG* lplenFileName,
                           LPSTR* lplpszFullLinkType, LPSTR* lplpszShortLinkType, BOOL* lpfSourceAvailable,
                           BOOL* lpfIsSelected) = 0;
  STDMETHOD(OpenLinkSource)(DWORD dwLink) = 0;
  STDMETHOD(UpdateLink)(DWORD dwLink, BOOL fErrorMessage, BOOL fReserved) = 0;
  STDMETHOD(CancelLink)(DWORD dwLink) = 0;
};
#else
typedef struct IOleUILinkContainerA IOleUILinkContainerA;
#endif
typedef IOleUILinkContainerA* LPOLEUILINKCONTAINERA;

typedef struct tagOLEUIINSERTOBJECTA {
  DWORD cbStruct;
  DWORD dwFlags;
  HWND hWndOwner;
  LPCSTR lpszCaption;
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  HINSTANCE hInstance;
  LPCSTR lpszTemplate;
  HRSRC hResource;
  CLSID clsid;
  LPSTR lpszFile;
  UINT cchFile;
  UINT cClsidExclude;
  LPCLSID lpClsidExclude;
  IID iid;
  DWORD oleRender;
  LPFORMATETC lpFormatEtc;
  LPOLECLIENTSITE lpIOleClientSite;
  LPSTORAGE lpIStorage;
  LPVOID* ppvObj;
  SCODE sc;
  HGLOBAL hMetaPict;
} OLEUIINSERTOBJECTA, *POLEUIINSERTOBJECTA, *LPOLEUIINSERTOBJECTA;

typedef struct tagOLEUIPASTESPECIALA {
  DWORD cbStruct;
  DWORD dwFlags;
  HWND hWndOwner;
  LPCSTR lpszCaption;
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  HINSTANCE hInstance;
  LPCSTR lpszTemplate;
  HRSRC hResource;
  LPDATAOBJECT lpSrcDataObj;
  LPOLEUIPASTEENTRYA arrPasteEntries;
  int cPasteEntries;
  UINT* arrLinkTypes;
  int cLinkTypes;
  UINT cClsidExclude;
  LPCLSID lpClsidExclude;
  int nSelectedIndex;
  BOOL fLink;
  HGLOBAL hMetaPict;
  SIZEL sizel;
} OLEUIPASTESPECIALA, *POLEUIPASTESPECIALA, *LPOLEUIPASTESPECIALA;

typedef struct tagOLEUIEDITLINKSA {
  DWORD cbStruct;
  DWORD dwFlags;
  HWND hWndOwner;
  LPCSTR lpszCaption;
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  HINSTANCE hInstance;
  LPCSTR lpszTemplate;
  HRSRC hResource;
  LPOLEUILINKCONTAINERA lpOleUILinkContainer;
} OLEUIEDITLINKSA, *POLEUIEDITLINKSA, *LPOLEUIEDITLINKSA;

typedef struct tagOLEUICHANGEICONA {
  DWORD cbStruct;
  DWORD dwFlags;
  HWND hWndOwner;
  LPCSTR lpszCaption;
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  HINSTANCE hInstance;
  LPCSTR lpszTemplate;
  HRSRC hResource;
  HGLOBAL hMetaPict;
  CLSID clsid;
  CHAR szIconExe[MAX_PATH];
  int cchIconExe;
} OLEUICHANGEICONA, *POLEUICHANGEICONA, *LPOLEUICHANGEICONA;

typedef struct tagOLEUICONVERTA {
  DWORD cbStruct;
  DWORD dwFlags;
  HWND hWndOwner;
  LPCSTR lpszCaption;
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  HINSTANCE hInstance;
  LPCSTR lpszTemplate;
  HRSRC hResource;
  CLSID clsid;
  CLSID clsidConvertDefault;
  CLSID clsidActivateDefault;
  CLSID clsidNew;
  DWORD dvAspect;
  WORD wFormat;
  BOOL fIsLinkedObject;
  HGLOBAL hMetaPict;
  LPSTR lpszUserType;
  BOOL fObjectsIconChanged;
  LPSTR lpszDefLabel;
  UINT cClsidExclude;
  LPCLSID lpClsidExclude;
} OLEUICONVERTA, *POLEUICONVERTA, *LPOLEUICONVERTA;

typedef struct tagOLEUIBUSYA {
  DWORD cbStruct;
  DWORD dwFlags;
  HWND hWndOwner;
  LPCSTR lpszCaption;
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  HINSTANCE hInstance;
  LPCSTR lpszTemplate;
  HRSRC hResource;
  HTASK hTask;
  HWND* lphWndDialog;
} OLEUIBUSYA, *POLEUIBUSYA, *LPOLEUIBUSYA;

typedef struct tagOLEUIPASTEENTRYW {
  FORMATETC fmtetc;
  LPCWSTR lpstrFormatName;
  LPCWSTR lpstrResultText;
  DWORD dwFlags;
  DWORD dwScratchSpace;
} OLEUIPASTEENTRYW, *POLEUIPASTEENTRYW, *LPOLEUIPASTEENTRYW;

#ifdef __cplusplus
interface IOleUILinkContainerW : public IUnknown {
  STDMETHOD_(DWORD, GetNextLink)(DWORD dwLink) = 0;
  STDMETHOD(SetLinkUpdateOptions)(DWORD dwLink, DWORD dwUpdateOpt) = 0;
  STDMETHOD(GetLinkUpdateOptions)(DWORD dwLink, DWORD* lpdwUpdateOpt) = 0;
  STDMETHOD(SetLinkSource)(DWORD dwLink, LPWSTR lpszDisplayName, ULONG lenFileName, ULONG* pchEaten,
                           BOOL fValidateSource) = 0;
  STDMETHOD(GetLinkSource)(DWORD dwLink, LPWSTR* lplpszDisplayName, ULONG* lplenFileName,
                           LPWSTR* lplpszFullLinkType, LPWSTR* lplpszShortLinkType, BOOL* lpfSourceAvailable,
                           BOOL* lpfIsSelected) = 0;
  STDMETHOD(OpenLinkSource)(DWORD dwLink) = 0;
  STDMETHOD(UpdateLink)(DWORD dwLink, BOOL fErrorMessage, BOOL fReserved) = 0;
  STDMETHOD(CancelLink)(DWORD dwLink) = 0;
};
#else
typedef struct IOleUILinkContainerW IOleUILinkContainerW;
#endif
typedef IOleUILinkContainerW* LPOLEUILINKCONTAINERW;

typedef struct tagOLEUIINSERTOBJECTW {
  DWORD cbStruct;
  DWORD dwFlags;
  HWND hWndOwner;
  LPCWSTR lpszCaption;
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  HINSTANCE hInstance;
  LPCWSTR lpszTemplate;
  HRSRC hResource;
  CLSID clsid;
  LPWSTR lpszFile;
  UINT cchFile;
  UINT cClsidExclude;
  LPCLSID lpClsidExclude;
  IID iid;
  DWORD oleRender;
  LPFORMATETC lpFormatEtc;
  LPOLECLIENTSITE lpIOleClientSite;
  LPSTORAGE lpIStorage;
  LPVOID* ppvObj;
  SCODE sc;
  HGLOBAL hMetaPict;
} OLEUIINSERTOBJECTW, *POLEUIINSERTOBJECTW, *LPOLEUIINSERTOBJECTW;

typedef struct tagOLEUIPASTESPECIALW {
  DWORD cbStruct;
  DWORD dwFlags;
  HWND hWndOwner;
  LPCWSTR lpszCaption;
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  HINSTANCE hInstance;
  LPCWSTR lpszTemplate;
  HRSRC hResource;
  LPDATAOBJECT lpSrcDataObj;
  LPOLEUIPASTEENTRYW arrPasteEntries;
  int cPasteEntries;
  UINT* arrLinkTypes;
  int cLinkTypes;
  UINT cClsidExclude;
  LPCLSID lpClsidExclude;
  int nSelectedIndex;
  BOOL fLink;
  HGLOBAL hMetaPict;
  SIZEL sizel;
} OLEUIPASTESPECIALW, *POLEUIPASTESPECIALW, *LPOLEUIPASTESPECIALW;

typedef struct tagOLEUIEDITLINKSW {
  DWORD cbStruct;
  DWORD dwFlags;
  HWND hWndOwner;
  LPCWSTR lpszCaption;
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  HINSTANCE hInstance;
  LPCWSTR lpszTemplate;
  HRSRC hResource;
  LPOLEUILINKCONTAINERW lpOleUILinkContainer;
} OLEUIEDITLINKSW, *POLEUIEDITLINKSW, *LPOLEUIEDITLINKSW;

typedef struct tagOLEUICHANGEICONW {
  DWORD cbStruct;
  DWORD dwFlags;
  HWND hWndOwner;
  LPCWSTR lpszCaption;
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  HINSTANCE hInstance;
  LPCWSTR lpszTemplate;
  HRSRC hResource;
  HGLOBAL hMetaPict;
  CLSID clsid;
  WCHAR szIconExe[MAX_PATH];
  int cchIconExe;
} OLEUICHANGEICONW, *POLEUICHANGEICONW, *LPOLEUICHANGEICONW;

typedef struct tagOLEUICONVERTW {
  DWORD cbStruct;
  DWORD dwFlags;
  HWND hWndOwner;
  LPCWSTR lpszCaption;
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  HINSTANCE hInstance;
  LPCWSTR lpszTemplate;
  HRSRC hResource;
  CLSID clsid;
  CLSID clsidConvertDefault;
  CLSID clsidActivateDefault;
  CLSID clsidNew;
  DWORD dvAspect;
  WORD wFormat;
  BOOL fIsLinkedObject;
  HGLOBAL hMetaPict;
  LPWSTR lpszUserType;
  BOOL fObjectsIconChanged;
  LPWSTR lpszDefLabel;
  UINT cClsidExclude;
  LPCLSID lpClsidExclude;
} OLEUICONVERTW, *POLEUICONVERTW, *LPOLEUICONVERTW;

typedef struct tagOLEUIBUSYW {
  DWORD cbStruct;
  DWORD dwFlags;
  HWND hWndOwner;
  LPCWSTR lpszCaption;
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  HINSTANCE hInstance;
  LPCWSTR lpszTemplate;
  HRSRC hResource;
  HTASK hTask;
  HWND* lphWndDialog;
} OLEUIBUSYW, *POLEUIBUSYW, *LPOLEUIBUSYW;

#ifdef __cplusplus
extern "C" {
#endif
UINT WINAPI OleUIInsertObjectA(LPOLEUIINSERTOBJECTA lp);
UINT WINAPI OleUIPasteSpecialA(LPOLEUIPASTESPECIALA lp);
UINT WINAPI OleUIEditLinksA(LPOLEUIEDITLINKSA lp);
UINT WINAPI OleUIChangeIconA(LPOLEUICHANGEICONA lp);
UINT WINAPI OleUIConvertA(LPOLEUICONVERTA lp);
UINT WINAPI OleUIBusyA(LPOLEUIBUSYA lp);
BOOL WINAPI OleUIUpdateLinksA(LPOLEUILINKCONTAINERA lpOleUILinkCntr, HWND hwndParent, LPSTR lpszTitle,
                              int cLinks);
BOOL WINAPI OleUIAddVerbMenuA(LPOLEOBJECT lpOleObj, LPCSTR lpszShortType, HMENU hMenu, UINT uPos, UINT uIDVerbMin,
                               UINT uIDVerbMax, BOOL bAddConvert, UINT idConvert, HMENU* lphMenu);
UINT WINAPI OleUIInsertObjectW(LPOLEUIINSERTOBJECTW lp);
UINT WINAPI OleUIPasteSpecialW(LPOLEUIPASTESPECIALW lp);
UINT WINAPI OleUIEditLinksW(LPOLEUIEDITLINKSW lp);
UINT WINAPI OleUIChangeIconW(LPOLEUICHANGEICONW lp);
UINT WINAPI OleUIConvertW(LPOLEUICONVERTW lp);
UINT WINAPI OleUIBusyW(LPOLEUIBUSYW lp);
BOOL WINAPI OleUIUpdateLinksW(LPOLEUILINKCONTAINERW lpOleUILinkCntr, HWND hwndParent, LPWSTR lpszTitle,
                              int cLinks);
BOOL WINAPI OleUIAddVerbMenuW(LPOLEOBJECT lpOleObj, LPCWSTR lpszShortType, HMENU hMenu, UINT uPos, UINT uIDVerbMin,
                               UINT uIDVerbMax, BOOL bAddConvert, UINT idConvert, HMENU* lphMenu);
#ifdef __cplusplus
}  // extern "C"
#endif

#ifdef UNICODE
#define OLEUIPASTEENTRY OLEUIPASTEENTRYW
#define POLEUIPASTEENTRY POLEUIPASTEENTRYW
#define LPOLEUIPASTEENTRY LPOLEUIPASTEENTRYW
#define IOleUILinkContainer IOleUILinkContainerW
#define LPOLEUILINKCONTAINER LPOLEUILINKCONTAINERW
#define OleUIUpdateLinks OleUIUpdateLinksW
#define OleUIAddVerbMenu OleUIAddVerbMenuW
#define OLEUIINSERTOBJECT OLEUIINSERTOBJECTW
#define POLEUIINSERTOBJECT POLEUIINSERTOBJECTW
#define LPOLEUIINSERTOBJECT LPOLEUIINSERTOBJECTW
#define OLEUIPASTESPECIAL OLEUIPASTESPECIALW
#define POLEUIPASTESPECIAL POLEUIPASTESPECIALW
#define LPOLEUIPASTESPECIAL LPOLEUIPASTESPECIALW
#define OLEUIEDITLINKS OLEUIEDITLINKSW
#define POLEUIEDITLINKS POLEUIEDITLINKSW
#define LPOLEUIEDITLINKS LPOLEUIEDITLINKSW
#define OLEUICHANGEICON OLEUICHANGEICONW
#define POLEUICHANGEICON POLEUICHANGEICONW
#define LPOLEUICHANGEICON LPOLEUICHANGEICONW
#define OLEUICONVERT OLEUICONVERTW
#define POLEUICONVERT POLEUICONVERTW
#define LPOLEUICONVERT LPOLEUICONVERTW
#define OLEUIBUSY OLEUIBUSYW
#define POLEUIBUSY POLEUIBUSYW
#define LPOLEUIBUSY LPOLEUIBUSYW
#define OleUIInsertObject OleUIInsertObjectW
#define OleUIPasteSpecial OleUIPasteSpecialW
#define OleUIEditLinks OleUIEditLinksW
#define OleUIChangeIcon OleUIChangeIconW
#define OleUIConvert OleUIConvertW
#define OleUIBusy OleUIBusyW
#else
#define OLEUIPASTEENTRY OLEUIPASTEENTRYA
#define POLEUIPASTEENTRY POLEUIPASTEENTRYA
#define LPOLEUIPASTEENTRY LPOLEUIPASTEENTRYA
#define IOleUILinkContainer IOleUILinkContainerA
#define LPOLEUILINKCONTAINER LPOLEUILINKCONTAINERA
#define OleUIUpdateLinks OleUIUpdateLinksA
#define OleUIAddVerbMenu OleUIAddVerbMenuA
#define OLEUIINSERTOBJECT OLEUIINSERTOBJECTA
#define POLEUIINSERTOBJECT POLEUIINSERTOBJECTA
#define LPOLEUIINSERTOBJECT LPOLEUIINSERTOBJECTA
#define OLEUIPASTESPECIAL OLEUIPASTESPECIALA
#define POLEUIPASTESPECIAL POLEUIPASTESPECIALA
#define LPOLEUIPASTESPECIAL LPOLEUIPASTESPECIALA
#define OLEUIEDITLINKS OLEUIEDITLINKSA
#define POLEUIEDITLINKS POLEUIEDITLINKSA
#define LPOLEUIEDITLINKS LPOLEUIEDITLINKSA
#define OLEUICHANGEICON OLEUICHANGEICONA
#define POLEUICHANGEICON POLEUICHANGEICONA
#define LPOLEUICHANGEICON LPOLEUICHANGEICONA
#define OLEUICONVERT OLEUICONVERTA
#define POLEUICONVERT POLEUICONVERTA
#define LPOLEUICONVERT LPOLEUICONVERTA
#define OLEUIBUSY OLEUIBUSYA
#define POLEUIBUSY POLEUIBUSYA
#define LPOLEUIBUSY LPOLEUIBUSYA
#define OleUIInsertObject OleUIInsertObjectA
#define OleUIPasteSpecial OleUIPasteSpecialA
#define OleUIEditLinks OleUIEditLinksA
#define OleUIChangeIcon OleUIChangeIconA
#define OleUIConvert OleUIConvertA
#define OleUIBusy OleUIBusyA
#endif

// Change Source and Object Properties
#define CSF_SHOWHELP 0x00000001L
#define CSF_VALIDSOURCE 0x00000002L
#define CSF_ONLYGETSOURCE 0x00000004L
#define CSF_EXPLORER 0x00000008L
#define OPF_OBJECTISLINK 0x00000001L
#define OPF_NOFILLDEFAULT 0x00000002L
#define OPF_SHOWHELP 0x00000004L
#define OPF_DISABLECONVERT 0x00000008L
#define VPF_SELECTRELATIVE 0x00000001L
#define VPF_DISABLERELATIVE 0x00000002L
#define VPF_DISABLESCALE 0x00000004L

#ifdef __cplusplus
interface IOleUILinkInfoA : public IOleUILinkContainerA {
  STDMETHOD(GetLastUpdate)(DWORD dwLink, FILETIME* lpLastUpdate) = 0;
};
#else
typedef struct IOleUILinkInfoA IOleUILinkInfoA;
#endif
typedef IOleUILinkInfoA* LPOLEUILINKINFOA;
#ifdef __cplusplus
interface IOleUIObjInfoA : public IUnknown {
  STDMETHOD(GetObjectInfo)(DWORD dwObject, DWORD* lpdwObjSize, LPSTR* lplpszLabel, LPSTR* lplpszType,
                           LPSTR* lplpszShortType, LPSTR* lplpszLocation) = 0;
  STDMETHOD(GetConvertInfo)(DWORD dwObject, CLSID* lpClassID, WORD* lpwFormat, CLSID* lpConvertDefaultClassID,
                            LPCLSID* lplpClsidExclude, UINT* lpcClsidExclude) = 0;
  STDMETHOD(ConvertObject)(DWORD dwObject, REFCLSID clsidNew) = 0;
  STDMETHOD(GetViewInfo)(DWORD dwObject, HGLOBAL* phMetaPict, DWORD* pdvAspect, int* pnCurrentScale) = 0;
  STDMETHOD(SetViewInfo)(DWORD dwObject, HGLOBAL hMetaPict, DWORD dvAspect, int nCurrentScale,
                         BOOL bRelativeToOrig) = 0;
};
#else
typedef struct IOleUIObjInfoA IOleUIObjInfoA;
#endif
typedef IOleUIObjInfoA* LPOLEUIOBJINFOA;
typedef struct tagOLEUICHANGESOURCEA {
  DWORD cbStruct;
  DWORD dwFlags;
  HWND hWndOwner;
  LPCSTR lpszCaption;
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  HINSTANCE hInstance;
  LPCSTR lpszTemplate;
  HRSRC hResource;
  OPENFILENAMEA* lpOFN;
  DWORD dwReserved1[4];
  LPOLEUILINKCONTAINERA lpOleUILinkContainer;
  DWORD dwLink;
  LPSTR lpszDisplayName;
  ULONG nFileLength;
  LPSTR lpszFrom;
  LPSTR lpszTo;
} OLEUICHANGESOURCEA, *POLEUICHANGESOURCEA, *LPOLEUICHANGESOURCEA;
struct tagOLEUIOBJECTPROPSA;
typedef struct tagOLEUIGNRLPROPSA {
  DWORD cbStruct;
  DWORD dwFlags;
  DWORD dwReserved1[2];
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  DWORD dwReserved2[3];
  struct tagOLEUIOBJECTPROPSA* lpOP;
} OLEUIGNRLPROPSA, *POLEUIGNRLPROPSA, *LPOLEUIGNRLPROPSA;
typedef struct tagOLEUIVIEWPROPSA {
  DWORD cbStruct;
  DWORD dwFlags;
  DWORD dwReserved1[2];
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  DWORD dwReserved2[3];
  struct tagOLEUIOBJECTPROPSA* lpOP;
  int nScaleMin;
  int nScaleMax;
} OLEUIVIEWPROPSA, *POLEUIVIEWPROPSA, *LPOLEUIVIEWPROPSA;
typedef struct tagOLEUILINKPROPSA {
  DWORD cbStruct;
  DWORD dwFlags;
  DWORD dwReserved1[2];
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  DWORD dwReserved2[3];
  struct tagOLEUIOBJECTPROPSA* lpOP;
} OLEUILINKPROPSA, *POLEUILINKPROPSA, *LPOLEUILINKPROPSA;
typedef struct tagOLEUIOBJECTPROPSA {
  DWORD cbStruct;
  DWORD dwFlags;
  LPPROPSHEETHEADERA lpPS;
  DWORD dwObject;
  LPOLEUIOBJINFOA lpObjInfo;
  DWORD dwLink;
  LPOLEUILINKINFOA lpLinkInfo;
  LPOLEUIGNRLPROPSA lpGP;
  LPOLEUIVIEWPROPSA lpVP;
  LPOLEUILINKPROPSA lpLP;
} OLEUIOBJECTPROPSA, *POLEUIOBJECTPROPSA, *LPOLEUIOBJECTPROPSA;
#ifdef __cplusplus
interface IOleUILinkInfoW : public IOleUILinkContainerW {
  STDMETHOD(GetLastUpdate)(DWORD dwLink, FILETIME* lpLastUpdate) = 0;
};
#else
typedef struct IOleUILinkInfoW IOleUILinkInfoW;
#endif
typedef IOleUILinkInfoW* LPOLEUILINKINFOW;
#ifdef __cplusplus
interface IOleUIObjInfoW : public IUnknown {
  STDMETHOD(GetObjectInfo)(DWORD dwObject, DWORD* lpdwObjSize, LPWSTR* lplpszLabel, LPWSTR* lplpszType,
                           LPWSTR* lplpszShortType, LPWSTR* lplpszLocation) = 0;
  STDMETHOD(GetConvertInfo)(DWORD dwObject, CLSID* lpClassID, WORD* lpwFormat, CLSID* lpConvertDefaultClassID,
                            LPCLSID* lplpClsidExclude, UINT* lpcClsidExclude) = 0;
  STDMETHOD(ConvertObject)(DWORD dwObject, REFCLSID clsidNew) = 0;
  STDMETHOD(GetViewInfo)(DWORD dwObject, HGLOBAL* phMetaPict, DWORD* pdvAspect, int* pnCurrentScale) = 0;
  STDMETHOD(SetViewInfo)(DWORD dwObject, HGLOBAL hMetaPict, DWORD dvAspect, int nCurrentScale,
                         BOOL bRelativeToOrig) = 0;
};
#else
typedef struct IOleUIObjInfoW IOleUIObjInfoW;
#endif
typedef IOleUIObjInfoW* LPOLEUIOBJINFOW;
typedef struct tagOLEUICHANGESOURCEW {
  DWORD cbStruct;
  DWORD dwFlags;
  HWND hWndOwner;
  LPCWSTR lpszCaption;
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  HINSTANCE hInstance;
  LPCWSTR lpszTemplate;
  HRSRC hResource;
  OPENFILENAMEW* lpOFN;
  DWORD dwReserved1[4];
  LPOLEUILINKCONTAINERW lpOleUILinkContainer;
  DWORD dwLink;
  LPWSTR lpszDisplayName;
  ULONG nFileLength;
  LPWSTR lpszFrom;
  LPWSTR lpszTo;
} OLEUICHANGESOURCEW, *POLEUICHANGESOURCEW, *LPOLEUICHANGESOURCEW;
struct tagOLEUIOBJECTPROPSW;
typedef struct tagOLEUIGNRLPROPSW {
  DWORD cbStruct;
  DWORD dwFlags;
  DWORD dwReserved1[2];
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  DWORD dwReserved2[3];
  struct tagOLEUIOBJECTPROPSW* lpOP;
} OLEUIGNRLPROPSW, *POLEUIGNRLPROPSW, *LPOLEUIGNRLPROPSW;
typedef struct tagOLEUIVIEWPROPSW {
  DWORD cbStruct;
  DWORD dwFlags;
  DWORD dwReserved1[2];
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  DWORD dwReserved2[3];
  struct tagOLEUIOBJECTPROPSW* lpOP;
  int nScaleMin;
  int nScaleMax;
} OLEUIVIEWPROPSW, *POLEUIVIEWPROPSW, *LPOLEUIVIEWPROPSW;
typedef struct tagOLEUILINKPROPSW {
  DWORD cbStruct;
  DWORD dwFlags;
  DWORD dwReserved1[2];
  LPFNOLEUIHOOK lpfnHook;
  LPARAM lCustData;
  DWORD dwReserved2[3];
  struct tagOLEUIOBJECTPROPSW* lpOP;
} OLEUILINKPROPSW, *POLEUILINKPROPSW, *LPOLEUILINKPROPSW;
typedef struct tagOLEUIOBJECTPROPSW {
  DWORD cbStruct;
  DWORD dwFlags;
  LPPROPSHEETHEADERW lpPS;
  DWORD dwObject;
  LPOLEUIOBJINFOW lpObjInfo;
  DWORD dwLink;
  LPOLEUILINKINFOW lpLinkInfo;
  LPOLEUIGNRLPROPSW lpGP;
  LPOLEUIVIEWPROPSW lpVP;
  LPOLEUILINKPROPSW lpLP;
} OLEUIOBJECTPROPSW, *POLEUIOBJECTPROPSW, *LPOLEUIOBJECTPROPSW;

#ifdef __cplusplus
extern "C" {
#endif
UINT WINAPI OleUIChangeSourceA(LPOLEUICHANGESOURCEA lp);
UINT WINAPI OleUIChangeSourceW(LPOLEUICHANGESOURCEW lp);
UINT WINAPI OleUIObjectPropertiesA(LPOLEUIOBJECTPROPSA lp);
UINT WINAPI OleUIObjectPropertiesW(LPOLEUIOBJECTPROPSW lp);
#ifdef __cplusplus
}  // extern "C"
#endif

#ifdef UNICODE
#define IOleUILinkInfo IOleUILinkInfoW
#define LPOLEUILINKINFO LPOLEUILINKINFOW
#define IOleUIObjInfo IOleUIObjInfoW
#define LPOLEUIOBJINFO LPOLEUIOBJINFOW
#define OleUIChangeSource OleUIChangeSourceW
#define OleUIObjectProperties OleUIObjectPropertiesW
#define OLEUICHANGESOURCE OLEUICHANGESOURCEW
#define POLEUICHANGESOURCE POLEUICHANGESOURCEW
#define LPOLEUICHANGESOURCE LPOLEUICHANGESOURCEW
#define OLEUIGNRLPROPS OLEUIGNRLPROPSW
#define POLEUIGNRLPROPS POLEUIGNRLPROPSW
#define LPOLEUIGNRLPROPS LPOLEUIGNRLPROPSW
#define OLEUIVIEWPROPS OLEUIVIEWPROPSW
#define POLEUIVIEWPROPS POLEUIVIEWPROPSW
#define LPOLEUIVIEWPROPS LPOLEUIVIEWPROPSW
#define OLEUILINKPROPS OLEUILINKPROPSW
#define POLEUILINKPROPS POLEUILINKPROPSW
#define LPOLEUILINKPROPS LPOLEUILINKPROPSW
#define OLEUIOBJECTPROPS OLEUIOBJECTPROPSW
#define POLEUIOBJECTPROPS POLEUIOBJECTPROPSW
#define LPOLEUIOBJECTPROPS LPOLEUIOBJECTPROPSW
#else
#define IOleUILinkInfo IOleUILinkInfoA
#define LPOLEUILINKINFO LPOLEUILINKINFOA
#define IOleUIObjInfo IOleUIObjInfoA
#define LPOLEUIOBJINFO LPOLEUIOBJINFOA
#define OleUIChangeSource OleUIChangeSourceA
#define OleUIObjectProperties OleUIObjectPropertiesA
#define OLEUICHANGESOURCE OLEUICHANGESOURCEA
#define POLEUICHANGESOURCE POLEUICHANGESOURCEA
#define LPOLEUICHANGESOURCE LPOLEUICHANGESOURCEA
#define OLEUIGNRLPROPS OLEUIGNRLPROPSA
#define POLEUIGNRLPROPS POLEUIGNRLPROPSA
#define LPOLEUIGNRLPROPS LPOLEUIGNRLPROPSA
#define OLEUIVIEWPROPS OLEUIVIEWPROPSA
#define POLEUIVIEWPROPS POLEUIVIEWPROPSA
#define LPOLEUIVIEWPROPS LPOLEUIVIEWPROPSA
#define OLEUILINKPROPS OLEUILINKPROPSA
#define POLEUILINKPROPS POLEUILINKPROPSA
#define LPOLEUILINKPROPS LPOLEUILINKPROPSA
#define OLEUIOBJECTPROPS OLEUIOBJECTPROPSA
#define POLEUIOBJECTPROPS POLEUIOBJECTPROPSA
#define LPOLEUIOBJECTPROPS LPOLEUIOBJECTPROPSA
#endif

#endif
