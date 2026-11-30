// watch_haiku.cpp - watches a file with Haiku's node monitor, for the
// layer's parts that see the Windows headers (see watch_hk.h). A BLooper
// of its own takes the monitor's messages: the program needs no
// BApplication for it.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#if defined(__HAIKU__)
#include "watch_hk.h"

#include <Entry.h>
#include <Looper.h>
#include <Message.h>
#include <Node.h>
#include <NodeMonitor.h>

#include <string>

namespace winport {
namespace hk {

namespace {

// The looper that the node monitor sends to: it watches the directory,
// for a file put in the place of the watched one, and the file itself,
// for one written where it is.
class Watcher : public BLooper {
 public:
  // Makes the watcher of the file base in the directory dir.
  Watcher(const std::string& dir, const std::string& base, void (*changed)())
      : BLooper("winport watch"), dir_(dir), base_(base), changed_(changed) {}

  // Starts to watch the directory and the file; false when the
  // directory is not there.
  bool Begin() {
    BEntry d(dir_.c_str());
    node_ref ref;
    if (d.GetNodeRef(&ref) != B_OK || watch_node(&ref, B_WATCH_DIRECTORY, this) != B_OK) return false;
    WatchFile();
    return true;
  }

  // Takes a node monitor message: an entry with the file's name made,
  // moved or removed in the directory, or a change of the file.
  void MessageReceived(BMessage* m) override {
    if (m->what != B_NODE_MONITOR) {
      BLooper::MessageReceived(m);
      return;
    }
    int32 op = 0;
    m->FindInt32("opcode", &op);
    const char* name = NULL;
    m->FindString("name", &name);
    node_ref node;
    m->FindInt32("device", &node.device);
    m->FindInt64("node", &node.node);
    bool ours = (name && base_ == name) || (watching_ && node == file_);
    if (op == B_ENTRY_REMOVED && watching_ && node == file_) ours = true;
    if (!ours) return;
    // The file may be a new one now: watch that one.
    WatchFile();
    changed_();
  }

 private:
  // Watches the file as it is now, when it is there.
  void WatchFile() {
    if (watching_) watch_node(&file_, B_STOP_WATCHING, this);
    watching_ = false;
    BEntry f((dir_ + "/" + base_).c_str());
    if (f.GetNodeRef(&file_) == B_OK && watch_node(&file_, B_WATCH_STAT, this) == B_OK) watching_ = true;
  }

  std::string dir_, base_;
  void (*changed_)();
  node_ref file_;
  bool watching_ = false;
};

}  // namespace

// Starts a watcher for the file, on a looper thread of its own.
bool WatchFile(const std::string& dir, const std::string& base, void (*changed)()) {
  Watcher* w = new Watcher(dir, base, changed);
  w->Run();
  if (!w->Lock()) return false;
  bool ok = w->Begin();
  if (!ok) {
    w->Quit();  // Quit unlocks and deletes the looper
    return false;
  }
  w->Unlock();
  return true;
}

}  // namespace hk
}  // namespace winport

#endif
