// backend_web.cpp - the backend of the web (Emscripten, WebAssembly): it
// shows the top-level windows on one HTML canvas, as the DOS backend
// shows them on one VESA screen.
//
// The program runs on a worker thread (-sPROXY_TO_PTHREAD), so that
// GetMessage, DoModal and the other message loops can wait as on Windows.
// The backend composes the shown windows over a plain desktop into a copy
// of the screen in memory, in the canvas's byte order (R, G, B, A). The
// page's thread (port/web/shell.html) reads the changed part of the copy
// on each animation frame and puts it on the canvas. The page gives the
// mouse and the keys to web_mouse and web_key; the program's thread
// handles them in Wait. See docs/web.md.
//
// The screen's size is WINPORT_SCREEN=WIDTHxHEIGHT (the page sets it to
// the canvas's size); the default is 800x600.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "user.h"

#if defined(__EMSCRIPTEN__)

#include <emscripten.h>
#include <stdio.h>
#include <stdlib.h>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

namespace winport {

namespace {

// The desktop's color, where no window is (0x00RRGGBB).
const DWORD kDesktop = 0x00008080;

// One top-level window that the backend shows.
struct Native {
  Window* w = nullptr;
  bool shown = false;
  bool popup = false;
  RECT rect = {0, 0, 0, 0};  // where the screen shows it now
};

// The kinds of input that the page sends.
enum EventKind { kMouse, kKeyDown, kKeyUp, kChar };

// One input event from the page.
struct Event {
  EventKind kind;
  int x, y, buttons, mods, code;
};

// The modifier bits that the page sends with each event.
enum Mods { kShift = 1, kCtrl = 2, kAlt = 4, kCharFollows = 8 };

// Gives the common part of two rectangles (empty when they do not meet).
RECT Intersect(const RECT& a, const RECT& b) {
  return RECT{std::max(a.left, b.left), std::max(a.top, b.top), std::min(a.right, b.right),
              std::min(a.bottom, b.bottom)};
}

// Tells whether a rectangle has no area.
bool IsEmpty(const RECT& r) { return r.right <= r.left || r.bottom <= r.top; }

// Gives the smallest rectangle that holds a and b; an empty one counts for
// nothing.
RECT Union(const RECT& a, const RECT& b) {
  if (IsEmpty(a)) return b;
  if (IsEmpty(b)) return a;
  return RECT{std::min(a.left, b.left), std::min(a.top, b.top), std::max(a.right, b.right),
              std::max(a.bottom, b.bottom)};
}

// Converts a color 0x00RRGGBB to the canvas's bytes R, G, B, A, read as
// one little-endian word.
inline uint32_t ToRgba(DWORD c) { return 0xFF000000u | (c & 0xFF) << 16 | (c & 0xFF00) | (c >> 16 & 0xFF); }

struct WebBackend : Backend {
  int width, height;
  std::vector<uint32_t> screen;  // R, G, B, A; the page's thread reads it
  std::vector<Native*> natives;
  std::vector<Native*> order;  // the shown windows, back to front
  Native* grab = nullptr;      // the window that has the mouse while a button is down
  unsigned buttons = 0;
  POINT pointer = {0, 0};

  // lock guards dirty, title, events and woken, which both threads use.
  std::mutex lock;
  std::condition_variable cv;
  RECT dirty = {0, 0, 0, 0};  // the part of screen that the page has not shown
  std::string title;          // the main window's title, in UTF-8
  std::deque<Event> events;
  bool woken = false;

  // Makes the screen of w x h pixels, all desktop.
  WebBackend(int w, int h) : width(w), height(h), screen((size_t)w * h, ToRgba(kDesktop)) {
    dirty = RECT{0, 0, w, h};
  }

  const char* Name() override { return "web"; }
  SIZE ScreenSize() override { return SIZE{width, height}; }

  // Gives the Native of a window, or NULL.
  static Native* NativeOf(Window* w) { return (Native*)w->native; }

  // Tells whether a window is a menu, a drop-down or a tooltip, which is
  // shown without becoming the active window.
  static bool IsPopup(Window* w) {
    if ((w->style & WS_CAPTION) == WS_CAPTION) return false;
    if (w->exStyle & WS_EX_APPWINDOW) return false;
    return (w->style & WS_POPUP) != 0;
  }

