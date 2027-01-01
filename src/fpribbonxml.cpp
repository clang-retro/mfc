// fpribbonxml.cpp - the ribbon from XML and back (MFC 10):
// CMFCRibbonBar::LoadFromResource / LoadFromBuffer / SaveToXMLBuffer and
// the status bar's part. The XML is the ribbon designer's format: an
// AFX_RIBBON root with a RIBBON_BAR (the application button, the main
// category, the categories, their panels and elements, the context
// categories, the elements by the tabs and the quick access toolbar)
// and a STATUSBAR. Each element is an ELEMENT with its ELEMENT_NAME
// (Button, Button_Check, Button_Color, Button_Palette, Edit, ComboBox,
// ...) and its properties as child elements; command and image IDs are
// <ID><NAME>name</NAME><VALUE>number</VALUE></ID>.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "afximpl.h"
#include <afxcontrolbars.h>

// ---------------------------------------------------------------------
// A small XML reader: elements and their text (attributes, comments,
// processing instructions and the DOCTYPE are skipped).

struct _AfxXmlNode {
  CStringW m_strName;
  CStringW m_strText;
  CArray<_AfxXmlNode*, _AfxXmlNode*> m_arChildren;

  ~_AfxXmlNode() {
    for (INT_PTR i = 0; i < m_arChildren.GetSize(); i++) delete m_arChildren[i];
  }
  // The first child of the name (names compare without case), or NULL.
  const _AfxXmlNode* Child(LPCWSTR lpszName) const {
    for (INT_PTR i = 0; i < m_arChildren.GetSize(); i++)
      if (m_arChildren[i]->m_strName.CompareNoCase(lpszName) == 0) return m_arChildren[i];
    return NULL;
  }
  CString Text(LPCWSTR lpszName, LPCTSTR lpszDefault = _T("")) const {
    const _AfxXmlNode* p = Child(lpszName);
    return p != NULL ? CString(p->m_strText) : CString(lpszDefault);
  }
  BOOL Has(LPCWSTR lpszName) const { return Child(lpszName) != NULL; }
  int Int(LPCWSTR lpszName, int nDefault = 0) const {
    const _AfxXmlNode* p = Child(lpszName);
    if (p == NULL) return nDefault;
    CStringW str = p->m_strText;
    str.Trim();
    if (str.IsEmpty()) return nDefault;
    return (int)wcstol(str, NULL, 0);
  }
  BOOL Bool(LPCWSTR lpszName, BOOL bDefault = FALSE) const {
    const _AfxXmlNode* p = Child(lpszName);
    if (p == NULL) return bDefault;
    CStringW str = p->m_strText;
    str.Trim();
    return str.CompareNoCase(L"TRUE") == 0 || str == L"1";
  }
  // An ID: <ID><NAME>..</NAME><VALUE>n</VALUE></ID>, or the number alone.
  UINT Id(LPCWSTR lpszName = L"ID") const {
    const _AfxXmlNode* p = Child(lpszName);
    if (p == NULL) return 0;
    const _AfxXmlNode* pValue = p->Child(L"VALUE");
    CStringW str = pValue != NULL ? pValue->m_strText : p->m_strText;
    str.Trim();
    return (UINT)wcstoul(str, NULL, 0);
  }
  // An image's resource ID: <IMAGE><ID>..</ID></IMAGE>.
  UINT Image(LPCWSTR lpszName = L"IMAGE") const {
    const _AfxXmlNode* p = Child(lpszName);
    return p != NULL ? p->Id(L"ID") : 0;
  }
};

class _AfxXmlParser {
public:
  explicit _AfxXmlParser(LPCWSTR psz) : m_p(psz) {}

  _AfxXmlNode* ParseDocument() {
    _SkipMisc();
    if (*m_p != L'<') return NULL;
    return _ParseElement();
  }

private:
  LPCWSTR m_p;

  static BOOL _IsSpace(WCHAR c) { return c == L' ' || c == L'\t' || c == L'\r' || c == L'\n'; }
  void _SkipSpace() {
    while (_IsSpace(*m_p)) m_p++;
  }
  // Skips white space, comments, <?...?> and <!DOCTYPE ...>.
  void _SkipMisc() {
    for (;;) {
      _SkipSpace();
      if (wcsncmp(m_p, L"<!--", 4) == 0) {
        LPCWSTR pEnd = wcsstr(m_p + 4, L"-->");
        m_p = pEnd != NULL ? pEnd + 3 : m_p + wcslen(m_p);
      } else if (wcsncmp(m_p, L"<?", 2) == 0) {
        LPCWSTR pEnd = wcsstr(m_p + 2, L"?>");
        m_p = pEnd != NULL ? pEnd + 2 : m_p + wcslen(m_p);
      } else if (wcsncmp(m_p, L"<!", 2) == 0 && wcsncmp(m_p, L"<![CDATA[", 9) != 0) {
        LPCWSTR pEnd = wcschr(m_p, L'>');
        m_p = pEnd != NULL ? pEnd + 1 : m_p + wcslen(m_p);
      } else {
        return;
      }
    }
  }
  static void _AppendEntity(CStringW& str, LPCWSTR& p) {
    // p is at '&'.
    LPCWSTR pEnd = wcschr(p, L';');
    if (pEnd == NULL || pEnd - p > 10) {
      str += *p++;
      return;
    }
    CStringW strName(p + 1, (int)(pEnd - p - 1));
    if (strName == L"amp")
      str += L'&';
    else if (strName == L"lt")
      str += L'<';
    else if (strName == L"gt")
      str += L'>';
    else if (strName == L"quot")
      str += L'"';
    else if (strName == L"apos")
      str += L'\'';
    else if (!strName.IsEmpty() && strName[0] == L'#') {
      unsigned long n = strName.GetLength() > 1 && (strName[1] == L'x' || strName[1] == L'X')
                            ? wcstoul((LPCWSTR)strName + 2, NULL, 16)
                            : wcstoul((LPCWSTR)strName + 1, NULL, 10);
      if (n >= 0x10000) {
        n -= 0x10000;
        str += (WCHAR)(0xD800 + (n >> 10));
        str += (WCHAR)(0xDC00 + (n & 0x3FF));
      } else {
        str += (WCHAR)n;
      }
    } else {
      str += L'&';
      str += strName;
      str += L';';
    }
    p = pEnd + 1;
  }
  _AfxXmlNode* _ParseElement() {
    // m_p is at '<'.
    m_p++;
    LPCWSTR pName = m_p;
    while (*m_p && !_IsSpace(*m_p) && *m_p != L'>' && *m_p != L'/') m_p++;
    _AfxXmlNode* pNode = new _AfxXmlNode;
    pNode->m_strName = CStringW(pName, (int)(m_p - pName));
    // Attributes: skipped, quotes and all.
    while (*m_p && *m_p != L'>' && !(*m_p == L'/' && m_p[1] == L'>')) {
      if (*m_p == L'"' || *m_p == L'\'') {
        WCHAR q = *m_p++;
        while (*m_p && *m_p != q) m_p++;
        if (*m_p) m_p++;
      } else {
        m_p++;
      }
    }
    if (*m_p == L'/') {
      m_p += 2;  // "/>"
      return pNode;
    }
    if (*m_p == L'>') m_p++;
    // The content: text, child elements, CDATA, comments.
    CStringW strText;
    while (*m_p) {
      if (*m_p == L'<') {
        if (m_p[1] == L'/') {
          LPCWSTR pEnd = wcschr(m_p, L'>');
          m_p = pEnd != NULL ? pEnd + 1 : m_p + wcslen(m_p);
          break;
        }
        if (wcsncmp(m_p, L"<![CDATA[", 9) == 0) {
          LPCWSTR pEnd = wcsstr(m_p + 9, L"]]>");
          if (pEnd == NULL) pEnd = m_p + wcslen(m_p);
          strText += CStringW(m_p + 9, (int)(pEnd - m_p - 9));
          m_p = *pEnd ? pEnd + 3 : pEnd;
          continue;
        }
        if (wcsncmp(m_p, L"<!--", 4) == 0 || m_p[1] == L'?' || m_p[1] == L'!') {
          _SkipMisc();
          continue;
        }
        pNode->m_arChildren.Add(_ParseElement());
      } else if (*m_p == L'&') {
        _AppendEntity(strText, m_p);
      } else {
        strText += *m_p++;
      }
    }
    // The text of an element with children is only the white space
    // between them.
    if (pNode->m_arChildren.GetSize() > 0) strText.Trim();
    pNode->m_strText = strText;
    return pNode;
  }
};

