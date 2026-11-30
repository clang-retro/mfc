// backend_cocoa.cpp - the window manager's half of the Cocoa backend,
// which shows top-level windows on macOS (see cocoa.h and
// backend_cocoa.mm).
//
// Keys reach the program as they would on Windows: Command works as
// Control, so that Command+C copies, and Option works as Alt.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "user.h"

#if defined(__APPLE__)

#include "cocoa.h"

#include <algorithm>
#include <set>

namespace winport {

namespace {

struct Native {
  Window* w = NULL;
  cocoa::Win* win = NULL;
  bool popup = false;
  std::vector<DWORD> composed;  // a translucent window's look, while it is drawn
};

void SetTranslucent(Native* n) {
  Window* w = n->w;
  cocoa::SetTranslucent(n->win, Translucent(w),
                        (w->exStyle & (WS_EX_LAYERED | WS_EX_TRANSPARENT)) == (WS_EX_LAYERED | WS_EX_TRANSPARENT));
}

std::set<Native*> g_natives;

// Drags: the one over our windows, and the data object of ours that
// AppKit is dragging (RunDrag).
DesktopOfferPtr g_offer;
IDataObject* g_dragData = NULL;
bool g_dragArmed = false;

// UTF-16 to the wide characters of the layer.
std::wstring Wide(const std::u16string& u) {
  std::wstring w;
  for (size_t i = 0; i < u.size(); i++) {
    unsigned c = u[i];
    if (c >= 0xD800 && c < 0xDC00 && i + 1 < u.size() && u[i + 1] >= 0xDC00 && u[i + 1] < 0xE000) {
      c = 0x10000 + ((c - 0xD800) << 10) + (u[i + 1] - 0xDC00);
      i++;
    }
    w += (wchar_t)c;
  }
  return w;
}
std::u16string Utf16(const std::wstring& w) {
  std::u16string u;
  for (wchar_t wc : w) {
    unsigned c = (unsigned)wc;
    if (c >= 0x10000) {
      c -= 0x10000;
      u += (char16_t)(0xD800 + (c >> 10));
      u += (char16_t)(0xDC00 + (c & 0x3FF));
    } else {
      u += (char16_t)c;
    }
  }
  return u;
}

DWORD EffectsOf(int kinds) {
  DWORD e = 0;
  if (kinds & cocoa::kDragCopy) e |= DROPEFFECT_COPY;
  if (kinds & cocoa::kDragMove) e |= DROPEFFECT_MOVE;
  if (kinds & cocoa::kDragLink) e |= DROPEFFECT_LINK;
  return e;
}
int KindOf(DWORD effect) {
  if (effect & DROPEFFECT_MOVE) return cocoa::kDragMove;
  if (effect & DROPEFFECT_COPY) return cocoa::kDragCopy;
  if (effect & DROPEFFECT_LINK) return cocoa::kDragLink;
  return 0;
}
// The keys of a drag as Windows has them: Option copies, as Control
// does on Windows; Command and Shift move.
DWORD DragKeys(unsigned mods) {
  DWORD k = 0;
  if (mods & cocoa::kOption) k |= MK_CONTROL;
  if (mods & (cocoa::kShift | cocoa::kCommand)) k |= MK_SHIFT;
  return k;
}

// What a drag carries, read from the pasteboard as it came in.
struct CocoaOffer : DesktopOffer {
  std::string uris, utf8;
  bool Fetch(bool wantFiles, std::string* bytes) override {
    if (wantFiles ? !files : !text) return false;
    *bytes = wantFiles ? uris : utf8;
    return true;
  }
};
DesktopOfferPtr MakeOffer(const cocoa::DragData& d) {
  std::shared_ptr<CocoaOffer> o = std::make_shared<CocoaOffer>();
  std::vector<std::wstring> paths;
  for (const std::string& p : d.paths) paths.push_back(Widen(p.c_str()));
  o->files = !paths.empty();
  o->uris = UrisFromPaths(paths);
  o->text = d.hasText;
  std::wstring w = Wide(d.text);
  o->utf8 = Narrow(w.c_str(), (int)w.size());
  if (d.local) o->local = g_dragData;
  return o;
}

Native* Valid(void* owner) {
  Native* n = (Native*)owner;
  return g_natives.count(n) ? n : NULL;
}

// The keys by their Mac virtual key code, which names a place on the
// keyboard rather than what the key types.
const BYTE kMacKeys[128] = {
    'A', 'S', 'D', 'F', 'H', 'G', 'Z', 'X',                                            // 0x00
    'C', 'V', VK_OEM_102, 'B', 'Q', 'W', 'E', 'R',                                     // 0x08
    'Y', 'T', '1', '2', '3', '4', '6', '5',                                            // 0x10
    VK_OEM_PLUS, '9', '7', VK_OEM_MINUS, '8', '0', VK_OEM_6, 'O',                      // 0x18
    'U', VK_OEM_4, 'I', 'P', VK_RETURN, 'L', 'J', VK_OEM_7,                            // 0x20
    'K', VK_OEM_1, VK_OEM_5, VK_OEM_COMMA, VK_OEM_2, 'N', 'M', VK_OEM_PERIOD,          // 0x28
    VK_TAB, VK_SPACE, VK_OEM_3, VK_BACK, 0, VK_ESCAPE, VK_RCONTROL, VK_LCONTROL,       // 0x30: Command is Control
    VK_LSHIFT, VK_CAPITAL, VK_LMENU, VK_LCONTROL, VK_RSHIFT, VK_RMENU, VK_RCONTROL, 0,  // 0x38
    VK_F17, VK_DECIMAL, 0, VK_MULTIPLY, 0, VK_ADD, 0, VK_NUMLOCK,                      // 0x40: Clear is Num Lock
    0, 0, 0, VK_DIVIDE, VK_RETURN, 0, VK_SUBTRACT, VK_F18,                             // 0x48
    VK_F19, 0, VK_NUMPAD0, VK_NUMPAD1, VK_NUMPAD2, VK_NUMPAD3, VK_NUMPAD4, VK_NUMPAD5,  // 0x50
    VK_NUMPAD6, VK_NUMPAD7, VK_F20, VK_NUMPAD8, VK_NUMPAD9, 0, 0, 0,                   // 0x58
    VK_F5, VK_F6, VK_F7, VK_F3, VK_F8, VK_F9, 0, VK_F11,                               // 0x60
    0, VK_F13, VK_F16, VK_F14, 0, VK_F10, VK_APPS, VK_F12,                             // 0x68
    0, VK_F15, VK_INSERT, VK_HOME, VK_PRIOR, VK_DELETE, VK_F4, VK_END,                 // 0x70: Help is Insert
    VK_F2, VK_NEXT, VK_F1, VK_LEFT, VK_RIGHT, VK_DOWN, VK_UP, 0,                       // 0x78
};

bool Extended(unsigned code) {
  switch (code) {
    case 0x36: case 0x3D: case 0x3E: case 0x4B: case 0x4C: case 0x6E: case 0x72: case 0x73: case 0x74:
    case 0x75: case 0x77: case 0x79: case 0x7B: case 0x7C: case 0x7D: case 0x7E:
      return true;
  }
  return false;
}

// The modifier a modifier key changes, and Caps Lock (which Cocoa
// reports only as a state).
unsigned ModifierOf(unsigned code) {
  switch (code) {
    case 0x38: case 0x3C: return cocoa::kShift;
    case 0x3B: case 0x3E: return cocoa::kControl;
    case 0x3A: case 0x3D: return cocoa::kOption;
    case 0x37: case 0x36: return cocoa::kCommand;
  }
  return 0;
}

unsigned g_buttons;  // MK_ flags of the buttons down

WPARAM Keys(unsigned mods) {
  WPARAM k = g_buttons;
  if (mods & cocoa::kShift) k |= MK_SHIFT;
  if (mods & (cocoa::kControl | cocoa::kCommand)) k |= MK_CONTROL;
  return k;
}

struct CocoaBackend : Backend {
  bool unitsSet = false;

