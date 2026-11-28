// haiku_be.cpp - the Interface Kit's half of the Haiku backend, which
// shows top-level windows on Haiku (see haiku.h and backend_haiku.cpp).
//
// Each top-level window is a BWindow with no border and one BView, which
// draws a BBitmap: the window's pixels, as Blit copies them there. The
// application (BApplication) runs in a thread of its own, and each
// window in its own thread, as the Interface Kit does it. Their input
// goes into one queue, which Wait empties on the program's thread.
//
// After Create, the program's threads never lock a window: they send the
// window a message, and the window does the work in its own thread. A
// window's thread never takes the window manager's lock. Thus the two
// cannot wait for each other.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: AGPL-3.0-only
#if defined(__HAIKU__)

#include "haiku.h"

#include <Application.h>
#include <Bitmap.h>
#include <Clipboard.h>
#include <Cursor.h>
#include <Deskbar.h>
#include <Message.h>
#include <Messenger.h>
#include <OS.h>
#include <Screen.h>
#include <View.h>
#include <Window.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

namespace winport {
namespace haiku {

namespace {

// The messages that the program's thread sends to a window.
enum : uint32 {
  kMsgShow = 'wpSh',
  kMsgHide = 'wpHi',
  kMsgFrame = 'wpFr',
  kMsgTitle = 'wpTi',
  kMsgDraw = 'wpDr',
  kMsgQuit = 'wpQu',
};

// The queue of input for the program's thread.
std::mutex g_queueLock;
std::condition_variable g_queueCv;
std::deque<std::function<void()>> g_queue;
bool g_woken = false;

// Puts a call in the queue, for Wait to make on the program's thread.
void Post(std::function<void()> f) {
  {
    std::lock_guard<std::mutex> g(g_queueLock);
    g_queue.push_back(std::move(f));
  }
  g_queueCv.notify_all();
}

// The modifiers of a Haiku message as haiku.h has them. Haiku's Control
// is Control, its Command (the Alt key, by default) is Alt, and its
// Option (the Windows key) is the Windows key.
unsigned Mods(uint32 m) {
  unsigned r = 0;
  if (m & B_SHIFT_KEY) r |= kShift;
  if (m & B_CONTROL_KEY) r |= kControl;
  if (m & B_COMMAND_KEY) r |= kAlt;
  if (m & B_OPTION_KEY) r |= kWin;
  if (m & B_CAPS_LOCK) r |= kCapsLock;
  if (m & B_NUM_LOCK) r |= kNumLock;
  return r;
}

// The modifiers of the message that the window handles now, or of the
// keyboard when there is none.
unsigned CurrentMods(BWindow* w) {
  BMessage* m = w ? w->CurrentMessage() : NULL;
  int32 mods;
  if (m && m->FindInt32("modifiers", &mods) == B_OK) return Mods((uint32)mods);
  return Mods(modifiers());
}

// What a window draws: its pixels, which both threads use, with a lock.
struct Canvas {
  std::mutex lock;
  BBitmap* bitmap = NULL;
  BRect dirty;  // the part to draw, not yet drawn (invalid for none)
  bool pending = false;  // a kMsgDraw is on its way
  ~Canvas() { delete bitmap; }
};

// The view that draws the window's pixels and takes the mouse.
class WinportView : public BView {
 public:
  // A view that fills its window, with the canvas that it draws.
  WinportView(BRect frame, void* owner, std::shared_ptr<Canvas> canvas)
      : BView(frame, "winport", B_FOLLOW_ALL, B_WILL_DRAW), owner_(owner), canvas_(canvas) {
    SetViewColor(B_TRANSPARENT_COLOR);
    SetDrawingMode(B_OP_COPY);
  }

  // Draws the part of the canvas that the Interface Kit asks for.
  void Draw(BRect update) override {
    std::lock_guard<std::mutex> g(canvas_->lock);
    if (canvas_->bitmap) {
      BRect r = update & canvas_->bitmap->Bounds();
      if (r.IsValid()) DrawBitmap(canvas_->bitmap, r, r);
      Sync();
    }
  }