// The text of a buffer: UTF-16 with its byte order mark, or UTF-8 (with
// or without one).
static CStringW _AfxXmlBufferText(const BYTE* pData, UINT nSize) {
  if (nSize >= 2 && pData[0] == 0xFF && pData[1] == 0xFE)
    return CStringW((LPCWSTR)(pData + 2), (int)((nSize - 2) / sizeof(WCHAR)));
  if (nSize >= 3 && pData[0] == 0xEF && pData[1] == 0xBB && pData[2] == 0xBF) {
    pData += 3;
    nSize -= 3;
  }
  CStringW str;
  int n = ::MultiByteToWideChar(CP_UTF8, 0, (LPCSTR)pData, (int)nSize, NULL, 0);
  if (n > 0) {
    LPWSTR p = str.GetBuffer(n);
    ::MultiByteToWideChar(CP_UTF8, 0, (LPCSTR)pData, (int)nSize, p, n);
    str.ReleaseBuffer(n);
  }
  return str;
}

// ---------------------------------------------------------------------
// A small XML writer, indented.

class _AfxXmlWriter {
public:
  _AfxXmlWriter() : m_nDepth(0) {}
  CStringW m_str;

  void Open(LPCWSTR lpszName) {
    _Indent();
    m_str += L"<";
    m_str += lpszName;
    m_str += L">\r\n";
    m_nDepth++;
  }
  void Close(LPCWSTR lpszName) {
    m_nDepth--;
    _Indent();
    m_str += L"</";
    m_str += lpszName;
    m_str += L">\r\n";
  }
  void Text(LPCWSTR lpszName, const CString& strValue) {
    _Indent();
    m_str += L"<";
    m_str += lpszName;
    m_str += L">";
    m_str += _Escape(CStringW(strValue));
    m_str += L"</";
    m_str += lpszName;
    m_str += L">\r\n";
  }
  void TextIf(LPCWSTR lpszName, const CString& strValue) {
    if (!strValue.IsEmpty()) Text(lpszName, strValue);
  }
  void Int(LPCWSTR lpszName, int nValue) {
    CString str;
    str.Format(_T("%d"), nValue);
    Text(lpszName, str);
  }
  void Bool(LPCWSTR lpszName, BOOL bValue) { Text(lpszName, bValue ? _T("TRUE") : _T("FALSE")); }
  void Id(UINT nID, LPCWSTR lpszName = L"ID") {
    if (nID == 0) return;
    Open(lpszName);
    CString str;
    str.Format(_T("%u"), nID);
    Text(L"NAME", str);
    Text(L"VALUE", str);
    Close(lpszName);
  }
  void Image(UINT nID, LPCWSTR lpszName = L"IMAGE") {
    if (nID == 0) return;
    Open(lpszName);
    Id(nID);
    Close(lpszName);
  }

private:
  int m_nDepth;
  void _Indent() {
    for (int i = 0; i < m_nDepth; i++) m_str += L"  ";
  }
  static CStringW _Escape(const CStringW& str) {
    CStringW strOut;
    for (int i = 0; i < str.GetLength(); i++) {
      WCHAR c = str[i];
      if (c == L'&')
        strOut += L"&amp;";
      else if (c == L'<')
        strOut += L"&lt;";
      else if (c == L'>')
        strOut += L"&gt;";
      else
        strOut += c;
    }
    return strOut;
  }
};

// The UTF-8 bytes of the text, in a buffer for delete[].
static UINT _AfxXmlToBuffer(const CStringW& str, LPBYTE* ppBuffer) {
  if (ppBuffer == NULL) return 0;
  *ppBuffer = NULL;
  int n = ::WideCharToMultiByte(CP_UTF8, 0, str, str.GetLength(), NULL, 0, NULL, NULL);
  if (n <= 0) return 0;
  LPBYTE p = new BYTE[n + 1];
  ::WideCharToMultiByte(CP_UTF8, 0, str, str.GetLength(), (LPSTR)p, n, NULL, NULL);
  p[n] = 0;
  *ppBuffer = p;
  return (UINT)n;
}

// ---------------------------------------------------------------------
// The ribbon from the XML, and the XML from the ribbon

static const struct {
  LPCWSTR lpszName;
  AFX_RibbonCategoryColor color;
} _afxCategoryColors[] = {
    {L"AFX_CategoryColor_None", AFX_CategoryColor_None},
    {L"AFX_CategoryColor_Red", AFX_CategoryColor_Red},
    {L"AFX_CategoryColor_Orange", AFX_CategoryColor_Orange},
    {L"AFX_CategoryColor_Yellow", AFX_CategoryColor_Yellow},
    {L"AFX_CategoryColor_Green", AFX_CategoryColor_Green},
    {L"AFX_CategoryColor_Blue", AFX_CategoryColor_Blue},
    {L"AFX_CategoryColor_Indigo", AFX_CategoryColor_Indigo},
    {L"AFX_CategoryColor_Violet", AFX_CategoryColor_Violet},
};

class _AfxRibbonXml {
public:
  // ---- Reading