  const char* Name() override { return "cocoa"; }
  double DesktopScale() override { return cocoa::DesktopScale(); }

  // A DPI-aware program's pixels are the display's: there are
  // backingScaleFactor of them to a point. AppKit scales up the others.
  void Units() {
    if (unitsSet) return;
    unitsSet = true;
    cocoa::SetUnits(DpiAware() ? DesktopScale() : 1);
  }

  SIZE ScreenSize() override {
    Units();
    int w, h;
    cocoa::ScreenSize(&w, &h);
    return SIZE{w, h};
  }

  RECT WorkArea() override {
    Units();
    int x, y, w, h;
    cocoa::WorkArea(&x, &y, &w, &h);
    return RECT{x, y, x + w, y + h};
  }

  std::vector<Monitor> Monitors() override {
    Units();
    std::vector<Monitor> m;
    for (const cocoa::Screen& s : cocoa::Screens())
      m.push_back(Monitor{RECT{s.x, s.y, s.x + s.width, s.y + s.height},
                          RECT{s.workX, s.workY, s.workX + s.workWidth, s.workY + s.workHeight}, s.scale});
    if (m.empty()) return Backend::Monitors();
    return m;
  }

  // Menus, drop-downs and tooltips float; windows with a caption, or
  // shown in the Dock, are ordinary windows.
  static bool IsPopup(Window* w) {
    if ((w->style & WS_CAPTION) == WS_CAPTION) return false;
    if (w->exStyle & WS_EX_APPWINDOW) return false;
    return (w->style & WS_POPUP) != 0;
  }

