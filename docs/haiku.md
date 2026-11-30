# Haiku

The portable layer and the library build for [Haiku](https://www.haiku-os.org/)
R1 on x86_64 and on 32-bit x86. The windows show with the Haiku backend,
which uses the Be API (`BApplication`, `BWindow`, `BView`, `BBitmap`).

## Requirements

- clang 18 or later, with `ld.lld`. Upstream clang has a Haiku driver.
  You can use the clang of your Linux system.
- A Haiku sysroot. clang-retro/unix-sdk's `haiku/build-sysroot.sh` makes
  one from the packages of Haiku and HaikuPorts. You do not need a copy
  of Haiku:

  ```sh
  unix-sdk/haiku/build-sysroot.sh haiku-sysroot            # x86_64
  ARCH=x86 unix-sdk/haiku/build-sysroot.sh haiku-sysroot32  # 32-bit x86
  ```

  A sysroot from D-Modem's `platforms/haiku/haiku_sysroot.py` (the
  packages of Haiku R1/beta5) also builds the x86_64 library.

## Build the library

```sh
make TARGET=x86_64-unknown-haiku SYSROOT=path/to/haiku-sysroot STDLIB=
make TARGET=i586-pc-haiku SYSROOT=path/to/haiku-sysroot32 STDLIB=
```

The build adds `-D_DEFAULT_SOURCE`, because Haiku declares some BSD and
GNU functions (for example `timegm` and `dl_iterate_phdr`) only with it.
The output is in `build/TARGET`: the static libraries, and the shared
libraries in `build/TARGET/shared`.

## Build a program

```sh
clang++ --target=x86_64-unknown-haiku --sysroot=path/to/haiku-sysroot -fuse-ld=lld \
  -std=c++17 -D_DEFAULT_SOURCE -Ipath/to/mfc/port/include -Ipath/to/mfc/include app.cpp \
  -Lpath/to/mfc/build/x86_64-unknown-haiku -lmfc -lwinport -lbe -lmedia -ltranslation -lnetwork -lbsd -o app
```

Compile the resources with `port/tools/res2cpp.py`, as on Linux.

## The Haiku backend

The backend has two parts, because the headers of Haiku and the headers
of the portable layer have types and macros with the same names:

| File | Contents |
|---|---|
| `port/src/haiku.h` | the interface between the two parts; it includes no headers of Haiku or of Windows |
| `port/src/backend_haiku_be.cpp` | the part that uses the Be API |
| `port/src/backend_haiku.cpp` | the part that uses the window manager of the layer |

Other parts for Haiku:

| File | Contents |
|---|---|
| `port/src/audio_haiku.cpp`, `audio_hk.h` | sound with the Media Kit (`BSoundPlayer`, `BMediaRecorder`) |
| `port/src/watch_haiku.cpp`, `watch_hk.h` | a node monitor for the registry file |

How it works:

- The backend starts a `BApplication` on a thread of its own. The
  signature of the application is `application/x-vnd.winport-NAME`, where
  NAME is the name of the program file.
- Each top-level window is a `BWindow` with no border
  (`B_NO_BORDER_WINDOW_LOOK`). The window manager of the layer draws the
  frame and the caption into the pixels of the window, as on X11 and
  Wayland.
- Menus, tooltips and drop-down lists are floating windows that do not
  take the focus (`B_FLOATING_ALL_WINDOW_FEEL`, `B_AVOID_FOCUS`).
- The layer copies the pixels of a window into a `BBitmap`. A `BView`
  draws the bitmap.
- The window threads put the mouse, keyboard and activation events into
  a queue. The thread of the program takes them from the queue in
  `Wait`.
- The Command key of Haiku (the key with the label Alt on a PC keyboard)
  is Alt. The Option key (the Windows key) is the Windows key.
- The clipboard is `be_clipboard`. These formats go in the two
  directions:

  | Windows format | Haiku clipboard |
  |---|---|
  | `CF_UNICODETEXT`, `CF_TEXT` | `text/plain` (UTF-8) |
  | `CF_HTML` (`HTML Format`) | `text/html` (the fragment, UTF-8) |
  | `CF_DIB` (and `CF_BITMAP`, made from it) | `image/bmp`, and `image/bitmap` (an archived `BBitmap`, as ShowImage puts it) |

  The Translation Kit changes a picture between BMP and `BBitmap`.
- Drag and drop works with other programs, in the two directions.
  Files from Tracker (`refs`) and text (`text/plain`) go to the drop
  targets of the program (`RegisterDragDrop`, `WS_EX_ACCEPTFILES`). A drag
  from the program (`DoDragDrop`) that leaves its windows becomes a drag
  of Haiku (`BView::DragMessage`) with the files and the text of the data
  object. Haiku does not tell the source what another program did with
  a drop. Thus `DoDragDrop` gives `DROPEFFECT_COPY` (if the source
  allows it) for a drop on another program.
- Input methods work through `B_INPUT_METHOD_EVENT`: the text that the
  input method composes, and the text that it finishes, go to the
  window with the focus. The candidate window of the input method is at
  the caret.
