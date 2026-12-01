// hkdragpeer.cpp - the other program of hkdragtest: a Haiku program that
// uses the Be API, not the layer.
//
//   hkdragpeer source X Y   shows a window at X, Y (200 by 100). A drag
//                           from it carries the text "from haiku" and
//                           the file /boot/home/mfc/hkdrag.txt. It writes
//                           what is dropped on it and ends; it ends with
//                           status 1 after 600 seconds without a drop.
//                           It also writes when a drag comes over it, and
//                           which team asks it to quit.
//   hkdragpeer mouse X Y    moves the pointer to X, Y through the
//                           virtual machine's tool (haiku-vm.py), in small
//                           steps, and ends.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <Application.h>
#include <Entry.h>
#include <InterfaceDefs.h>
#include <Message.h>
#include <OS.h>
#include <View.h>
#include <Window.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

namespace {

// The view of the source window: it starts a drag when it is pressed and
// takes drops.
class PeerView : public BView {
 public:
  // Makes the view, as big as the window.
  explicit PeerView(BRect frame) : BView(frame, "peer", B_FOLLOW_ALL, B_WILL_DRAW) {
    SetViewColor(200, 220, 255);
  }

  // Starts a drag of text and a file.
  void MouseDown(BPoint where) override {
    BMessage m(B_SIMPLE_DATA);
    const char text[] = "from haiku";
    m.AddData("text/plain", B_MIME_TYPE, text, strlen(text));
    entry_ref ref;
    if (get_ref_for_path("/boot/home/mfc/hkdrag.txt", &ref) == B_OK) m.AddRef("refs", &ref);
    DragMessage(&m, BRect(where.x - 8, where.y - 8, where.x + 8, where.y + 8));
    printf("peer: drag started\n");
    fflush(stdout);
  }

  // Writes when a drag comes over the view.
  void MouseMoved(BPoint where, uint32 transit, const BMessage* drag) override {
    if (drag && transit == B_ENTERED_VIEW) {
      printf("peer: drag entered, what 0x%08x\n", (unsigned)drag->what);
      fflush(stdout);
    }
    BView::MouseMoved(where, transit, drag);
  }

  // Writes what is dropped and ends the program.
  void MessageReceived(BMessage* m) override {
    if (!m->WasDropped()) {
      BView::MessageReceived(m);
      return;
    }
    printf("peer: drop came in\n");
    m->PrintToStream();
    fflush(stdout);
    const char* text = NULL;
    ssize_t length = 0;
    if (m->FindData("text/plain", B_MIME_TYPE, (const void**)&text, &length) == B_OK)
      printf("peer: dropped text \"%.*s\"\n", (int)length, text);
    entry_ref ref;
    for (int32 i = 0; m->FindRef("refs", i, &ref) == B_OK; i++) printf("peer: dropped file %s\n", ref.name);
    fflush(stdout);
    be_app->PostMessage(B_QUIT_REQUESTED);
  }
};

// The application of the source window: it writes who asks it to quit.
class PeerApp : public BApplication {
 public:
  // Makes the application with its signature.
  explicit PeerApp(const char* signature) : BApplication(signature) {}

  // Writes the team that sent B_QUIT_REQUESTED, then handles the message.
  void DispatchMessage(BMessage* m, BHandler* target) override {
    if (m->what == B_QUIT_REQUESTED) {
      printf("peer: quit requested by team %d (this team %d)\n", (int)m->ReturnAddress().Team(), (int)getpid());
      fflush(stdout);
    }
    BApplication::DispatchMessage(m, target);
  }
};

// Asks the virtual machine's tool for an input event.
void Input(const char* what) {
  char cmd[200];
  snprintf(cmd, sizeof cmd, "curl -sf -o /dev/null http://10.0.2.2:%s/input/%s",
           getenv("HAIKU_VM_PORT") ? getenv("HAIKU_VM_PORT") : "8765", what);
  if (system(cmd) != 0) fprintf(stderr, "peer: %s failed\n", cmd);
}

// Moves the pointer to x, y. Haiku accelerates the mouse, so each step
// is small, and the pointer's place is read again after it.
bool MoveTo(int x, int y) {
  for (int i = 0; i < 400; i++) {
    BPoint p;
    uint32 buttons;
    get_mouse(&p, &buttons);
    int dx = x - (int)p.x, dy = y - (int)p.y;
    if (abs(dx) <= 1 && abs(dy) <= 1) return true;
    auto step = [](int d) { return d > 12 ? 6 : d < -12 ? -6 : d / 2 ? d / 2 : d; };
    char what[64];
    snprintf(what, sizeof what, "move/%d/%d", step(dx), step(dy));
    Input(what);
    snooze(20000);
  }
  return false;
}

}  // namespace

// Runs the mode that the arguments name.
int main(int argc, char** argv) {
  if (argc < 4) {
    fprintf(stderr, "usage: hkdragpeer source|mouse X Y\n");
    return 2;
  }
  int x = atoi(argv[2]), y = atoi(argv[3]);
  if (strcmp(argv[1], "mouse") == 0) {
    BApplication app("application/x-vnd.winport-hkdragpeer-mouse");
    bool ok = MoveTo(x, y);
    BPoint p;
    uint32 buttons;
    get_mouse(&p, &buttons);
    printf("peer: pointer at %d,%d\n", (int)p.x, (int)p.y);
    return ok ? 0 : 1;
  }
  PeerApp app("application/x-vnd.winport-hkdragpeer");
  BWindow* w = new BWindow(BRect(x, y, x + 199, y + 99), "hkdragpeer", B_TITLED_WINDOW, B_NOT_RESIZABLE);
  w->AddChild(new PeerView(w->Bounds()));
  w->Show();
  // The program ends with status 1 when nothing is dropped in time. The
  // time is long: each step of a mouse move is a request to the virtual
  // machine's tool, and both drags together can take 2 minutes or more.
  thread_id t = spawn_thread(
      [](void*) -> int32 {
        snooze(600000000);
        printf("peer: nothing was dropped\n");
        exit(1);
      },
      "timeout", B_NORMAL_PRIORITY, NULL);
  resume_thread(t);
  app.Run();
  return 0;
}