  static void SetTitle(Native* n) {
    std::vector<uint16_t> t(n->w->text.begin(), n->w->text.end());
    cocoa::SetTitle(n->win, t.data(), t.size());
  }

  void Show(Window* w, bool show) override {
    Native* n = (Native*)w->native;
    if (!n) {
      if (!show) return;
      n = new Native;
      n->w = w;
      n->popup = IsPopup(w);
      RECT r = w->rect;
      Units();
      g_natives.insert(n);
      n->win = cocoa::Create(n, r.left, r.top, r.right - r.left, r.bottom - r.top, n->popup);
      w->native = n;
      SetTitle(n);
      if (Translucent(w)) SetTranslucent(n);
    }
    if (show) SetAppIcon(n);
    cocoa::Show(n->win, !show ? cocoa::kHide : (n->popup || (w->style & WS_DISABLED)) ? cocoa::kShow : cocoa::kShowKey);
  }

  void Destroy(Window* w) override {
    Native* n = (Native*)w->native;
    if (!n) return;
    cocoa::Destroy(n->win);
    g_natives.erase(n);
    w->native = NULL;
    delete n;
  }

  void Moved(Window* w) override {
    Native* n = (Native*)w->native;
    if (!n) return;
    RECT r = w->rect;
    cocoa::SetFrame(n->win, r.left, r.top, r.right - r.left, r.bottom - r.top);
  }

  void TitleChanged(Window* w) override {
    if (Native* n = (Native*)w->native) SetTitle(n);
  }

  // macOS gives an application one icon, in the Dock and the switcher:
  // that of its main window, an ordinary one that no other window owns,
  // as it is shown or its icon changes. The biggest picture serves.
  static void SetAppIcon(Native* n) {
    if (n->popup || n->w->owner) return;
    std::vector<CursorPicture> pics = DesktopIcons(n->w);
    const CursorPicture* best = NULL;
    for (const CursorPicture& p : pics)
      if (!best || p.width > best->width) best = &p;
    if (best) cocoa::SetAppIcon((const uint32_t*)best->argb.data(), best->width, best->height);
  }

  void IconChanged(Window* w) override {
    if (Native* n = (Native*)w->native) SetAppIcon(n);
  }

  void TranslucencyChanged(Window* w) override {
    if (Native* n = (Native*)w->native) SetTranslucent(n);
  }