  // Composes the rectangle r of the screen from the desktop and the shown
  // windows, and marks it for the page.
  //   r: the rectangle, in screen coordinates.
  void Compose(RECT r) {
    r = Intersect(r, RECT{0, 0, width, height});
    if (IsEmpty(r)) return;
    for (int y = r.top; y < r.bottom; y++)
      std::fill_n(&screen[(size_t)y * width + r.left], r.right - r.left, ToRgba(kDesktop));
    std::vector<DWORD> composed;
    for (Native* n : order) {
      Surface* s = n->w->surface;
      if (!s || s->width <= 0 || s->height <= 0) continue;
      RECT c = Intersect(r, n->rect);
      c.right = std::min(c.right, n->rect.left + s->width);
      c.bottom = std::min(c.bottom, n->rect.top + s->height);
      if (IsEmpty(c)) continue;
      int cw = c.right - c.left;
      bool translucent = Translucent(n->w);
      if (translucent) {
        // A layered window or one with a region: its premultiplied look
        // goes over what is behind it.
        composed.resize((size_t)cw * (c.bottom - c.top));
        RECT sr = {c.left - n->rect.left, c.top - n->rect.top, c.right - n->rect.left, c.bottom - n->rect.top};
        Composite(n->w, sr, composed.data(), cw);
      }
      for (int y = c.top; y < c.bottom; y++) {
        uint32_t* d = &screen[(size_t)y * width + c.left];
        if (!translucent) {
          const DWORD* p = &s->Row(y - n->rect.top)[c.left - n->rect.left];
          for (int x = 0; x < cw; x++) d[x] = ToRgba(p[x]);
          continue;
        }
        const DWORD* p = &composed[(size_t)(y - c.top) * cw];
        for (int x = 0; x < cw; x++) {
          unsigned ia = 255 - (p[x] >> 24);
          uint32_t b = d[x];  // R in the low byte
          unsigned rr = std::min(((p[x] >> 16) & 255) + (b & 255) * ia / 255, 255u);
          unsigned gg = std::min(((p[x] >> 8) & 255) + ((b >> 8) & 255) * ia / 255, 255u);
          unsigned bb = std::min((p[x] & 255) + ((b >> 16) & 255) * ia / 255, 255u);
          d[x] = 0xFF000000u | bb << 16 | gg << 8 | rr;
        }
      }
    }
    std::lock_guard<std::mutex> g(lock);
    dirty = Union(dirty, r);
  }

  // Finds the main window's title again: the front window with a caption
  // and no owner. The page shows it as the document's title.
  void UpdateTitle() {
    std::string t;
    for (auto it = order.rbegin(); it != order.rend(); ++it) {
      Window* w = (*it)->w;
      if (!w->owner && (w->style & WS_CAPTION) == WS_CAPTION) {
        t = Narrow(w->text.c_str());
        break;
      }
    }
    std::lock_guard<std::mutex> g(lock);
    title = t;
  }

  // Shows or hides a window: a shown window goes in front of the others.
  void Show(Window* w, bool show) override {
    Native* n = NativeOf(w);
    if (!n) {
      if (!show) return;
      n = new Native;
      n->w = w;
      n->popup = IsPopup(w);
      w->native = n;
      natives.push_back(n);
    }
    n->rect = w->rect;
    auto it = std::find(order.begin(), order.end(), n);
    if (it != order.end()) order.erase(it);
    n->shown = show;
    if (show) order.push_back(n);
    Compose(n->rect);
    UpdateTitle();
  }

  // Forgets a window, and shows what was behind it.
  void Destroy(Window* w) override {
    Native* n = NativeOf(w);
    if (!n) return;
    auto it = std::find(order.begin(), order.end(), n);
    if (it != order.end()) order.erase(it);
    natives.erase(std::find(natives.begin(), natives.end(), n));
    if (grab == n) grab = nullptr;
    w->native = nullptr;
    RECT r = n->rect;
    delete n;
    Compose(r);
    UpdateTitle();
  }

  // Shows a window at its new place or size.
  void Moved(Window* w) override {
    Native* n = NativeOf(w);
    if (!n) return;
    RECT old = n->rect;
    n->rect = w->rect;
    if (!n->shown) return;
    Compose(old);
    Compose(n->rect);
  }