  // A button goes down: the view takes the mouse until all go up, as
  // Windows does with a capture.
  void MouseDown(BPoint where) override {
    SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
    Buttons(where);
  }
  // A button goes up.
  void MouseUp(BPoint where) override { Buttons(where); }
  // The mouse moves, over the view or (with buttons down) anywhere.
  void MouseMoved(BPoint where, uint32 /*transit*/, const BMessage* /*drag*/) override {
    void* o = owner_;
    int x = (int)where.x, y = (int)where.y;
    unsigned mods = CurrentMods(Window());
    Post([=] { OnMouse(o, kMove, 0, x, y, mods); });
  }

  // The wheel, as notches (Haiku's positive y is down).
  void MessageReceived(BMessage* m) override {
    if (m->what == B_MOUSE_WHEEL_CHANGED) {
      float dx = 0, dy = 0;
      m->FindFloat("be:wheel_delta_x", &dx);
      m->FindFloat("be:wheel_delta_y", &dy);
      BPoint where;
      uint32 buttons;
      GetMouse(&where, &buttons, false);
      void* o = owner_;
      int x = (int)where.x, y = (int)where.y;
      unsigned mods = CurrentMods(Window());
      Post([=] { OnWheel(o, x, y, -dy, dx, mods); });
      return;
    }
    BView::MessageReceived(m);
  }

 private:
  // The buttons of the current message against those down before: a
  // down or an up for each one that changed.
  void Buttons(BPoint where) {
    BMessage* m = Window()->CurrentMessage();
    int32 now = 0;
    if (m) m->FindInt32("buttons", &now);
    void* o = owner_;
    int x = (int)where.x, y = (int)where.y;
    unsigned mods = CurrentMods(Window());
    static const int32 kButton[3] = {B_PRIMARY_MOUSE_BUTTON, B_SECONDARY_MOUSE_BUTTON, B_TERTIARY_MOUSE_BUTTON};
    for (int b = 0; b < 3; b++) {
      bool was = (buttons_ & kButton[b]) != 0, is = (now & kButton[b]) != 0;
      if (was == is) continue;
      int kind = is ? kDown : kUp;
      Post([=] { OnMouse(o, kind, b, x, y, mods); });
    }
    buttons_ = now;
  }

  void* owner_;
  std::shared_ptr<Canvas> canvas_;
  int32 buttons_ = 0;
};

// A top-level window: a BWindow with no border, which takes the keys
// before the Interface Kit's shortcuts can.
class WinportWindow : public BWindow {
 public:
  // A window at frame (on the screen), ordinary or a popup.
  WinportWindow(BRect frame, void* owner, bool popup, std::shared_ptr<Canvas> canvas)
      : BWindow(frame, "", B_NO_BORDER_WINDOW_LOOK, popup ? B_FLOATING_APP_WINDOW_FEEL : B_NORMAL_WINDOW_FEEL,
                B_WILL_ACCEPT_FIRST_CLICK | B_NOT_ANCHORED_ON_ACTIVATE |
                    (popup ? (B_AVOID_FOCUS | B_NOT_MOVABLE | B_NOT_RESIZABLE) : 0)),
        owner_(owner),
        canvas_(canvas) {
    view_ = new WinportView(Bounds(), owner, canvas);
    AddChild(view_);
  }

  // The keys and the modifiers go to the program as they come: no
  // shortcuts of the Interface Kit (Alt+Q, Alt+W) take them first.
  void DispatchMessage(BMessage* m, BHandler* target) override {
    switch (m->what) {
      case B_KEY_DOWN: case B_UNMAPPED_KEY_DOWN: case B_KEY_UP: case B_UNMAPPED_KEY_UP: {
        int32 key = 0, mods = 0, raw = 0;
        m->FindInt32("key", &key);
        m->FindInt32("modifiers", &mods);
        m->FindInt32("raw_char", &raw);
        const char* bytes = NULL;
        m->FindString("bytes", &bytes);
        std::string text = bytes ? bytes : "";
        bool down = m->what == B_KEY_DOWN || m->what == B_UNMAPPED_KEY_DOWN;
        void* o = owner_;
        unsigned code = (unsigned)key, md = Mods((uint32)mods), rc = (unsigned)raw;
        Post([=] { OnKey(o, down, code, md, text, rc); });
        return;
      }
      case B_MODIFIERS_CHANGED: {
        int32 now = 0, old = 0;
        m->FindInt32("modifiers", &now);
        m->FindInt32("be:old_modifiers", &old);
        Modifiers((uint32)old, (uint32)now);
        return;
      }
    }
    BWindow::DispatchMessage(m, target);
  }