  // An element from its ELEMENT node; NULL for one not known.
  static CMFCRibbonBaseElement* CreateElement(const _AfxXmlNode* pNode) {
    CStringW strKind = CStringW(pNode->Text(L"ELEMENT_NAME"));
    strKind.Trim();
    UINT nID = pNode->Id();
    CString strText = pNode->Text(L"TEXT");
    int nSmall = pNode->Int(L"INDEX_SMALL", -1);
    int nLarge = pNode->Int(L"INDEX_LARGE", -1);
    CMFCRibbonBaseElement* pElem = NULL;

    if (strKind.CompareNoCase(L"Separator") == 0) {
      return new CMFCRibbonSeparator(pNode->Bool(L"HORIZ"));
    } else if (strKind.CompareNoCase(L"Group") == 0 || strKind.CompareNoCase(L"ButtonsGroup") == 0) {
      CMFCRibbonButtonsGroup* pGroup = new CMFCRibbonButtonsGroup;
      const _AfxXmlNode* pElems = pNode->Child(L"ELEMENTS");
      for (INT_PTR i = 0; pElems != NULL && i < pElems->m_arChildren.GetSize(); i++) {
        CMFCRibbonBaseElement* pSub = CreateElement(pElems->m_arChildren[i]);
        if (pSub != NULL) pGroup->AddButton(pSub);
      }
      pElem = pGroup;
    } else if (strKind.CompareNoCase(L"Button_Check") == 0 || strKind.CompareNoCase(L"CheckBox") == 0) {
      pElem = new CMFCRibbonCheckBox(nID, strText);
    } else if (strKind.CompareNoCase(L"Button_Color") == 0) {
      CMFCRibbonColorButton* pColor = new CMFCRibbonColorButton(
          nID, strText, pNode->Bool(L"SIMPLE_LOOK"), nSmall, nLarge, (COLORREF)pNode->Int(L"COLOR", 0));
      if (pNode->Has(L"AUTOMATIC_BTN_LABEL"))
        pColor->EnableAutomaticButton(pNode->Text(L"AUTOMATIC_BTN_LABEL"),
                                      (COLORREF)pNode->Int(L"AUTOMATIC_COLOR", 0));
      if (pNode->Has(L"OTHER_BTN_LABEL")) pColor->EnableOtherButton(pNode->Text(L"OTHER_BTN_LABEL"));
      if (pNode->Has(L"COLUMNS")) pColor->SetColumns(pNode->Int(L"COLUMNS"));
      pElem = pColor;
    } else if (strKind.CompareNoCase(L"Button_Palette") == 0 || strKind.CompareNoCase(L"Gallery") == 0) {
      CMFCRibbonGallery* pGallery = new CMFCRibbonGallery(nID, strText, nSmall, nLarge, pNode->Image(),
                                                          pNode->Int(L"ICON_WIDTH", 0));
      if (pNode->Has(L"ICONS_IN_ROW")) pGallery->SetIconsInRow(pNode->Int(L"ICONS_IN_ROW"));
      pGallery->SetButtonMode(pNode->Bool(L"BUTTON_MODE"));
      const _AfxXmlNode* pGroups = pNode->Child(L"GROUPS");
      for (INT_PTR i = 0; pGroups != NULL && i < pGroups->m_arChildren.GetSize(); i++) {
        const _AfxXmlNode* pGroup = pGroups->m_arChildren[i];
        CString strName = pGroup->Has(L"NAME") ? pGroup->Text(L"NAME") : CString(pGroup->m_strText);
        pGallery->m_arGroupNames.Add(strName);
        pGallery->m_arGroupFirst.Add(pGroup->Int(L"FIRST", 0));
      }
      _AddSubItems(pGallery, pNode);
      pElem = pGallery;
    } else if (strKind.CompareNoCase(L"Button_Undo") == 0) {
      pElem = new CMFCRibbonUndoButton(nID, strText, nSmall, nLarge);
    } else if (strKind.CompareNoCase(L"Button_LinkCtrl") == 0 || strKind.CompareNoCase(L"Link") == 0) {
      pElem = new CMFCRibbonLinkCtrl(nID, strText, pNode->Text(L"LINK"));
    } else if (strKind.CompareNoCase(L"Label") == 0) {
      pElem = new CMFCRibbonLabel(strText, pNode->Bool(L"MULTI_LINE"));
    } else if (strKind.CompareNoCase(L"ComboBox_Font") == 0) {
      CMFCRibbonFontComboBox* pFont = new CMFCRibbonFontComboBox(nID);
      if (pNode->Has(L"WIDTH")) pFont->SetWidth(pNode->Int(L"WIDTH"));
      pElem = pFont;
    } else if (strKind.CompareNoCase(L"ComboBox") == 0) {
      CMFCRibbonComboBox* pCombo = new CMFCRibbonComboBox(nID, pNode->Bool(L"EDITBOX", TRUE),
                                                          pNode->Int(L"WIDTH", -1), strText, nSmall);
      const _AfxXmlNode* pItems = pNode->Child(L"ITEMS");
      for (INT_PTR i = 0; pItems != NULL && i < pItems->m_arChildren.GetSize(); i++)
        pCombo->AddItem(CString(pItems->m_arChildren[i]->m_strText));
      if (pNode->Has(L"DROPDOWN_HEIGHT")) pCombo->SetDropDownHeight(pNode->Int(L"DROPDOWN_HEIGHT"));
      pElem = pCombo;
    } else if (strKind.CompareNoCase(L"Edit") == 0) {
      CMFCRibbonEdit* pEdit = new CMFCRibbonEdit(nID, pNode->Int(L"WIDTH", 100), strText, nSmall);
      if (pNode->Bool(L"SPIN")) pEdit->EnableSpinButtons(pNode->Int(L"MIN", 0), pNode->Int(L"MAX", 100));
      if (pNode->Has(L"VALUE")) pEdit->SetEditText(pNode->Text(L"VALUE"));
      pElem = pEdit;
    } else if (strKind.CompareNoCase(L"Slider") == 0) {
      CMFCRibbonSlider* pSlider = new CMFCRibbonSlider(nID, pNode->Int(L"WIDTH", 100));
      pSlider->SetRange(pNode->Int(L"MIN", 0), pNode->Int(L"MAX", 100));
      pSlider->SetPos(pNode->Int(L"POS", 0), FALSE);
      pSlider->SetZoomButtons(pNode->Bool(L"ZOOM_BUTTONS"));
      pElem = pSlider;
    } else if (strKind.CompareNoCase(L"Progress") == 0) {
      CMFCRibbonProgressBar* pProgress =
          new CMFCRibbonProgressBar(nID, pNode->Int(L"WIDTH", 100), pNode->Int(L"HEIGHT", 22));
      pProgress->SetRange(pNode->Int(L"MIN", 0), pNode->Int(L"MAX", 100));
      pProgress->SetPos(pNode->Int(L"POS", 0), FALSE);
      pProgress->SetInfiniteMode(pNode->Bool(L"INFINITE"));
      pElem = pProgress;
    } else if (strKind.CompareNoCase(L"Button_StatusPane") == 0 || strKind.CompareNoCase(L"StatusPane") == 0) {
      CMFCRibbonStatusBarPane* pPane = new CMFCRibbonStatusBarPane(nID, strText, pNode->Bool(L"STATIC", TRUE));
      if (pNode->Has(L"ALMOST_LARGE_TEXT")) pPane->SetAlmostLargeText(pNode->Text(L"ALMOST_LARGE_TEXT"));
      pElem = pPane;
    } else if (strKind.CompareNoCase(L"Button_Main_Panel") == 0) {
      pElem = new CMFCRibbonMainPanelButton(nID, strText, nSmall);
    } else if (strKind.IsEmpty() || strKind.CompareNoCase(L"Button") == 0) {
      CMFCRibbonButton* pButton = new CMFCRibbonButton(nID, strText, nSmall, nLarge);
      pButton->SetAlwaysLargeImage(pNode->Bool(L"ALWAYS_LARGE"));
      pButton->SetDefaultCommand(pNode->Bool(L"DEFAULT_COMMAND", TRUE));
      pButton->SetAlwaysShowDescription(pNode->Bool(L"ALWAYS_DESCRIPTION"));
      _AddSubItems(pButton, pNode);
      pElem = pButton;
    } else {
      return NULL;
    }
    // What every element has.
    if (pNode->Has(L"TOOLTIP")) pElem->SetToolTipText(pNode->Text(L"TOOLTIP"));
    if (pNode->Has(L"DESCRIPTION")) pElem->SetDescription(pNode->Text(L"DESCRIPTION"));
    if (pNode->Has(L"KEYS") || pNode->Has(L"MENUKEYS")) {
      CString strMenuKeys = pNode->Text(L"MENUKEYS");
      pElem->SetKeys(pNode->Text(L"KEYS"), strMenuKeys.IsEmpty() ? NULL : (LPCTSTR)strMenuKeys);
    }
    if (pNode->Has(L"VISIBLE")) pElem->SetVisible(pNode->Bool(L"VISIBLE", TRUE));
    return pElem;
  }

  static void _AddSubItems(CMFCRibbonButton* pButton, const _AfxXmlNode* pNode) {
    const _AfxXmlNode* pElems = pNode->Child(L"ELEMENTS");
    for (INT_PTR i = 0; pElems != NULL && i < pElems->m_arChildren.GetSize(); i++) {
      CMFCRibbonBaseElement* pSub = CreateElement(pElems->m_arChildren[i]);
      if (pSub != NULL) pButton->AddSubItem(pSub);
    }
  }

