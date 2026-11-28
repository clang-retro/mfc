// backend_haiku.cpp - the window manager's half of the Haiku backend,
// which shows top-level windows on Haiku (see haiku.h and haiku_be.cpp).
//
// The keys are those of a PC keyboard, as Haiku names them: Control is
// Control, the Alt key (Haiku's Command key, by default) is Alt, and the
// Windows key (Haiku's Option key) is the Windows key. Thus Control+C
// copies and Alt+F opens the File menu, as on Windows.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#include "user.h"

#if defined(__HAIKU__)

#include "haiku.h"

#include <set>

namespace winport {

namespace {

struct Native {
  Window* w = NULL;
  haiku::Win* win = NULL;
  bool popup = false;
};

std::set<Native*> g_natives;

// The window of an owner that the other half gives, or NULL when that
// window has gone.
Native* Valid(void* owner) {
  Native* n = (Native*)owner;
  return g_natives.count(n) ? n : NULL;
}

// The window that keys go to: the owner's, or the program's active
// window when a popup is in front of it.
Native* KeyNative(void* owner) {
  Native* n = Valid(owner);
  if (n && !n->popup) return n;
  HWND active = GetActiveWindow();
  for (Native* c : g_natives)
    if (c->w->hwnd == active) return c;
  return n;
}

// The keys by Haiku's key code, which names a place on the keyboard
// rather than what the key types. With Num Lock off, the keys of the
// numeric keypad are those of kKeypadNav.
const BYTE kHaikuKeys[0x6A] = {
    0, VK_ESCAPE, VK_F1, VK_F2, VK_F3, VK_F4, VK_F5, VK_F6,                                     // 0x00
    VK_F7, VK_F8, VK_F9, VK_F10, VK_F11, VK_F12, VK_SNAPSHOT, VK_SCROLL,                        // 0x08
    VK_PAUSE, VK_OEM_3, '1', '2', '3', '4', '5', '6',                                           // 0x10
    '7', '8', '9', '0', VK_OEM_MINUS, VK_OEM_PLUS, VK_BACK, VK_INSERT,                          // 0x18
    VK_HOME, VK_PRIOR, VK_NUMLOCK, VK_DIVIDE, VK_MULTIPLY, VK_SUBTRACT, VK_TAB, 'Q',            // 0x20
    'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O',                                                     // 0x28
    'P', VK_OEM_4, VK_OEM_6, VK_OEM_5, VK_DELETE, VK_END, VK_NEXT, VK_NUMPAD7,                  // 0x30
    VK_NUMPAD8, VK_NUMPAD9, VK_ADD, VK_CAPITAL, 'A', 'S', 'D', 'F',                             // 0x38
    'G', 'H', 'J', 'K', 'L', VK_OEM_1, VK_OEM_7, VK_RETURN,                                     // 0x40
    VK_NUMPAD4, VK_NUMPAD5, VK_NUMPAD6, VK_LSHIFT, 'Z', 'X', 'C', 'V',                          // 0x48
    'B', 'N', 'M', VK_OEM_COMMA, VK_OEM_PERIOD, VK_OEM_2, VK_RSHIFT, VK_UP,                     // 0x50
    VK_NUMPAD1, VK_NUMPAD2, VK_NUMPAD3, VK_RETURN, VK_LCONTROL, VK_LMENU, VK_SPACE, VK_RMENU,   // 0x58
    VK_RCONTROL, VK_LEFT, VK_DOWN, VK_RIGHT, VK_NUMPAD0, VK_DECIMAL, VK_LWIN, VK_RWIN,          // 0x60
    VK_APPS, VK_OEM_102,                                                                        // 0x68
};

// A key of the numeric keypad with Num Lock off: the key it works as.
UINT KeypadNav(unsigned code) {
  switch (code) {
    case 0x37: return VK_HOME;
    case 0x38: return VK_UP;
    case 0x39: return VK_PRIOR;
    case 0x48: return VK_LEFT;
    case 0x49: return VK_CLEAR;
    case 0x4A: return VK_RIGHT;
    case 0x58: return VK_END;
    case 0x59: return VK_DOWN;
    case 0x5A: return VK_NEXT;
    case 0x64: return VK_INSERT;
    case 0x65: return VK_DELETE;
  }
  return 0;
}

// Whether Windows marks a key as extended (bit 24 of lParam): the
// arrows and the block above them, the right Control and Alt, the
// keypad's divide and Enter, and the Windows and menu keys.
bool Extended(unsigned code) {
  switch (code) {
    case 0x1F: case 0x20: case 0x21: case 0x34: case 0x35: case 0x36:  // Insert to Page Down
    case 0x57: case 0x61: case 0x62: case 0x63:                        // the arrows
    case 0x5F: case 0x60:                                              // right Alt and Control
    case 0x23: case 0x5B:                                              // keypad / and Enter
    case 0x66: case 0x67: case 0x68: case 0x0E:                        // Windows, menu, Print Screen
      return true;
  }
  return false;
}

// The first character of UTF-8 text, or 0.
wchar_t FirstChar(const std::string& s) {
  if (s.empty()) return 0;
  std::wstring w = Widen(s.c_str(), (int)s.size());
  return w.empty() ? 0 : w[0];
}

struct HaikuBackend : Backend {
  const char* Name() override { return "haiku"; }