  void TitleChanged(Window* /*w*/) override { UpdateTitle(); }

  void TranslucencyChanged(Window* w) override {
    Native* n = NativeOf(w);
    if (n && n->shown) Compose(n->rect);
  }

  // Shows the changed part r of a window's surface.
  void Present(Window* w, const RECT& r) override {
    Native* n = NativeOf(w);
    if (!n || !n->shown) return;
    Compose(RECT{n->rect.left + r.left, n->rect.top + r.top, n->rect.left + r.right, n->rect.top + r.bottom});
  }

  bool ReadCursor(POINT* p) override {
    *p = pointer;
    return true;
  }

  // Gives the shown window at a point of the screen, the front one first,
  // or NULL for the desktop.
  Native* WindowAt(POINT p) {
    for (auto it = order.rbegin(); it != order.rend(); ++it) {
      Native* n = *it;
      if (p.x >= n->rect.left && p.x < n->rect.right && p.y >= n->rect.top && p.y < n->rect.bottom &&
          TakesMouse(n->w, p.x - n->rect.left, p.y - n->rect.top))
        return n;
    }
    return nullptr;
  }

  // Gives the window that gets the keys: the active one, else the front one.
  Native* KeyTarget() {
    HWND active = GetActiveWindow();
    for (Native* n : natives)
      if (n->w->hwnd == active) return n;
    return order.empty() ? nullptr : order.back();
  }

  // Gives the MK_ flags for the buttons and the modifier keys.
  //   mods: the page's modifier bits (Mods).
  WPARAM Keys(int mods) const {
    WPARAM k = 0;
    if (buttons & 1) k |= MK_LBUTTON;
    if (buttons & 2) k |= MK_RBUTTON;
    if (buttons & 4) k |= MK_MBUTTON;
    if (mods & kShift) k |= MK_SHIFT;
    if (mods & kCtrl) k |= MK_CONTROL;
    return k;
  }

  // Gives a mouse event to the window under the pointer, or to the window
  // that has the mouse while a button is down.
  void HandleMouse(const Event& e) {
    POINT p = {e.x, e.y};
    if (p.x != pointer.x || p.y != pointer.y) {
      pointer = p;
      Native* n = grab ? grab : WindowAt(p);
      if (n) MouseInput(n->w, WM_MOUSEMOVE, p.x - n->rect.left, p.y - n->rect.top, Keys(e.mods));
    }
    static const UINT kDown[3] = {WM_LBUTTONDOWN, WM_RBUTTONDOWN, WM_MBUTTONDOWN};
    static const UINT kUp[3] = {WM_LBUTTONUP, WM_RBUTTONUP, WM_MBUTTONUP};
    for (int b = 0; b < 3; b++) {
      unsigned bit = 1u << b;
      if (!(((unsigned)e.buttons ^ buttons) & bit)) continue;
      bool down = (e.buttons & bit) != 0;
      buttons ^= bit;
      Native* n = grab ? grab : WindowAt(p);
      if (down && !grab) {
        grab = n;
        if (n && !n->popup && order.back() != n) {
          // A click brings its window to the front.
          order.erase(std::find(order.begin(), order.end(), n));
          order.push_back(n);
          Compose(n->rect);
        }
      }
      if (n) MouseInput(n->w, down ? kDown[b] : kUp[b], p.x - n->rect.left, p.y - n->rect.top, Keys(e.mods));
      if (!buttons) grab = nullptr;
    }
  }

  // Gives a key or a character to the active window. The page sends a
  // key's character itself, after the key (kCharFollows), because only
  // the browser knows the keyboard's layout.
  void HandleKey(const Event& e) {
    Native* n = KeyTarget();
    if (!n) return;
    if (e.kind == kChar) {
      CharInput(n->w, (wchar_t)e.code);
      return;
    }
    bool alt = (e.mods & kAlt) != 0;
    LPARAM lp = 1 | (alt ? (1 << 29) : 0);
    if (e.kind == kKeyDown) {
      // The character comes from the page, so TranslateMessage makes none.
      if (e.mods & kCharFollows) lp |= 0x02000000;
      KeyInput(n->w, alt ? WM_SYSKEYDOWN : WM_KEYDOWN, (UINT)e.code, lp);
    } else {
      KeyInput(n->w, alt ? WM_SYSKEYUP : WM_KEYUP, (UINT)e.code, lp | 0xC0000000);
    }
  }