  static void LoadPanels(CMFCRibbonCategory* pCategory, const _AfxXmlNode* pCatNode) {
    if (pCatNode->Has(L"KEYS")) pCategory->SetKeys(pCatNode->Text(L"KEYS"));
    const _AfxXmlNode* pPanels = pCatNode->Child(L"PANELS");
    for (INT_PTR i = 0; pPanels != NULL && i < pPanels->m_arChildren.GetSize(); i++) {
      const _AfxXmlNode* pPanelNode = pPanels->m_arChildren[i];
      HICON hIcon = NULL;
      int nIcon = pPanelNode->Int(L"INDEX", -1);
      if (nIcon >= 0) hIcon = pCategory->GetSmallImages().ExtractIcon(nIcon);
      CMFCRibbonPanel* pPanel = pCategory->AddPanel(pPanelNode->Text(L"TEXT"), hIcon);
      if (pPanelNode->Has(L"KEYS")) pPanel->SetKeys(pPanelNode->Text(L"KEYS"));
      pPanel->SetJustifyColumns(pPanelNode->Bool(L"JUSTIFY_COLUMNS"));
      pPanel->SetCenterColumnVert(pPanelNode->Bool(L"CENTER_COLUMN_VERT"));
      const _AfxXmlNode* pLaunch = pPanelNode->Child(L"BUTTON_LAUNCH");
      if (pLaunch != NULL && pLaunch->Id() != 0) {
        CString strKeys = pLaunch->Text(L"KEYS");
        pPanel->EnableLaunchButton(pLaunch->Id(), pLaunch->Int(L"INDEX_SMALL", -1),
                                   strKeys.IsEmpty() ? NULL : (LPCTSTR)strKeys);
      }
      const _AfxXmlNode* pElems = pPanelNode->Child(L"ELEMENTS");
      for (INT_PTR j = 0; pElems != NULL && j < pElems->m_arChildren.GetSize(); j++) {
        CMFCRibbonBaseElement* pElem = CreateElement(pElems->m_arChildren[j]);
        if (pElem != NULL) pPanel->Add(pElem);
      }
    }
  }

  static AFX_RibbonCategoryColor ParseColor(const _AfxXmlNode* pNode) {
    CStringW str = CStringW(pNode->Text(L"COLOR"));
    str.Trim();
    for (size_t i = 0; i < sizeof(_afxCategoryColors) / sizeof(_afxCategoryColors[0]); i++)
      if (str.CompareNoCase(_afxCategoryColors[i].lpszName) == 0) return _afxCategoryColors[i].color;
    int n = pNode->Int(L"COLOR", 0);
    return n >= AFX_CategoryColor_None && n <= AFX_CategoryColor_Violet ? (AFX_RibbonCategoryColor)n
                                                                         : AFX_CategoryColor_None;
  }

  static void ImageIDs(const _AfxXmlNode* pNode, UINT& uiSmall, UINT& uiLarge) {
    const _AfxXmlNode* pImages = pNode->Child(L"IMAGES");
    uiSmall = pImages != NULL ? pImages->Image(L"SMALL") : 0;
    uiLarge = pImages != NULL ? pImages->Image(L"LARGE") : 0;
  }

  static BOOL LoadRibbon(CMFCRibbonBar* pBar, const _AfxXmlNode* pRoot) {
    const _AfxXmlNode* pRibbon = pRoot->m_strName.CompareNoCase(L"RIBBON_BAR") == 0
                                     ? pRoot
                                     : pRoot->Child(L"RIBBON_BAR");
    if (pRibbon == NULL) return FALSE;

    // What the ribbon had goes.
    pBar->RemoveAllCategories();
    pBar->RemoveAllFromTabs();
    delete pBar->m_pMainCategory;
    pBar->m_pMainCategory = NULL;
    if (pBar->m_pXmlMainButton != NULL) {
      if (pBar->m_pMainButton == pBar->m_pXmlMainButton) pBar->m_pMainButton = NULL;
      delete pBar->m_pXmlMainButton;
      pBar->m_pXmlMainButton = NULL;
    }

    // The application button.
    const _AfxXmlNode* pMain = pRibbon->Child(L"BUTTON_MAIN");
    UINT uiMainImage = pRibbon->Image();
    if (uiMainImage == 0 && pMain != NULL) uiMainImage = pMain->Image();
    if (pMain != NULL || uiMainImage != 0) {
      CMFCRibbonApplicationButton* pButton = new CMFCRibbonApplicationButton;
      if (uiMainImage != 0) pButton->SetImage(uiMainImage);
      if (pMain != NULL) {
        pButton->SetID(pMain->Id());
        pButton->SetText(pMain->Text(L"TEXT"));
        if (pMain->Has(L"TOOLTIP")) pButton->SetToolTipText(pMain->Text(L"TOOLTIP"));
        if (pMain->Has(L"KEYS")) pButton->SetKeys(pMain->Text(L"KEYS"));
      }
      pBar->m_pXmlMainButton = pButton;
      pBar->SetApplicationButton(pButton, CSize(45, 45));
    }

    // The main category: the application button's menu.
    const _AfxXmlNode* pMainCat = pRibbon->Child(L"CATEGORY_MAIN");
    if (pMainCat != NULL) {
      UINT uiSmall, uiLarge;
      ImageIDs(pMainCat, uiSmall, uiLarge);
      CMFCRibbonMainPanel* pPanel = pBar->AddMainCategory(pMainCat->Text(L"TEXT"), uiSmall, uiLarge);
      const _AfxXmlNode* pElems = pMainCat->Child(L"ELEMENTS");
      for (INT_PTR i = 0; pElems != NULL && i < pElems->m_arChildren.GetSize(); i++) {
        CMFCRibbonBaseElement* pElem = CreateElement(pElems->m_arChildren[i]);
        if (pElem != NULL) pPanel->Add(pElem);
      }
      const _AfxXmlNode* pBottom = pMainCat->Child(L"BUTTONS");
      if (pBottom == NULL) pBottom = pMainCat->Child(L"ELEMENTS_BOTTOM");
      for (INT_PTR i = 0; pBottom != NULL && i < pBottom->m_arChildren.GetSize(); i++) {
        const _AfxXmlNode* pNode = pBottom->m_arChildren[i];
        CMFCRibbonMainPanelButton* pButton =
            new CMFCRibbonMainPanelButton(pNode->Id(), pNode->Text(L"TEXT"), pNode->Int(L"INDEX_SMALL", -1));
        if (pNode->Has(L"KEYS")) pButton->SetKeys(pNode->Text(L"KEYS"));
        pPanel->AddToBottom(pButton);
      }
      const _AfxXmlNode* pRecent = pMainCat->Child(L"RECENT_FILE_LIST");
      if (pRecent != NULL && pRecent->Bool(L"ENABLE", TRUE))
        pPanel->AddRecentFilesList(pRecent->Text(L"LABEL"), pRecent->Int(L"WIDTH", 300));
    }

    // The categories.
    const _AfxXmlNode* pCats = pRibbon->Child(L"CATEGORIES");
    for (INT_PTR i = 0; pCats != NULL && i < pCats->m_arChildren.GetSize(); i++) {
      const _AfxXmlNode* pCatNode = pCats->m_arChildren[i];
      UINT uiSmall, uiLarge;
      ImageIDs(pCatNode, uiSmall, uiLarge);
      CMFCRibbonCategory* pCategory = pBar->AddCategory(pCatNode->Text(L"TEXT"), uiSmall, uiLarge);
      LoadPanels(pCategory, pCatNode);
    }

    // The context categories.
    const _AfxXmlNode* pContexts = pRibbon->Child(L"CONTEXTS");
    for (INT_PTR i = 0; pContexts != NULL && i < pContexts->m_arChildren.GetSize(); i++) {
      const _AfxXmlNode* pContext = pContexts->m_arChildren[i];
      CString strContext = pContext->Text(L"TEXT");
      UINT uiContextID = pContext->Id();
      AFX_RibbonCategoryColor color = ParseColor(pContext);
      const _AfxXmlNode* pCtxCats = pContext->Child(L"CATEGORIES");
      for (INT_PTR j = 0; pCtxCats != NULL && j < pCtxCats->m_arChildren.GetSize(); j++) {
        const _AfxXmlNode* pCatNode = pCtxCats->m_arChildren[j];
        UINT uiSmall, uiLarge;
        ImageIDs(pCatNode, uiSmall, uiLarge);
        CMFCRibbonCategory* pCategory = pBar->AddContextCategory(
            pCatNode->Text(L"TEXT"), strContext, uiContextID, color, uiSmall, uiLarge);
        LoadPanels(pCategory, pCatNode);
      }
    }

    // The elements by the tabs.
    const _AfxXmlNode* pTabs = pRibbon->Child(L"TABS");
    const _AfxXmlNode* pTabElems = pTabs != NULL ? pTabs->Child(L"ELEMENTS") : NULL;
    for (INT_PTR i = 0; pTabElems != NULL && i < pTabElems->m_arChildren.GetSize(); i++) {
      CMFCRibbonBaseElement* pElem = CreateElement(pTabElems->m_arChildren[i]);
      if (pElem != NULL) pBar->AddToTabs(pElem);
    }

    // The quick access toolbar.
    const _AfxXmlNode* pQAT = pRibbon->Child(L"QAT");
    if (pQAT != NULL) {
      CMFCRibbonQuickAccessToolBarDefaultState state;
      const _AfxXmlNode* pItems = pQAT->Child(L"ELEMENTS");
      for (INT_PTR i = 0; pItems != NULL && i < pItems->m_arChildren.GetSize(); i++) {
        const _AfxXmlNode* pItem = pItems->m_arChildren[i];
        UINT nID = pItem->Id();
        if (nID != 0) state.AddCommand(nID, pItem->Bool(L"VISIBLE", TRUE));
      }
      pBar->SetQuickAccessDefaultState(state);
      if (pQAT->Has(L"QAT_ON_BOTTOM")) pBar->SetQuickAccessToolbarOnTop(!pQAT->Bool(L"QAT_ON_BOTTOM"));
    }

    if (pBar->GetCategoryCount() > 0) pBar->SetActiveCategory(pBar->GetCategory(0));
    if (pBar->m_hWnd != NULL) pBar->ForceRecalcLayout();
    return TRUE;
  }