  // Gives the size of the screen.
  SIZE ScreenSize() override {
    int w, h;
    haiku::ScreenSize(&w, &h);
    return SIZE{w, h};
  }

  // Gives the screen without the Deskbar.
  RECT WorkArea() override {
    int x, y, w, h;
    haiku::WorkArea(&x, &y, &w, &h);
    return RECT{x, y, x + w, y + h};
  }

  // Menus, drop-downs and tooltips float; windows with a caption, or
  // shown in the Deskbar, are ordinary windows.
  static bool IsPopup(Window* w) {
    if ((w->style & WS_CAPTION) == WS_CAPTION) return false;
    if (w->exStyle & WS_EX_APPWINDOW) return false;
    return (w->style & WS_POPUP) != 0;
  }

  // Gives the window's title to Haiku, which shows it in the Deskbar.
  static void SetTitle(Native* n) { haiku::SetTitle(n->win, Narrow(n->w->text.c_str(), (int)n->w->text.size())); }

  // Copies the part r of the window's surface to the Haiku window.
  static void Put(Native* n, const RECT& r) {
    Surface* s = n->w->surface;
    if (!s || s->width <= 0 || s->height <= 0) return;
    haiku::Blit(n->win, (const uint32_t*)s->pixels.data(), s->width, s->width, s->height, r.left, r.top,
                r.right - r.left, r.bottom - r.top);
  }

  // Shows or hides a top-level window. Makes its Haiku window when necessary.
  void Show(Window* w, bool show) override {
    Native* n = (Native*)w->native;
    if (!n) {
      if (!show) return;
      n = new Native;
      n->w = w;
      n->popup = IsPopup(w);
      RECT r = w->rect;
      g_natives.insert(n);
      n->win = haiku::Create(n, r.left, r.top, r.right - r.left, r.bottom - r.top, n->popup);
      w->native = n;
      SetTitle(n);
    }
    if (show && w->surface) Put(n, RECT{0, 0, w->surface->width, w->surface->height});
    haiku::Show(n->win, !show ? haiku::kHide : (n->popup || (w->style & WS_DISABLED)) ? haiku::kShow : haiku::kShowKey);
  }

  // Releases the Haiku window of a top-level window.
  void Destroy(Window* w) override {
    Native* n = (Native*)w->native;
    if (!n) return;
    haiku::Destroy(n->win);
    g_natives.erase(n);
    w->native = NULL;
    delete n;
  }

  // Moves and resizes the Haiku window to the window's rectangle.
  void Moved(Window* w) override {
    Native* n = (Native*)w->native;
    if (!n) return;
    RECT r = w->rect;
    haiku::SetFrame(n->win, r.left, r.top, r.right - r.left, r.bottom - r.top);
  }

  // Sets the Haiku window's title to the window's text.
  void TitleChanged(Window* w) override {
    if (Native* n = (Native*)w->native) SetTitle(n);
  }