  // The program's requests (haiku.h), in the window's thread.
  void MessageReceived(BMessage* m) override {
    switch (m->what) {
      case kMsgShow: {
        if (IsHidden()) Show();
        if (m->GetBool("activate", false)) Activate(true);
        return;
      }
      case kMsgHide:
        if (!IsHidden()) Hide();
        return;
      case kMsgFrame: {
        BRect r;
        if (m->FindRect("frame", &r) == B_OK) {
          MoveTo(r.LeftTop());
          ResizeTo(r.Width(), r.Height());
        }
        return;
      }
      case kMsgTitle: {
        const char* t = NULL;
        if (m->FindString("title", &t) == B_OK) SetTitle(t);
        return;
      }
      case kMsgDraw: {
        BRect r;
        {
          std::lock_guard<std::mutex> g(canvas_->lock);
          r = canvas_->dirty;
          canvas_->dirty = BRect();
          canvas_->pending = false;
        }
        if (r.IsValid()) view_->Invalidate(r);
        return;
      }
      case kMsgQuit:
        Quit();
        return;
    }
    BWindow::MessageReceived(m);
  }

  // The window becomes active, or is no longer.
  void WindowActivated(bool active) override {
    void* o = owner_;
    if (active) view_->MakeFocus(true);
    Post([=] { OnActivated(o, active); });
  }

  // A window with no border has no close button: the program decides
  // when it goes (kMsgQuit), not the Interface Kit.
  bool QuitRequested() override { return false; }

 private:
  // A key for each modifier that changed, and Caps Lock (a state that
  // the key turns on and off).
  void Modifiers(uint32 old, uint32 now) {
    struct Bit {
      uint32 bit;
      unsigned mod;
      bool right;
    };
    static const Bit kBits[] = {
        {B_LEFT_SHIFT_KEY, kShift, false},     {B_RIGHT_SHIFT_KEY, kShift, true},
        {B_LEFT_CONTROL_KEY, kControl, false}, {B_RIGHT_CONTROL_KEY, kControl, true},
        {B_LEFT_COMMAND_KEY, kAlt, false},     {B_RIGHT_COMMAND_KEY, kAlt, true},
        {B_LEFT_OPTION_KEY, kWin, false},      {B_RIGHT_OPTION_KEY, kWin, true},
    };
    void* o = owner_;
    for (const Bit& b : kBits) {
      bool was = (old & b.bit) != 0, is = (now & b.bit) != 0;
      if (was == is) continue;
      unsigned mod = b.mod;
      bool right = b.right;
      Post([=] { OnModifier(o, mod, right, is); });
    }
    if ((old ^ now) & B_CAPS_LOCK) Post([=] { OnModifier(o, kCapsLock, false, true); });
  }