  static BOOL LoadStatusBar(CMFCRibbonStatusBar* pBar, const _AfxXmlNode* pRoot) {
    const _AfxXmlNode* pStatus = pRoot->m_strName.CompareNoCase(L"STATUSBAR") == 0
                                     ? pRoot
                                     : pRoot->Child(L"STATUSBAR");
    if (pStatus == NULL) return FALSE;
    pBar->RemoveAll();
    const _AfxXmlNode* pElems = pStatus->Child(L"ELEMENTS");
    for (INT_PTR i = 0; pElems != NULL && i < pElems->m_arChildren.GetSize(); i++) {
      const _AfxXmlNode* pNode = pElems->m_arChildren[i];
      CMFCRibbonBaseElement* pElem = CreateElement(pNode);
      if (pElem == NULL) continue;
      if (pElem->IsSeparator()) {
        delete pElem;
        pBar->AddSeparator();
      } else {
        pBar->AddElement(pElem, pNode->Text(L"LABEL"), pNode->Bool(L"VISIBLE", TRUE));
      }
    }
    pElems = pStatus->Child(L"ELEMENTS_EXTENDED");
    for (INT_PTR i = 0; pElems != NULL && i < pElems->m_arChildren.GetSize(); i++) {
      const _AfxXmlNode* pNode = pElems->m_arChildren[i];
      CMFCRibbonBaseElement* pElem = CreateElement(pNode);
      if (pElem != NULL)
        pBar->AddExtendedElement(pElem, pNode->Text(L"LABEL"), pNode->Bool(L"VISIBLE", TRUE));
    }
    if (pBar->m_hWnd != NULL) pBar->RecalcLayout();
    return TRUE;
  }

  // ---- Writing

  static void WriteCommon(_AfxXmlWriter& w, CMFCRibbonBaseElement* pElem) {
    w.Id(pElem->GetID());
    w.TextIf(L"TEXT", pElem->GetText());
    w.TextIf(L"TOOLTIP", pElem->m_strToolTip);
    w.TextIf(L"DESCRIPTION", pElem->GetDescription());
    w.TextIf(L"KEYS", pElem->GetKeys());
    w.TextIf(L"MENUKEYS", pElem->GetMenuKeys());
    if (!pElem->IsVisible()) w.Bool(L"VISIBLE", FALSE);
  }

  static void WriteImages(_AfxXmlWriter& w, CMFCRibbonButton* pButton) {
    if (pButton->GetImageIndex(FALSE) >= 0) w.Int(L"INDEX_SMALL", pButton->GetImageIndex(FALSE));
    if (pButton->GetImageIndex(TRUE) >= 0) w.Int(L"INDEX_LARGE", pButton->GetImageIndex(TRUE));
  }

  static void WriteSubItems(_AfxXmlWriter& w, CMFCRibbonButton* pButton) {
    const CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*>& arSub = pButton->GetSubItems();
    if (arSub.GetSize() == 0) return;
    w.Open(L"ELEMENTS");
    for (INT_PTR i = 0; i < arSub.GetSize(); i++) WriteElement(w, arSub[i]);
    w.Close(L"ELEMENTS");
  }