  // Waits up to timeout ms for input or Wake, and handles the input.
  void Wait(DWORD timeout) override {
    std::deque<Event> got;
    {
      std::unique_lock<std::mutex> g(lock);
      auto ready = [this] { return woken || !events.empty(); };
      if (timeout == INFINITE)
        cv.wait(g, ready);
      else
        cv.wait_for(g, std::chrono::milliseconds(timeout), ready);
      woken = false;
      got.swap(events);
    }
    for (const Event& e : got) {
      if (e.kind == kMouse)
        HandleMouse(e);
      else
        HandleKey(e);
    }
  }

  // Makes Wait return.
  void Wake() override {
    std::lock_guard<std::mutex> g(lock);
    woken = true;
    cv.notify_all();
  }

  // Adds an event from the page's thread, and wakes Wait.
  void Push(const Event& e) {
    std::lock_guard<std::mutex> g(lock);
    events.push_back(e);
    cv.notify_all();
  }
};

WebBackend* gWeb = nullptr;

}  // namespace

Backend* NewWebBackend() {
  int w = 800, h = 600;
  const char* s = getenv("WINPORT_SCREEN");
  int sw, sh;
  if (s && sscanf(s, "%dx%d", &sw, &sh) == 2 && sw > 0 && sh > 0) w = sw, h = sh;
  gWeb = new WebBackend(w, h);
  return gWeb;
}

}  // namespace winport

// The page's side (port/web/shell.html) calls these from its own thread.
extern "C" {

// Gives the address of the screen (R, G, B, A, a row after a row), or 0
// before the program has shown anything.
EMSCRIPTEN_KEEPALIVE uint32_t* web_screen() { return winport::gWeb ? winport::gWeb->screen.data() : nullptr; }

// Gives the screen's width in pixels.
EMSCRIPTEN_KEEPALIVE int web_screen_width() { return winport::gWeb ? winport::gWeb->width : 0; }

// Gives the part of the screen that changed since the last call, as four
// ints (left, top, right, bottom), and forgets it; or 0 when none did.
EMSCRIPTEN_KEEPALIVE const int* web_take_dirty() {
  static int r[4];
  if (!winport::gWeb) return nullptr;
  std::lock_guard<std::mutex> g(winport::gWeb->lock);
  RECT& d = winport::gWeb->dirty;
  if (winport::IsEmpty(d)) return nullptr;
  r[0] = d.left, r[1] = d.top, r[2] = d.right, r[3] = d.bottom;
  d = RECT{0, 0, 0, 0};
  return r;
}

// Copies the main window's title (UTF-8) into buf, and gives its length.
//   buf, size: the page's buffer and its size in bytes.
EMSCRIPTEN_KEEPALIVE int web_title(char* buf, int size) {
  if (!winport::gWeb || size <= 0) return 0;
  std::lock_guard<std::mutex> g(winport::gWeb->lock);
  int n = std::min((int)winport::gWeb->title.size(), size - 1);
  memcpy(buf, winport::gWeb->title.data(), n);
  buf[n] = 0;
  return n;
}

// Gives the mouse to the program.
//   x, y: the pointer on the canvas, in pixels.
//   buttons: 1 left, 2 right, 4 middle (as MouseEvent.buttons).
//   mods: 1 Shift, 2 Ctrl, 4 Alt.
EMSCRIPTEN_KEEPALIVE void web_mouse(int x, int y, int buttons, int mods) {
  if (winport::gWeb) winport::gWeb->Push(winport::Event{winport::kMouse, x, y, buttons, mods, 0});
}

// Gives a key or a character to the program.
//   kind: 1 key down, 2 key up (code = the virtual key), 3 a character
//         (code = a UTF-16 unit).
//   mods: 1 Shift, 2 Ctrl, 4 Alt, 8 a character follows this key.
EMSCRIPTEN_KEEPALIVE void web_key(int kind, int code, int mods) {
  if (winport::gWeb && kind >= 1 && kind <= 3)
    winport::gWeb->Push(winport::Event{(winport::EventKind)kind, 0, 0, 0, mods, code});
}
}

#endif  // __EMSCRIPTEN__