  void* owner_;
  std::shared_ptr<Canvas> canvas_;
  WinportView* view_;
};

// The application: it runs in its own thread (AppThread) and tells the
// program when the system asks it to quit.
class WinportApp : public BApplication {
 public:
  // The application, with its MIME signature; status tells whether the
  // app_server took it.
  WinportApp(const char* signature, status_t* status) : BApplication(signature, status) {}
  // The Deskbar's Quit, or shutdown: the program decides (OnQuit).
  bool QuitRequested() override {
    Post([] { OnQuit(); });
    return false;
  }
};

sem_id g_started = -1;
status_t g_status = B_ERROR;

// The application's signature: WINPORT_HAIKU_SIGNATURE, or one made from
// the program's name ("application/x-vnd.winport-dmodem-win32").
std::string Signature() {
  if (const char* s = getenv("WINPORT_HAIKU_SIGNATURE"))
    if (*s) return s;
  std::string name = "program";
  image_info info;
  int32 cookie = 0;
  while (get_next_image_info(B_CURRENT_TEAM, &cookie, &info) == B_OK) {
    if (info.type != B_APP_IMAGE) continue;
    const char* base = strrchr(info.name, '/');
    name = base ? base + 1 : info.name;
    break;
  }
  std::string sig = "application/x-vnd.winport-";
  for (char c : name) sig += ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) ? c : '-';
  return sig;
}

// The application's thread: makes the BApplication and runs it until
// the process ends.
int32 AppThread(void*) {
  std::string sig = Signature();
  WinportApp* app = new WinportApp(sig.c_str(), &g_status);
  release_sem(g_started);
  if (g_status != B_OK) {
    delete app;
    return 0;
  }
  app->Run();
  return 0;
}

}  // namespace

// The handle that the window manager keeps for a window.
struct Win {
  WinportWindow* window;
  BMessenger to;
  std::shared_ptr<Canvas> canvas;
  bool popup = false;
};

// Starts the BApplication in a thread of its own (see haiku.h).
bool Start() {
  static bool started = false, ok = false;
  if (started) return ok;
  started = true;
  if (be_app) {
    // The program has its own BApplication.
    ok = true;
    return ok;
  }
  g_started = create_sem(0, "winport start");
  thread_id t = spawn_thread(AppThread, "winport application", B_NORMAL_PRIORITY, NULL);
  if (t < 0) return false;
  resume_thread(t);
  acquire_sem(g_started);
  delete_sem(g_started);
  ok = g_status == B_OK && be_app;
  if (!ok) fprintf(stderr, "winport: no app_server; windows stay in memory\n");
  return ok;
}

// Gives the size of the main screen in pixels.
void ScreenSize(int* width, int* height) {
  BScreen s(B_MAIN_SCREEN_ID);
  BRect f = s.IsValid() ? s.Frame() : BRect(0, 0, 1023, 767);
  *width = (int)f.Width() + 1;
  *height = (int)f.Height() + 1;
}

// Gives the screen without the Deskbar, when the Deskbar is on one edge.
void WorkArea(int* x, int* y, int* width, int* height) {
  int w, h;
  ScreenSize(&w, &h);
  BRect area(0, 0, w, h);
  BDeskbar deskbar;
  if (deskbar.IsRunning()) {
    BRect d = deskbar.Frame();
    switch (deskbar.Location()) {
      case B_DESKBAR_TOP: area.top = d.bottom + 1; break;
      case B_DESKBAR_BOTTOM: area.bottom = d.top; break;
      case B_DESKBAR_LEFT_TOP: case B_DESKBAR_LEFT_BOTTOM:
        if (deskbar.IsExpanded()) area.left = d.right + 1;
        break;
      case B_DESKBAR_RIGHT_TOP: case B_DESKBAR_RIGHT_BOTTOM:
        if (deskbar.IsExpanded()) area.right = d.left;
        break;
    }
  }
  *x = (int)area.left;
  *y = (int)area.top;
  *width = (int)(area.right - area.left);
  *height = (int)(area.bottom - area.top);
}

// Makes a hidden window with no border for the owner.
Win* Create(void* owner, int x, int y, int width, int height, bool popup) {
  Win* w = new Win;
  w->canvas = std::make_shared<Canvas>();
  w->popup = popup;
  if (width < 1) width = 1;
  if (height < 1) height = 1;
  // (Be rectangles hold their right and bottom edges.)
  w->window = new WinportWindow(BRect(x, y, x + width - 1, y + height - 1), owner, popup, w->canvas);
  w->to = BMessenger(w->window);
  // The window's thread starts now, with the window still hidden (Hide
  // and then Show leave it hidden once). From now on that thread owns
  // the window, and the other threads send it messages. Thus any thread
  // of the program can show, move or destroy it.
  w->window->Hide();
  w->window->Show();
  return w;
}

// Closes the window and releases it.
void Destroy(Win* w) {
  if (!w) return;
  w->to.SendMessage(kMsgQuit);
  delete w;
}

// Hides or shows the window, and activates it for kShowKey.
void Show(Win* w, int how) {
  BMessage m(how == kHide ? kMsgHide : kMsgShow);
  m.AddBool("activate", how == kShowKey);
  w->to.SendMessage(&m);
}

// Moves and resizes the window (screen coordinates).
void SetFrame(Win* w, int x, int y, int width, int height) {
  if (width < 1) width = 1;
  if (height < 1) height = 1;
  BRect r(x, y, x + width - 1, y + height - 1);
  BMessage m(kMsgFrame);
  m.AddRect("frame", r);
  w->to.SendMessage(&m);
}

// Sets the window's title, which the Deskbar shows.
void SetTitle(Win* w, const std::string& utf8) {
  BMessage m(kMsgTitle);
  m.AddString("title", utf8.c_str());
  w->to.SendMessage(&m);
}

void Blit(Win* w, const uint32_t* pixels, int stride, int surfaceWidth, int surfaceHeight, int x, int y, int width,
          int height) {
  if (surfaceWidth <= 0 || surfaceHeight <= 0) return;
  Canvas* c = w->canvas.get();
  bool send = false;
  {
    std::lock_guard<std::mutex> g(c->lock);
    BRect all(0, 0, surfaceWidth - 1, surfaceHeight - 1);
    if (!c->bitmap || c->bitmap->Bounds() != all) {
      // A new size: the whole surface goes into a new bitmap.
      delete c->bitmap;
      c->bitmap = new BBitmap(all, B_RGB32);
      x = 0;
      y = 0;
      width = surfaceWidth;
      height = surfaceHeight;
    }
    if (x < 0) width += x, x = 0;
    if (y < 0) height += y, y = 0;
    if (x + width > surfaceWidth) width = surfaceWidth - x;
    if (y + height > surfaceHeight) height = surfaceHeight - y;
    if (width <= 0 || height <= 0 || !c->bitmap->IsValid()) return;
    // B_RGB32 is B, G, R, unused: 0x00RRGGBB in little-endian order.
    uint8* bits = (uint8*)c->bitmap->Bits();
    int32 bpr = c->bitmap->BytesPerRow();
    for (int row = y; row < y + height; row++)
      memcpy(bits + (size_t)row * bpr + (size_t)x * 4, pixels + (size_t)row * stride + x, (size_t)width * 4);
    BRect r(x, y, x + width - 1, y + height - 1);
    c->dirty = c->dirty.IsValid() ? (c->dirty | r) : r;
    if (!c->pending) {
      c->pending = true;
      send = true;
    }
  }
  if (send) w->to.SendMessage(kMsgDraw);
}

// Sets the shape of the pointer: hidden, a system cursor or a picture.
void SetCursor(bool hidden, int systemId, const uint32_t* argb, int width, int height, int hotX, int hotY) {
  if (!be_app) return;
  static bool isHidden = false;
  static int lastId = -1;
  static std::vector<uint32_t> lastPicture;
  static BCursor* custom = NULL;
  if (hidden) {
    if (!isHidden) be_app->HideCursor();
    isHidden = true;
    return;
  }
  if (isHidden) be_app->ShowCursor();
  isHidden = false;
  std::vector<uint32_t> picture;
  if (!systemId && argb && width > 0 && height > 0) picture.assign(argb, argb + (size_t)width * height);
  if (systemId == lastId && picture == lastPicture) return;
  lastId = systemId;
  lastPicture = picture;
  if (systemId) {
    BCursorID id = B_CURSOR_ID_SYSTEM_DEFAULT;
    switch (systemId) {
      case 32513: id = B_CURSOR_ID_I_BEAM; break;                              // IDC_IBEAM
      case 32514: case 32650: id = B_CURSOR_ID_PROGRESS; break;                // IDC_WAIT, IDC_APPSTARTING
      case 32515: id = B_CURSOR_ID_CROSS_HAIR; break;                          // IDC_CROSS
      case 32516: id = B_CURSOR_ID_RESIZE_NORTH; break;                        // IDC_UPARROW
      case 32642: id = B_CURSOR_ID_RESIZE_NORTH_WEST_SOUTH_EAST; break;        // IDC_SIZENWSE
      case 32643: id = B_CURSOR_ID_RESIZE_NORTH_EAST_SOUTH_WEST; break;        // IDC_SIZENESW
      case 32644: id = B_CURSOR_ID_RESIZE_EAST_WEST; break;                    // IDC_SIZEWE
      case 32645: id = B_CURSOR_ID_RESIZE_NORTH_SOUTH; break;                  // IDC_SIZENS
      case 32646: id = B_CURSOR_ID_MOVE; break;                                // IDC_SIZEALL
      case 32648: id = B_CURSOR_ID_NOT_ALLOWED; break;                         // IDC_NO
      case 32649: id = B_CURSOR_ID_FOLLOW_LINK; break;                         // IDC_HAND
      case 32651: id = B_CURSOR_ID_HELP; break;                                // IDC_HELP
    }
    BCursor c(id);
    be_app->SetCursor(&c, true);
    return;
  }
  if (picture.empty()) return;
  // B_RGBA32 is B, G, R, A: 0xAARRGGBB in little-endian order.
  BBitmap bitmap(BRect(0, 0, width - 1, height - 1), B_RGBA32);
  if (!bitmap.IsValid()) return;
  uint8* bits = (uint8*)bitmap.Bits();
  for (int row = 0; row < height; row++)
    memcpy(bits + (size_t)row * bitmap.BytesPerRow(), argb + (size_t)row * width, (size_t)width * 4);
  BCursor* next = new BCursor(&bitmap, BPoint(hotX, hotY));
  be_app->SetCursor(next, true);
  delete custom;
  custom = next;
}

// Gives the number that changes each time the clipboard changes.
uint32_t ClipboardCount() {
  if (!be_clipboard) return 0;
  return be_clipboard->SystemCount();
}

// Gives the clipboard's text. False when it has no text.
bool ClipboardText(std::string* utf8) {
  if (!be_clipboard || !be_clipboard->Lock()) return false;
  bool ok = false;
  const char* text = NULL;
  ssize_t length = 0;
  if (BMessage* data = be_clipboard->Data())
    if (data->FindData("text/plain", B_MIME_TYPE, (const void**)&text, &length) == B_OK && text) {
      utf8->assign(text, (size_t)length);
      ok = true;
    }
  be_clipboard->Unlock();
  return ok;
}

// Puts the text on the clipboard and gives the new clipboard number.
uint32_t SetClipboardText(const std::string& utf8) {
  if (!be_clipboard || !be_clipboard->Lock()) return 0;
  be_clipboard->Clear();
  if (!utf8.empty())
    if (BMessage* data = be_clipboard->Data()) data->AddData("text/plain", B_MIME_TYPE, utf8.data(), utf8.size());
  be_clipboard->Commit();
  uint32_t count = be_clipboard->SystemCount();
  be_clipboard->Unlock();
  return count;
}

// Handles the queued input for up to timeout ms (-1: no limit), or until Wake.
void Wait(long timeout) {
  std::deque<std::function<void()>> todo;
  {
    std::unique_lock<std::mutex> g(g_queueLock);
    auto ready = [] { return g_woken || !g_queue.empty(); };
    if (timeout < 0)
      g_queueCv.wait(g, ready);
    else
      g_queueCv.wait_for(g, std::chrono::milliseconds(timeout), ready);
    g_woken = false;
    todo.swap(g_queue);
  }
  for (std::function<void()>& f : todo) f();
}

// Stops a Wait on the program's thread.
void Wake() {
  {
    std::lock_guard<std::mutex> g(g_queueLock);
    g_woken = true;
  }
  g_queueCv.notify_all();
}

}  // namespace haiku
}  // namespace winport

#endif