  static void WriteElement(_AfxXmlWriter& w, CMFCRibbonBaseElement* pElem, LPCTSTR lpszLabel = NULL) {
    w.Open(L"ELEMENT");
    if (CMFCRibbonSeparator* p = dynamic_cast<CMFCRibbonSeparator*>(pElem)) {
      w.Text(L"ELEMENT_NAME", _T("Separator"));
      if (p->IsHorizontal()) w.Bool(L"HORIZ", TRUE);
    } else if (CMFCRibbonButtonsGroup* p = dynamic_cast<CMFCRibbonButtonsGroup*>(pElem)) {
      w.Text(L"ELEMENT_NAME", _T("Group"));
      w.Open(L"ELEMENTS");
      for (int i = 0; i < p->GetCount(); i++) WriteElement(w, p->GetButton(i));
      w.Close(L"ELEMENTS");
    } else if (CMFCRibbonSlider* p = dynamic_cast<CMFCRibbonSlider*>(pElem)) {
      w.Text(L"ELEMENT_NAME", _T("Slider"));
      WriteCommon(w, p);
      w.Int(L"WIDTH", p->GetWidth());
      w.Int(L"MIN", p->GetRangeMin());
      w.Int(L"MAX", p->GetRangeMax());
      w.Int(L"POS", p->GetPos());
      if (p->HasZoomButtons()) w.Bool(L"ZOOM_BUTTONS", TRUE);
    } else if (CMFCRibbonProgressBar* p = dynamic_cast<CMFCRibbonProgressBar*>(pElem)) {
      w.Text(L"ELEMENT_NAME", _T("Progress"));
      WriteCommon(w, p);
      w.Int(L"WIDTH", p->m_nWidth);
      w.Int(L"HEIGHT", p->m_nHeight);
      w.Int(L"MIN", p->GetRangeMin());
      w.Int(L"MAX", p->GetRangeMax());
      w.Int(L"POS", p->GetPos());
      if (p->IsInfiniteMode()) w.Bool(L"INFINITE", TRUE);
    } else if (CMFCRibbonColorButton* p = dynamic_cast<CMFCRibbonColorButton*>(pElem)) {
      w.Text(L"ELEMENT_NAME", _T("Button_Color"));
      WriteCommon(w, p);
      WriteImages(w, p);
      w.Int(L"COLOR", (int)p->GetColor());
      if (p->IsSimpleButtonLook()) w.Bool(L"SIMPLE_LOOK", TRUE);
      if (p->m_bAutoButton) {
        w.Text(L"AUTOMATIC_BTN_LABEL", p->m_strAutomatic);
        w.Int(L"AUTOMATIC_COLOR", (int)p->GetAutomaticColor());
      }
      if (p->m_bOtherButton) w.Text(L"OTHER_BTN_LABEL", p->m_strOther);
      if (p->GetColumns() > 0) w.Int(L"COLUMNS", p->GetColumns());
    } else if (CMFCRibbonGallery* p = dynamic_cast<CMFCRibbonGallery*>(pElem)) {
      w.Text(L"ELEMENT_NAME", _T("Button_Palette"));
      WriteCommon(w, p);
      WriteImages(w, p);
      w.Image(p->m_uiPaletteResID);
      if (p->m_uiPaletteResID != 0) w.Int(L"ICON_WIDTH", p->GetIconSize().cx);
      if (p->GetIconsInRow() > 0) w.Int(L"ICONS_IN_ROW", p->GetIconsInRow());
      if (p->IsButtonMode()) w.Bool(L"BUTTON_MODE", TRUE);
      if (p->GetGroupCount() > 0) {
        w.Open(L"GROUPS");
        for (int i = 0; i < p->GetGroupCount(); i++) {
          w.Open(L"GROUP");
          w.Text(L"NAME", p->GetGroupName(i));
          w.Int(L"FIRST", p->m_arGroupFirst[i]);
          w.Close(L"GROUP");
        }
        w.Close(L"GROUPS");
      }
      WriteSubItems(w, p);
    } else if (CMFCRibbonFontComboBox* p = dynamic_cast<CMFCRibbonFontComboBox*>(pElem)) {
      w.Text(L"ELEMENT_NAME", _T("ComboBox_Font"));
      WriteCommon(w, p);
      w.Int(L"WIDTH", p->GetWidth());
    } else if (CMFCRibbonComboBox* p = dynamic_cast<CMFCRibbonComboBox*>(pElem)) {
      w.Text(L"ELEMENT_NAME", _T("ComboBox"));
      WriteCommon(w, p);
      WriteImages(w, p);
      w.Int(L"WIDTH", p->GetWidth());
      w.Bool(L"EDITBOX", p->HasEditBox());
      if (p->GetCount() > 0) {
        w.Open(L"ITEMS");
        for (int i = 0; i < (int)p->GetCount(); i++) w.Text(L"ITEM", p->GetItem(i));
        w.Close(L"ITEMS");
      }
    } else if (CMFCRibbonEdit* p = dynamic_cast<CMFCRibbonEdit*>(pElem)) {
      w.Text(L"ELEMENT_NAME", _T("Edit"));
      WriteCommon(w, p);
      WriteImages(w, p);
      w.Int(L"WIDTH", p->GetWidth());
      if (p->HasSpinButtons()) {
        w.Bool(L"SPIN", TRUE);
        w.Int(L"MIN", p->GetRangeMin());
        w.Int(L"MAX", p->GetRangeMax());
      }
      w.TextIf(L"VALUE", p->GetEditText());
    } else if (CMFCRibbonUndoButton* p = dynamic_cast<CMFCRibbonUndoButton*>(pElem)) {
      w.Text(L"ELEMENT_NAME", _T("Button_Undo"));
      WriteCommon(w, p);
      WriteImages(w, p);
    } else if (CMFCRibbonLinkCtrl* p = dynamic_cast<CMFCRibbonLinkCtrl*>(pElem)) {
      w.Text(L"ELEMENT_NAME", _T("Button_LinkCtrl"));
      WriteCommon(w, p);
      w.TextIf(L"LINK", p->GetLink());
    } else if (CMFCRibbonLabel* p = dynamic_cast<CMFCRibbonLabel*>(pElem)) {
      w.Text(L"ELEMENT_NAME", _T("Label"));
      WriteCommon(w, p);
      if (p->IsMultiLine()) w.Bool(L"MULTI_LINE", TRUE);
    } else if (CMFCRibbonCheckBox* p = dynamic_cast<CMFCRibbonCheckBox*>(pElem)) {
      w.Text(L"ELEMENT_NAME", _T("Button_Check"));
      WriteCommon(w, p);
    } else if (CMFCRibbonStatusBarPane* p = dynamic_cast<CMFCRibbonStatusBarPane*>(pElem)) {
      w.Text(L"ELEMENT_NAME", _T("Button_StatusPane"));
      WriteCommon(w, p);
      if (!p->IsStatic()) w.Bool(L"STATIC", FALSE);
      w.TextIf(L"ALMOST_LARGE_TEXT", p->GetAlmostLargeText());
    } else if (CMFCRibbonMainPanelButton* p = dynamic_cast<CMFCRibbonMainPanelButton*>(pElem)) {
      w.Text(L"ELEMENT_NAME", _T("Button_Main_Panel"));
      WriteCommon(w, p);
      WriteImages(w, p);
    } else if (CMFCRibbonButton* p = dynamic_cast<CMFCRibbonButton*>(pElem)) {
      w.Text(L"ELEMENT_NAME", _T("Button"));
      WriteCommon(w, p);
      WriteImages(w, p);
      if (p->IsAlwaysLargeImage()) w.Bool(L"ALWAYS_LARGE", TRUE);
      if (!p->IsDefaultCommand()) w.Bool(L"DEFAULT_COMMAND", FALSE);
      if (p->IsAlwaysShowDescription()) w.Bool(L"ALWAYS_DESCRIPTION", TRUE);
      WriteSubItems(w, p);
    } else {
      w.Text(L"ELEMENT_NAME", _T("Button"));
      WriteCommon(w, pElem);
    }
    if (lpszLabel != NULL && *lpszLabel != 0) w.Text(L"LABEL", lpszLabel);
    w.Close(L"ELEMENT");
  }

  static void WriteImageIDs(_AfxXmlWriter& w, const CMFCRibbonCategory* pCategory) {
    if (pCategory->m_uiSmallImagesResID == 0 && pCategory->m_uiLargeImagesResID == 0) return;
    w.Open(L"IMAGES");
    w.Image(pCategory->m_uiSmallImagesResID, L"SMALL");
    w.Image(pCategory->m_uiLargeImagesResID, L"LARGE");
    w.Close(L"IMAGES");
  }

  static void WriteCategory(_AfxXmlWriter& w, CMFCRibbonCategory* pCategory) {
    w.Open(L"CATEGORY");
    w.Text(L"ELEMENT_NAME", _T("Category"));
    w.Text(L"TEXT", pCategory->GetName());
    w.TextIf(L"KEYS", pCategory->GetTab().GetKeys());
    WriteImageIDs(w, pCategory);
    w.Open(L"PANELS");
    for (int i = 0; i < pCategory->GetPanelCount(); i++) {
      CMFCRibbonPanel* pPanel = pCategory->GetPanel(i);
      w.Open(L"PANEL");
      w.Text(L"ELEMENT_NAME", _T("Panel"));
      w.Text(L"TEXT", pPanel->GetName());
      w.TextIf(L"KEYS", pPanel->m_strKeys);
      if (pPanel->IsJustifyColumns()) w.Bool(L"JUSTIFY_COLUMNS", TRUE);
      if (pPanel->IsCenterColumnVert()) w.Bool(L"CENTER_COLUMN_VERT", TRUE);
      if (pPanel->HasLaunchButton()) {
        CMFCRibbonButton& btn = pPanel->GetLaunchButton();
        w.Open(L"BUTTON_LAUNCH");
        w.Text(L"ELEMENT_NAME", _T("Button_Launch"));
        w.Id(btn.GetID());
        if (btn.GetImageIndex(FALSE) >= 0) w.Int(L"INDEX_SMALL", btn.GetImageIndex(FALSE));
        w.TextIf(L"KEYS", btn.GetKeys());
        w.Close(L"BUTTON_LAUNCH");
      }
      w.Open(L"ELEMENTS");
      for (int j = 0; j < pPanel->GetCount(); j++) WriteElement(w, pPanel->GetElement(j));
      w.Close(L"ELEMENTS");
      w.Close(L"PANEL");
    }
    w.Close(L"PANELS");
    w.Close(L"CATEGORY");
  }