  // Copies the part r of the window's surface to the screen.
  void Present(Window* w, const RECT& r) override {
    if (Native* n = (Native*)w->native) Put(n, r);
  }

  // Sets the pointer's shape from a cursor handle.
  void SetCursor(HCURSOR h) override {
    CursorPicture p;
    bool have = h && CursorImage(h, &p);
    if (!have) p.systemId = 32512;
    haiku::SetCursor(!h, p.systemId, (const uint32_t*)p.argb.data(), p.width, p.height, p.hotspot.x, p.hotspot.y);
  }

  uint32_t clipboardCount = 0;  // the system clipboard's, when this program last set it
  bool clipboardSet = false;

  // Tells if another program changed the clipboard since generation.
  bool ClipboardForeign(DWORD* generation) override {
    uint32_t count = haiku::ClipboardCount();
    if (clipboardSet && count == clipboardCount) return false;
    *generation = (DWORD)count;
    return true;
  }

  // Gives the system clipboard's text.
  bool ClipboardFetch(std::wstring* text) override {
    std::string u;
    if (!haiku::ClipboardText(&u)) return false;
    *text = Widen(u.c_str(), (int)u.size());
    return true;
  }

  // Puts the program's text on the system clipboard.
  void ClipboardOwn(const std::wstring& text) override {
    clipboardCount = haiku::SetClipboardText(Narrow(text.c_str(), (int)text.size()));
    clipboardSet = true;
  }