- The screens are the `BScreen` objects. The work area (for a maximized
  window and `SPI_GETWORKAREA`) does not include the Deskbar. The rules
  are those of the zoom button of Haiku windows.
- The scale of the desktop (the DPI) comes from the size of the plain
  font of the system: 12 points is 96 DPI. The scale goes in steps of
  25 %, and it is not less than 100 %.
- The Deskbar shows the icon of the program file. If the program file
  has no icon, the backend writes the icon of the first window into the
  attributes of the file (`BEOS:L:STD_ICON`). The Deskbar shows that
  icon when the program starts again.
- Sound goes to the system mixer (`BSoundPlayer`) and comes from the
  default audio input (`BMediaRecorder`). `MessageBeep` plays the
  system beep (`beep`).
- The fonts come from `/boot/system/data/fonts` and the font folders of
  the user. The user interface font is Noto Sans.
- A click on a disabled window (the owner of a modal dialog) does not go
  to that window. The click brings the dialog to the front, as on
  Windows.
- `COM1` is the first serial port in `/dev/ports` (by name), `COM2` is
  the second port, and so on. The path of a port (`/dev/ports/usb0`)
  also opens it.

Set `WINPORT_BACKEND=headless` to keep the windows in memory, as on
Linux.

## Settings

On Haiku, the layer uses the user's settings directory. The layer gets
this directory from `find_directory(B_USER_SETTINGS_DIRECTORY)`. Usually,
this directory is `~/config/settings`.

- The configuration directory of the layer is
  `~/config/settings/libmfc`. This directory holds the registry
  (`registry.reg`) and the `.ini` files.
- `SHGetFolderPath(CSIDL_APPDATA)` gives `~/config/settings`. A program
  keeps its settings in a directory there, for example
  `~/config/settings/dmodem`.

The layer does not use `XDG_CONFIG_HOME` on Haiku.

## Tests

```sh
make check TARGET=x86_64-unknown-haiku SYSROOT=path/to/haiku-sysroot STDLIB= \
  HAIKU_IMAGE=path/to/haiku-master-x86_64-anyboot.iso
```

`tests/run-haiku-tests.sh` builds the tests and the showcase sample.
With `HAIKU_IMAGE`, it starts Haiku in QEMU with clang-retro/unix-sdk's
`haiku/tools/haiku-vm.py` and runs each test in Haiku. Without
`HAIKU_IMAGE`, it only builds the tests.

| Variable | Default | Meaning |
|---|---|---|
| `HAIKU_IMAGE` | none | an anyboot image of Haiku, for example a nightly image |
| `HAIKU_VM` | `../unix-sdk/haiku/tools/haiku-vm.py` | the VM tool |
| `HAIKU_VM_PORT` | `8765` | the port of the VM tool on the host |
| `HAIKU_VM_RUNNING` | none | `1` to use a `haiku-vm.py serve` that runs already (started with `--files build/TARGET/tests`) |
| `HAIKU_TESTS` | all the tests | the names of the tests to build and run |
| `WTL_INCLUDE` | `build/wtl/include` | the WTL headers for `wtltest` (`tools/fetch-wtl.sh`) |

The tests run with the headless backend, with these exceptions:

- `hkdesktoptest` runs with the Haiku backend. It puts text, HTML and a
  picture on the clipboard and reads them in a second process. It also
  checks the work area and the icon of the program file.
- `devsoundtest` plays a tone on the sound card of the virtual machine.
  It does not record (`--play-only`): QEMU gives Haiku no frames from the
  input of the sound card, and a recording there stops the output of the
  card too. Thus recording is not tested in the virtual machine.
- `hkdragtest` runs with the Haiku backend, beside `hkdragpeer`, a
  program that uses the Be API. `hkdragpeer` moves the mouse through the
  VM tool. The test drags text and a file from `hkdragpeer` to the
  window of the layer, and text back.
- `odbctest` uses unixODBC and the SQLite ODBC driver. The script builds
  them with clang-retro/unix-sdk's `haiku/build-odbc.sh` into
  `build/TARGET/tests/odbc`, and the test loads them from there.

The showcase sample
(`samples/showcase`) runs with the Haiku backend. It opens its dialogs
by itself and the script keeps a screenshot of each step in
`build/TARGET/tests/shots`.

Without KVM, Haiku takes about five minutes to start in QEMU. With KVM,
it takes less than one minute.

For 32-bit x86, use `TARGET=i586-pc-haiku`, a 32-bit sysroot and the
`x86_gcc2h` anyboot image. Without KVM, the 32-bit image is very slow:
one test can take some minutes. Thus run a small `HAIKU_TESTS` list there,
or use KVM.

Differences from Linux in the tests:

- The tests run in `/boot/home/mfc`, because `/tmp` is a symbolic link
  in Haiku and some tests compare paths.
- If there are no WTL headers, the script does not build `wtltest`.

## Screenshots

The showcase sample on Haiku (x86_64, nightly hrev60504):

![The main window](assets/haiku/showcase-main.png)

![The settings dialog](assets/haiku/showcase-settings.png)

![The main window with the new settings](assets/haiku/showcase-changed.png)

![The about box](assets/haiku/showcase-about.png)