  void Present(Window* w, const RECT& r) override {
    if (Native* n = (Native*)w->native) cocoa::Invalidate(n->win, r.left, r.top, r.right - r.left, r.bottom - r.top);
  }

  void SetCursor(HCURSOR h) override {
    CursorPicture p;
    bool have = h && CursorImage(h, &p);
    if (!have) p.systemId = 32512;
    cocoa::SetCursor(!h, p.systemId, (const uint32_t*)p.argb.data(), p.width, p.height, p.hotspot.x, p.hotspot.y);
  }

  long pasteboardCount = -1;  // the general pasteboard's, when this program last set it

  bool ClipboardForeign(DWORD* generation) override {
    long count = cocoa::PasteboardChangeCount();
    if (count == pasteboardCount) return false;
    *generation = (DWORD)count;
    return true;
  }

  bool ClipboardFetch(std::wstring* text) override {
    std::u16string u;
    if (!cocoa::PasteboardText(&u)) return false;
    text->assign(u.begin(), u.end());
    return true;
  }

  void ClipboardOwn(const std::wstring& text) override {
    pasteboardCount = cocoa::SetPasteboardText(std::u16string(text.begin(), text.end()));
  }

  // A drag of ours that leaves our windows: AppKit runs the rest of it,
  // over other programs' windows and ours alike. First the drag leaves
  // the program's drop target; AppKit takes it the next time round.
  int DragOut(IDataObject* data, IDropSource*, DWORD ok, DWORD, POINT pt, DWORD* effect) override {
    HWND h = WindowFromPoint(pt);
    if (h && h != GetDesktopWindow()) {
      g_dragArmed = false;
      return kDragOurs;
    }
    *effect = DROPEFFECT_NONE;
    if (!g_dragArmed) {
      g_dragArmed = true;
      return kDragOther;
    }
    g_dragArmed = false;
    std::vector<std::wstring> paths;
    std::wstring text;
    bool hasText = DataText(data, &text);
    DataFiles(data, &paths);
    std::vector<std::string> utf8;
    for (const std::wstring& p : paths) utf8.push_back(Narrow(p.c_str(), (int)p.size()));
    std::u16string u = Utf16(text);
    g_dragData = data;
    int kind = cocoa::RunDrag(utf8, hasText ? &u : NULL,
                              (ok & DROPEFFECT_COPY ? cocoa::kDragCopy : 0) | (ok & DROPEFFECT_MOVE ? cocoa::kDragMove : 0) |
                                  (ok & DROPEFFECT_LINK ? cocoa::kDragLink : 0));
    g_dragData = NULL;
    if (kind < 0) return kDragOther;
    *effect = EffectsOf(kind) & ok;
    return kDragDone;
  }