  void Wait(DWORD timeout) override { haiku::Wait(timeout == INFINITE ? -1 : (long)timeout); }
  void Wake() override { haiku::Wake(); }
};

unsigned g_buttons;  // MK_ flags of the buttons down

// The MK_ flags of the buttons and of Shift and Control.
WPARAM Keys(unsigned mods) {
  WPARAM k = g_buttons;
  if (mods & haiku::kShift) k |= MK_SHIFT;
  if (mods & haiku::kControl) k |= MK_CONTROL;
  return k;
}

}  // namespace

// Makes the Haiku backend. NULL when there is no app_server.
Backend* NewHaikuBackend() {
  if (!haiku::Start()) return NULL;
  return new HaikuBackend;
}

namespace haiku {

// Sends a mouse move or button to the window manager.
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
  // A disabled window (the owner of a modal dialog) takes no mouse
  // input. A click on it brings its last active popup to the front, as
  // on Windows.
  if ((n->w->style & WS_DISABLED) && !GetCapture()) {
    if (kind != kDown) return;
    Native* pop = n;
    HWND h = GetLastActivePopup(n->w->hwnd);
    for (Native* p : g_natives)
      if (p->w->hwnd == h && h != n->w->hwnd && IsWindowEnabled(h)) pop = p;
    if (pop != n) {
      SetForegroundWindow(pop->w->hwnd);
      haiku::Show(pop->win, kShowKey);
    }
    return;
  }
  MouseInput(n->w, msg, x, y, Keys(mods));
}

// Sends the wheel's notches to the window manager, keeping fractions.
void OnWheel(void* owner, int x, int y, double up, double right, unsigned mods) {
  static double acc[2];
  double d[2] = {up, right};
  for (int i = 0; i < 2; i++) {
    acc[i] += d[i];
    int notches = (int)acc[i];
    acc[i] -= notches;
    Native* n = Valid(owner);
    if (!notches || !n) continue;
    MouseInput(n->w, i == 0 ? WM_MOUSEWHEEL : WM_MOUSEHWHEEL, x, y,
               MAKEWPARAM(Keys(mods), (WORD)(short)(notches * WHEEL_DELTA)));
  }
}

// Sends a key, and the character it types, to the window manager.
void OnKey(void* owner, bool down, unsigned code, unsigned mods, const std::string& text, unsigned rawChar) {
  Native* n = KeyNative(owner);
  if (!n) return;
  UINT vk = code < sizeof kHaikuKeys ? kHaikuKeys[code] : 0;
  bool keypad = KeypadNav(code) != 0;
  if (keypad && !(mods & kNumLock)) vk = KeypadNav(code);
  // The modifier keys come as OnModifier, and Caps Lock as its state.
  switch (vk) {
    case VK_LSHIFT: case VK_RSHIFT: case VK_LCONTROL: case VK_RCONTROL:
    case VK_LMENU: case VK_RMENU: case VK_LWIN: case VK_RWIN: case VK_CAPITAL:
      return;
  }
  // Letters and digits follow the keyboard's layout.
  if (!keypad) {
    unsigned c = rawChar;
    if (c >= 'a' && c <= 'z') vk = c - 'a' + 'A';
    else if (c >= 'A' && c <= 'Z') vk = c;
    else if (c >= '0' && c <= '9') vk = c;
  }
  LPARAM lp = 1 | ((LPARAM)(code & 0xFF) << 16) | (Extended(code) ? (1 << 24) : 0);
  wchar_t ch = 0;
  if (down) {
    switch (vk) {
      case VK_BACK: ch = '\b'; break;
      case VK_RETURN: ch = '\r'; break;
      case VK_TAB: ch = '\t'; break;
      case VK_ESCAPE: ch = 0x1B; break;
      default:
        ch = FirstChar(text);
        // Haiku's characters for the arrows, Home, Delete and the
        // function keys: Windows types none.
        if (ch < 0x20 || ch == 0x7F) ch = 0;
        if (keypad && !(mods & kNumLock)) ch = 0;
        break;
    }
    // Control with a letter types the control character.
    if ((mods & kControl) && vk >= 'A' && vk <= 'Z') ch = (wchar_t)(vk - 'A' + 1);
    // Alt with a key is a menu's mnemonic: the character with no
    // modifiers, as WM_SYSCHAR has it.
    if ((mods & kAlt) && !(mods & kControl) && rawChar >= 0x20 && rawChar < 0x7F) ch = (wchar_t)rawChar;
  }
  if (ch) lp |= 0x02000000;  // the character comes from here, not TranslateMessage
  if (vk) KeyInput(n->w, down ? WM_KEYDOWN : WM_KEYUP, vk, lp);
  if (ch) CharInput(n->w, ch);
}

// Sends a modifier key (Shift, Control, Alt or Windows) to the window manager.
void OnModifier(void* owner, unsigned mod, bool right, bool down) {
  Native* n = KeyNative(owner);
  if (!n) return;
  UINT vk = 0;
  unsigned code = 0;
  switch (mod) {
    case kShift: vk = right ? VK_RSHIFT : VK_LSHIFT, code = right ? 0x56 : 0x4B; break;
    case kControl: vk = right ? VK_RCONTROL : VK_LCONTROL, code = right ? 0x60 : 0x5C; break;
    case kAlt: vk = right ? VK_RMENU : VK_LMENU, code = right ? 0x5F : 0x5D; break;
    case kWin: vk = right ? VK_RWIN : VK_LWIN, code = right ? 0x67 : 0x66; break;
    case kCapsLock: vk = VK_CAPITAL, code = 0x3B; break;
  }
  if (!vk) return;
  LPARAM lp = 1 | ((LPARAM)code << 16) | (Extended(code) ? (1 << 24) : 0);
  if (mod == kCapsLock) {
    // Caps Lock reports only its state: it is pressed and let go at once.
    KeyInput(n->w, WM_KEYDOWN, vk, lp);
    KeyInput(n->w, WM_KEYUP, vk, lp);
    return;
  }
  KeyInput(n->w, down ? WM_KEYDOWN : WM_KEYUP, vk, lp);
}

// Tells the window manager that the window became active, or is no longer.
void OnActivated(void* owner, bool active) {
  Native* n = Valid(owner);
  if (!n || n->popup || !active) return;
  HWND h = n->w->hwnd;
  if (GetActiveWindow() != h && IsWindowEnabled(h)) SetActiveWindow(h);
}

// Asks the active window to close, when the system asks the program to quit.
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

}  // namespace haiku

}  // namespace winport

#else

namespace winport {
Backend* NewHaikuBackend() { return NULL; }
}  // namespace winport

#endif