  static void WriteRibbon(_AfxXmlWriter& w, const CMFCRibbonBar* pBar) {
    w.Open(L"RIBBON_BAR");
    w.Text(L"ELEMENT_NAME", _T("RibbonBar"));
    CMFCRibbonApplicationButton* pMain = pBar->GetApplicationButton();
    if (pMain != NULL) {
      w.Image(pMain->m_uiImageResID);
      w.Open(L"BUTTON_MAIN");
      w.Text(L"ELEMENT_NAME", _T("Button_Main"));
      WriteCommon(w, pMain);
      w.Close(L"BUTTON_MAIN");
    }
    CMFCRibbonCategory* pMainCat = pBar->GetMainCategory();
    CMFCRibbonMainPanel* pMainPanel =
        pMainCat != NULL && pMainCat->GetPanelCount() > 0
            ? dynamic_cast<CMFCRibbonMainPanel*>(pMainCat->GetPanel(0))
            : NULL;
    if (pMainCat != NULL) {
      w.Open(L"CATEGORY_MAIN");
      w.Text(L"ELEMENT_NAME", _T("Category_Main"));
      w.Text(L"TEXT", pMainCat->GetName());
      WriteImageIDs(w, pMainCat);
      if (pMainPanel != NULL) {
        w.Open(L"ELEMENTS");
        for (int i = 0; i < pMainPanel->GetCount(); i++) WriteElement(w, pMainPanel->GetElement(i));
        w.Close(L"ELEMENTS");
        if (pMainPanel->GetBottomCount() > 0) {
          w.Open(L"BUTTONS");
          for (int i = 0; i < pMainPanel->GetBottomCount(); i++)
            WriteElement(w, pMainPanel->GetBottomElement(i));
          w.Close(L"BUTTONS");
        }
        if (pMainPanel->HasRecentFilesList()) {
          w.Open(L"RECENT_FILE_LIST");
          w.Bool(L"ENABLE", TRUE);
          w.Text(L"LABEL", pMainPanel->GetRecentFilesLabel());
          w.Int(L"WIDTH", pMainPanel->m_nRecentFilesWidth);
          w.Close(L"RECENT_FILE_LIST");
        }
      }
      w.Close(L"CATEGORY_MAIN");
    }

    if (pBar->m_QATDefaultState.m_arCommands.GetSize() > 0) {
      w.Open(L"QAT");
      w.Open(L"ELEMENTS");
      for (INT_PTR i = 0; i < pBar->m_QATDefaultState.m_arCommands.GetSize(); i++) {
        w.Open(L"ITEM");
        w.Id(pBar->m_QATDefaultState.m_arCommands[i]);
        w.Bool(L"VISIBLE", pBar->m_QATDefaultState.m_arVisibleState[i]);
        w.Close(L"ITEM");
      }
      w.Close(L"ELEMENTS");
      if (!pBar->IsQuickAccessToolbarOnTop()) w.Bool(L"QAT_ON_BOTTOM", TRUE);
      w.Close(L"QAT");
    }

    if (pBar->m_arTabElements.GetSize() > 0) {
      w.Open(L"TABS");
      w.Open(L"ELEMENTS");
      for (INT_PTR i = 0; i < pBar->m_arTabElements.GetSize(); i++) WriteElement(w, pBar->m_arTabElements[i]);
      w.Close(L"ELEMENTS");
      w.Close(L"TABS");
    }

    // The categories, then the context categories by context.
    w.Open(L"CATEGORIES");
    for (int i = 0; i < pBar->GetCategoryCount(); i++) {
      CMFCRibbonCategory* pCategory = pBar->GetCategory(i);
      if (pCategory->GetContextID() == 0) WriteCategory(w, pCategory);
    }
    w.Close(L"CATEGORIES");
    CArray<UINT, UINT> arContexts;
    for (int i = 0; i < pBar->GetCategoryCount(); i++) {
      UINT uiContext = pBar->GetCategory(i)->GetContextID();
      if (uiContext == 0) continue;
      BOOL bSeen = FALSE;
      for (INT_PTR j = 0; j < arContexts.GetSize(); j++) bSeen |= arContexts[j] == uiContext;
      if (!bSeen) arContexts.Add(uiContext);
    }
    if (arContexts.GetSize() > 0) {
      w.Open(L"CONTEXTS");
      for (INT_PTR c = 0; c < arContexts.GetSize(); c++) {
        CMFCRibbonCategory* pFirst = NULL;
        for (int i = 0; i < pBar->GetCategoryCount() && pFirst == NULL; i++)
          if (pBar->GetCategory(i)->GetContextID() == arContexts[c]) pFirst = pBar->GetCategory(i);
        w.Open(L"CONTEXT");
        w.Text(L"ELEMENT_NAME", _T("Context"));
        w.Text(L"TEXT", pFirst->_GetContextName());
        w.Id(arContexts[c]);
        AFX_RibbonCategoryColor color = pFirst->GetTabColor();
        if (color >= AFX_CategoryColor_None && color <= AFX_CategoryColor_Violet)
          w.Text(L"COLOR", CString(_afxCategoryColors[color].lpszName));
        w.Open(L"CATEGORIES");
        for (int i = 0; i < pBar->GetCategoryCount(); i++)
          if (pBar->GetCategory(i)->GetContextID() == arContexts[c]) WriteCategory(w, pBar->GetCategory(i));
        w.Close(L"CATEGORIES");
        w.Close(L"CONTEXT");
      }
      w.Close(L"CONTEXTS");
    }
    w.Close(L"RIBBON_BAR");
  }

  static void WriteStatusBar(_AfxXmlWriter& w, const CMFCRibbonStatusBar* pBar) {
    w.Open(L"STATUSBAR");
    w.Text(L"ELEMENT_NAME", _T("StatusBar"));
    w.Open(L"ELEMENTS");
    for (INT_PTR i = 0; i < pBar->m_arElements.GetSize(); i++)
      WriteElement(w, pBar->m_arElements[i], pBar->GetLabel(pBar->m_arElements[i]));
    w.Close(L"ELEMENTS");
    if (pBar->m_arExElements.GetSize() > 0) {
      w.Open(L"ELEMENTS_EXTENDED");
      for (INT_PTR i = 0; i < pBar->m_arExElements.GetSize(); i++)
        WriteElement(w, pBar->m_arExElements[i], pBar->GetLabel(pBar->m_arExElements[i]));
      w.Close(L"ELEMENTS_EXTENDED");
    }
    w.Close(L"STATUSBAR");
  }

  static CStringW Document(const CStringW& strBody) {
    CStringW str = L"<?xml version=\"1.0\" encoding=\"utf-8\"?>\r\n<AFX_RIBBON>\r\n";
    str += L"  <HEADER>\r\n    <VERSION>1</VERSION>\r\n  </HEADER>\r\n";
    str += strBody;
    str += L"</AFX_RIBBON>\r\n";
    return str;
  }
};

// ---------------------------------------------------------------------
// CMFCRibbonBar and CMFCRibbonStatusBar

// The XML resource's bytes and size, or NULL.
static const BYTE* _AfxLoadXmlResource(LPCTSTR lpszResID, LPCTSTR lpszResType, HINSTANCE hInstance,
                                       UINT& nSize) {
  nSize = 0;
  if (hInstance == NULL) hInstance = AfxFindResourceHandle(lpszResID, lpszResType);
  HRSRC hRes = ::FindResource(hInstance, lpszResID, lpszResType);
  if (hRes == NULL) return NULL;
  HGLOBAL hGlobal = ::LoadResource(hInstance, hRes);
  if (hGlobal == NULL) return NULL;
  nSize = (UINT)::SizeofResource(hInstance, hRes);
  return (const BYTE*)::LockResource(hGlobal);
}