  void Wait(DWORD timeout) override { cocoa::Wait(timeout == INFINITE ? -1 : (long)timeout); }
  void Wake() override { cocoa::Wake(); }
  void ImeReset(Window* w) override {
    if (Native* n = (Native*)w->native) cocoa::ImeReset(n->win);
  }
  void ImeCursorMoved(Window* w) override {
    if (Native* n = (Native*)w->native) cocoa::ImeMoved(n->win);
  }
};

}  // namespace

Backend* NewCocoaBackend() {
  if (!cocoa::Start()) return NULL;
  return new CocoaBackend;
}

namespace cocoa {

void OnMouse(void* owner, int kind, int button, int x, int y, unsigned mods) {
  Native* n = Valid(owner);
  if (!n) return;
  static const UINT down[] = {WM_LBUTTONDOWN, WM_RBUTTONDOWN, WM_MBUTTONDOWN};
  static const UINT up[] = {WM_LBUTTONUP, WM_RBUTTONUP, WM_MBUTTONUP};
  static const unsigned flag[] = {MK_LBUTTON, MK_RBUTTON, MK_MBUTTON};
  UINT msg = WM_MOUSEMOVE;
  if (kind == kDown) {
    msg = down[button];
    g_buttons |= flag[button];
  } else if (kind == kUp) {
    msg = up[button];
    g_buttons &= ~flag[button];
  }
  MouseInput(n->w, msg, x - n->w->rect.left, y - n->w->rect.top, Keys(mods));
}

void OnWheel(void* owner, int x, int y, double up, double right, unsigned mods) {
  static double acc[2];
  double d[2] = {up, right};
  for (int i = 0; i < 2; i++) {
    acc[i] += d[i];
    int notches = (int)acc[i];
    acc[i] -= notches;
    Native* n = Valid(owner);
    if (!notches || !n) continue;
    MouseInput(n->w, i == 0 ? WM_MOUSEWHEEL : WM_MOUSEHWHEEL, x - n->w->rect.left, y - n->w->rect.top,
               MAKEWPARAM(Keys(mods), (WORD)(short)(notches * WHEEL_DELTA)));
  }
}

bool OnKey(void* owner, int type, unsigned code, unsigned mods, const uint16_t* text, size_t textLength,
           const uint16_t* plain, size_t plainLength) {
  // The key window, or the program's active window when a popup is in
  // front of it.
  Native* n = Valid(owner);
  if (!n) {
    HWND active = GetActiveWindow();
    for (Native* c : g_natives)
      if (c->w->hwnd == active) n = c;
  }
  if (!n) return false;
  UINT vk = code < 128 ? kMacKeys[code] : 0;
  LPARAM lp = 1 | ((LPARAM)(code & 0xFF) << 16) | (Extended(code) ? (1 << 24) : 0);
  if (type == kModifiers) {
    if (!vk) return true;
    if (code == 0x39) {
      // Caps Lock reports only its state: it is pressed and let go at once.
      KeyInput(n->w, WM_KEYDOWN, vk, lp);
      KeyInput(n->w, WM_KEYUP, vk, lp);
      return true;
    }
    unsigned mod = ModifierOf(code);
    if (mod) KeyInput(n->w, (mods & mod) ? WM_KEYDOWN : WM_KEYUP, vk, lp);
    return true;
  }
  bool down = type == kKeyDown;
  // Letters and digits follow the keyboard's layout.
  if (plainLength == 1) {
    uint16_t c = plain[0];
    if (c >= 'a' && c <= 'z') vk = c - 'a' + 'A';
    else if (c >= 'A' && c <= 'Z') vk = c;
    else if (c >= '0' && c <= '9' && !(code >= 0x52 && code <= 0x5C)) vk = c;
  }
  wchar_t ch = 0;
  if (down) {
    // Alt with a letter is a menu's mnemonic, not the letter Option types.
    if (mods & kOption) {
      text = plain;
      textLength = plainLength;
    }
    if (textLength == 1) ch = text[0];
    if (ch == 0x7F) ch = '\b';
    if (ch == 0x03) ch = '\r';  // Enter
    if (ch == 0x19) ch = '\t';  // Shift+Tab
    if (ch >= 0xF700 && ch <= 0xF8FF) ch = 0;  // arrows, function keys
    if (mods & kCommand) {
      // Command works as Control: Command+C types Control+C.
      ch = (vk >= 'A' && vk <= 'Z') ? (wchar_t)(vk - 'A' + 1) : 0;
    }
  }
  if (ch) lp |= 0x02000000;  // the character comes from here, not TranslateMessage
  if (vk) KeyInput(n->w, down ? WM_KEYDOWN : WM_KEYUP, vk, lp);
  if (ch) CharInput(n->w, ch);
  return true;
}

int OnDrag(int x, int y, bool enter, const DragData& d, int allowed, unsigned mods) {
  if (enter || !g_offer) {
    if (g_offer) DesktopDragLeaveNow(g_offer);
    g_offer = MakeOffer(d);
  }
  return KindOf(DesktopDragOverNow(g_offer, POINT{x, y}, DragKeys(mods) | MK_LBUTTON, EffectsOf(allowed)));
}

void OnDragLeft() {
  if (g_offer) DesktopDragLeaveNow(g_offer);
  g_offer.reset();
}

int OnDrop(int x, int y, const DragData& d, int allowed, unsigned mods) {
  if (!g_offer) g_offer = MakeOffer(d);
  DesktopOfferPtr o = g_offer;
  g_offer.reset();
  return KindOf(DesktopDropNow(o, POINT{x, y}, DragKeys(mods), EffectsOf(allowed)));
}

// The window an input method's text is for: the key window's, or the
// program's active window when a popup is in front of it.
Native* KeyNative(void* owner) {
  Native* n = Valid(owner);
  if (!n) {
    HWND active = GetActiveWindow();
    for (Native* c : g_natives)
      if (c->w->hwnd == active) n = c;
  }
  return n;
}

void OnProcessKey(void* owner, unsigned code) {
  Native* n = KeyNative(owner);
  if (!n) return;
  LPARAM lp = 1 | ((LPARAM)(code & 0xFF) << 16) | 0x02000000;
  KeyInput(n->w, WM_KEYDOWN, VK_PROCESSKEY, lp);
}

void OnImeText(void* owner, bool commit, const uint16_t* text, size_t length, size_t cursor) {
  Native* n = KeyNative(owner);
  if (!n) return;
  // UTF-16 to characters, and the cursor with it.
  std::wstring t;
  int at = -1;
  for (size_t i = 0; i < length; i++) {
    if (i == cursor) at = (int)t.size();
    uint32_t c = text[i];
    if (c >= 0xD800 && c < 0xDC00 && i + 1 < length && text[i + 1] >= 0xDC00 && text[i + 1] < 0xE000)
      c = 0x10000 + ((c - 0xD800) << 10) + (text[++i] - 0xDC00);
    t += (wchar_t)c;
  }
  if (at < 0) at = (int)t.size();
  if (commit)
    ImeCommit(n->w, t);
  else
    ImePreedit(n->w, t, at);
}

bool OnImeRect(void* owner, int* x, int* y, int* width, int* height) {
  Native* n = KeyNative(owner);
  RECT r;
  if (!n || !ImeCursorRect(n->w, &r)) return false;
  *x = n->w->rect.left + r.left;
  *y = n->w->rect.top + r.top;
  *width = r.right - r.left;
  *height = r.bottom - r.top;
  return true;
}

void OnBecameKey(void* owner) {
  Native* n = Valid(owner);
  if (!n || n->popup) return;
  HWND h = n->w->hwnd;
  if (GetActiveWindow() != h && IsWindowEnabled(h)) SetActiveWindow(h);
}

void OnQuit() {
  // As Alt+F4 would: the active window is asked to close.
  HWND active = GetActiveWindow();
  for (Native* n : g_natives)
    if (n->w->hwnd == active && !n->popup) {
      CloseRequested(n->w);
      return;
    }
  for (Native* n : g_natives)
    if (!n->popup && n->w->Visible()) {
      CloseRequested(n->w);
      return;
    }
  PostQuitMessage(0);
}

bool BeginDraw(void* owner, const uint32_t** pixels, int* width, int* height, bool* alpha) {
  UserLock().lock();
  Native* n = Valid(owner);
  Surface* s = n && GetWindow(n->w->hwnd) ? n->w->surface : NULL;
  if (!s || s->width <= 0 || s->height <= 0) {
    UserLock().unlock();
    return false;
  }
  *alpha = Translucent(n->w);
  if (*alpha) {
    n->composed.resize((size_t)s->width * s->height);
    Composite(n->w, RECT{0, 0, s->width, s->height}, n->composed.data(), s->width);
    *pixels = (const uint32_t*)n->composed.data();
  } else {
    *pixels = (const uint32_t*)s->pixels.data();
  }
  *width = s->width;
  *height = s->height;
  return true;
}

void EndDraw() { UserLock().unlock(); }

}  // namespace cocoa

}  // namespace winport

#else

namespace winport {
Backend* NewCocoaBackend() { return NULL; }
}  // namespace winport

#endif