BOOL CMFCRibbonBar::LoadFromResource(UINT uiXMLResID, LPCTSTR lpszResType, HINSTANCE hInstance) {
  return LoadFromResource(MAKEINTRESOURCE(uiXMLResID), lpszResType, hInstance);
}

BOOL CMFCRibbonBar::LoadFromResource(LPCTSTR lpszXMLResID, LPCTSTR lpszResType, HINSTANCE hInstance) {
  UINT nSize = 0;
  const BYTE* pData = _AfxLoadXmlResource(lpszXMLResID, lpszResType != NULL ? lpszResType : RT_RIBBON,
                                          hInstance, nSize);
  if (pData == NULL) return FALSE;
  return LoadFromBuffer((LPBYTE)pData, nSize);
}

BOOL CMFCRibbonBar::LoadFromBuffer(LPBYTE lpBuffer, UINT nSize) {
  if (lpBuffer == NULL || nSize == 0) return FALSE;
  return LoadFromBuffer(CString(_AfxXmlBufferText(lpBuffer, nSize)));
}

BOOL CMFCRibbonBar::LoadFromBuffer(LPCTSTR lpszXMLBuffer) {
  if (lpszXMLBuffer == NULL) return FALSE;
  CStringW strXml(lpszXMLBuffer);
  _AfxXmlParser parser(strXml);
  _AfxXmlNode* pRoot = parser.ParseDocument();
  if (pRoot == NULL) return FALSE;
  BOOL bOK = _AfxRibbonXml::LoadRibbon(this, pRoot);
  delete pRoot;
  return bOK;
}

// The XML of a ribbon or a status bar, indented for the AFX_RIBBON root
// that Document gives.
static CStringW _AfxRibbonBody(const CMFCRibbonBar* pBar, const CMFCRibbonStatusBar* pStatus) {
  _AfxXmlWriter w;
  w.Open(L"AFX_RIBBON");  // for the indentation only
  if (pBar != NULL) _AfxRibbonXml::WriteRibbon(w, pBar);
  if (pStatus != NULL) _AfxRibbonXml::WriteStatusBar(w, pStatus);
  CStringW str = w.m_str;
  return str.Mid(str.Find(L'\n') + 1);
}

UINT CMFCRibbonBar::SaveToXMLBuffer(LPBYTE* ppBuffer) const {
  return _AfxXmlToBuffer(_AfxRibbonXml::Document(_AfxRibbonBody(this, NULL)), ppBuffer);
}

BOOL CMFCRibbonBar::SaveToXMLFile(LPCTSTR lpszFilePath) const {
  LPBYTE pBuffer = NULL;
  UINT nSize = SaveToXMLBuffer(&pBuffer);
  if (pBuffer == NULL) return FALSE;
  BOOL bOK = FALSE;
  try {
    CFile file(lpszFilePath, CFile::modeCreate | CFile::modeWrite);
    file.Write(pBuffer, nSize);
    file.Close();
    bOK = TRUE;
  } catch (CException* e) {
    e->Delete();
  }
  delete[] pBuffer;
  return bOK;
}

BOOL CMFCRibbonStatusBar::LoadFromBuffer(LPCTSTR lpszXMLBuffer) {
  if (lpszXMLBuffer == NULL) return FALSE;
  CStringW strXml(lpszXMLBuffer);
  _AfxXmlParser parser(strXml);
  _AfxXmlNode* pRoot = parser.ParseDocument();
  if (pRoot == NULL) return FALSE;
  BOOL bOK = _AfxRibbonXml::LoadStatusBar(this, pRoot);
  delete pRoot;
  return bOK;
}

UINT CMFCRibbonStatusBar::SaveToXMLBuffer(LPBYTE* ppBuffer) const {
  return _AfxXmlToBuffer(_AfxRibbonXml::Document(_AfxRibbonBody(NULL, this)), ppBuffer);
}

// ---------------------------------------------------------------------
// CMFCRibbonInfo, CMFCRibbonCollector and CMFCRibbonConstructor. The info
// keeps each bar's XML; the collector writes it and the constructor loads
// it with the same code as SaveToXMLBuffer and LoadFromBuffer.

CMFCRibbonInfo::CMFCRibbonInfo() {}
CMFCRibbonInfo::~CMFCRibbonInfo() {}

void CMFCRibbonInfo::Reset() {
  m_strRibbonBar.Empty();
  m_strStatusBar.Empty();
}

// The XML of a child node of the root, written back as it was read.
static CStringW _AfxRibbonNodeXml(const _AfxXmlNode* pRoot, LPCWSTR lpszName, BOOL bStatus) {
  const _AfxXmlNode* pNode = pRoot->Child(lpszName);
  if (pNode == NULL) return CStringW();
  // Through a temporary bar: the XML comes back in the writer's form.
  if (bStatus) {
    CMFCRibbonStatusBar bar;
    if (!_AfxRibbonXml::LoadStatusBar(&bar, pRoot)) return CStringW();
    return _AfxRibbonBody(NULL, &bar);
  }
  CMFCRibbonBar bar;
  if (!_AfxRibbonXml::LoadRibbon(&bar, pRoot)) return CStringW();
  return _AfxRibbonBody(&bar, NULL);
}

BOOL CMFCRibbonInfo::Read(LPBYTE lpBuffer, UINT nSize) {
  Reset();
  if (lpBuffer == NULL || nSize == 0) return FALSE;
  CStringW strXml = _AfxXmlBufferText(lpBuffer, nSize);
  _AfxXmlParser parser(strXml);
  _AfxXmlNode* pRoot = parser.ParseDocument();
  if (pRoot == NULL) return FALSE;
  if (pRoot->m_strName.CompareNoCase(L"AFX_RIBBON") == 0) {
    m_strRibbonBar = _AfxRibbonNodeXml(pRoot, L"RIBBON_BAR", FALSE);
    m_strStatusBar = _AfxRibbonNodeXml(pRoot, L"STATUSBAR", TRUE);
  }
  delete pRoot;
  return HasRibbonBar() || HasStatusBar();
}

UINT CMFCRibbonInfo::Write(LPBYTE& lpBuffer) {
  lpBuffer = NULL;
  if (!HasRibbonBar() && !HasStatusBar()) return 0;
  return _AfxXmlToBuffer(_AfxRibbonXml::Document(m_strRibbonBar + m_strStatusBar), &lpBuffer);
}

CMFCRibbonCollector::CMFCRibbonCollector(CMFCRibbonInfo& info, DWORD dwFlags) : m_Info(info), m_dwFlags(dwFlags) {}
CMFCRibbonCollector::~CMFCRibbonCollector() {}

void CMFCRibbonCollector::CollectRibbonBar(const CMFCRibbonBar& bar) { m_Info.m_strRibbonBar = _AfxRibbonBody(&bar, NULL); }

void CMFCRibbonCollector::CollectStatusBar(const CMFCRibbonStatusBar& bar) {
  m_Info.m_strStatusBar = _AfxRibbonBody(NULL, &bar);
}

CMFCRibbonConstructor::CMFCRibbonConstructor(const CMFCRibbonInfo& info) : m_Info(info) {}
CMFCRibbonConstructor::~CMFCRibbonConstructor() {}

BOOL CMFCRibbonConstructor::ConstructRibbonBar(CMFCRibbonBar& bar) const {
  if (!m_Info.HasRibbonBar()) return FALSE;
  return bar.LoadFromBuffer(CString(_AfxRibbonXml::Document(m_Info.m_strRibbonBar)));
}

BOOL CMFCRibbonConstructor::ConstructStatusBar(CMFCRibbonStatusBar& bar) const {
  if (!m_Info.HasStatusBar()) return FALSE;
  return bar.LoadFromBuffer(CString(_AfxRibbonXml::Document(m_Info.m_strStatusBar)));
}
