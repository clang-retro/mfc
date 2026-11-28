# Haiku

The library and the portable layer build for Haiku (x86_64) with the
system's clang on Linux. The Interface Kit shows the windows. A program
is one native Haiku executable. It needs no other library of this
project.

The programs were tested on Haiku R1/beta6. Earlier versions were not
tested.

## Requirements

- clang and lld, version 18 or later.
- A Haiku sysroot: the packages `haiku`, `haiku_devel`, `gcc`,
  `gcc_syslibs` and `gcc_syslibs_devel`, extracted under
  `boot/system`, as Haiku installs them. D-Modem's
  `platforms/haiku/haiku_sysroot.py` makes this sysroot on Linux. It
  downloads the packages from Haiku's repositories and checks them
  against the repositories' SHA-256.

```sh
python3 platforms/haiku/haiku_sysroot.py haiku-sysroot \
  haiku haiku_devel gcc gcc_syslibs gcc_syslibs_devel
```

## Build the library

```sh
make TARGET=x86_64-unknown-haiku SYSROOT=path/to/haiku-sysroot STDLIB= all
```

`STDLIB=` is necessary. The C++ library is Haiku's own libstdc++. The
libraries are in `build/x86_64-unknown-haiku`: `libmfc.a`, `libmfcu.a`,
`libwinport.a`, `libscrnsave.a` and `libglaux.a`. The shared libraries
are in `build/x86_64-unknown-haiku/shared`.

## Build a program

```sh
clang++ --target=x86_64-unknown-haiku --sysroot=path/to/haiku-sysroot \
  -fuse-ld=lld -std=c++17 -D_DEFAULT_SOURCE -Iinclude -Iport/include \
  app.cpp app-res.cpp \
  build/x86_64-unknown-haiku/libmfc.a build/x86_64-unknown-haiku/libwinport.a \
  -lbe -lnetwork -lbsd -o app
```

Compile the resources with `port/tools/res2cpp.py`. Link these system
libraries:

| Library      | Contents                                     |
|--------------|----------------------------------------------|
| `libbe`      | The Interface Kit and the clipboard.         |
| `libnetwork` | The sockets (Winsock, WinInet).              |
| `libbsd`     | `timegm` and `dl_iterate_phdr`.              |

The threads and `dlopen` are in `libroot`, which clang links
automatically.

## What the port does

The port uses the portable layer (`PORTABLE=1`), as on Linux. These parts
are special to Haiku:

- **The windows.** The backend has two halves. `port/src/haiku_be.cpp`
  uses the Interface Kit and sees none of the Windows headers.
  `port/src/backend_haiku.cpp` uses the window manager and sees none of
  Haiku's headers. `port/src/haiku.h` is the interface between the two
  halves.
- **The threads.** The backend starts the `BApplication` in a thread of
  its own. Each `BWindow` also has its own thread. These threads put the
  input in a queue. The program's thread empties the queue when it waits
  for messages. Thus the window manager sees all input on the program's
  thread only.
- **The frame.** A window has no Haiku border (`B_NO_BORDER_WINDOW_LOOK`).
  The window manager draws the caption and the frame, as on the other
  backends. A popup (a menu, a drop-down list, a tooltip) floats over the
  program's windows and does not take the focus.
- **The keys.** The keys are those of a PC keyboard. Control is
  Control. The Alt key (Haiku's Command key, by default) is Alt. The
  Windows key (Haiku's Option key) is the Windows key. Thus Control+C
  copies and Alt+F opens the File menu, as on Windows.
- **The modal dialogs.** A click on a disabled window (the owner of a
  modal dialog) does not go to that window. The click brings the dialog
  to the front, as on Windows.
- **The clipboard.** Text goes to and from `be_clipboard` as
  `text/plain`.
- **The work area.** `SPI_GETWORKAREA` is the screen without the
  Deskbar, when the Deskbar is on one edge of the screen.
- **The serial ports.** `COM1` is the first device in `/dev/ports` (by
  name), `COM2` is the second device, and so on. `WINPORT_COM1` and the
  device's own path (`/dev/ports/usb0`) also work.
- **The fonts.** The layer finds TrueType fonts in
  `~/config/non-packaged/data/fonts`, `~/config/data/fonts`,
  `/boot/system/non-packaged/data/fonts` and
  `/boot/system/data/fonts`.
- **The settings.** The registry and the other settings are in
  `~/config/settings/libmfc`.
- **The program's path.** `GetModuleFileName` gets the path from
  `get_next_image_info`. Haiku has no `/proc/self/exe`.

## The settings

| Variable                  | Effect                                              |
|---------------------------|-----------------------------------------------------|
| `WINPORT_BACKEND=headless`| Keeps the windows in memory. Shows no window.       |
| `WINPORT_HAIKU_SIGNATURE` | The application's MIME signature. The default is `application/x-vnd.winport-<name>`. |
| `WINPORT_COM1` (and on)   | The device of `COM1`.                               |

## Limits

- No sound. ALSA is not on Haiku, so `waveOut` and `PlaySound` find no
  device.
- No printers. Only "Save as PDF" is available, because Haiku has no
  CUPS.
- Drag and drop works between the program's own windows only.
- The input methods of Haiku do not send text to the program.
- The Deskbar shows a generic icon for the program, not the icon of
  its windows.

## Test on Haiku

The CI job `cross-haiku` builds the libraries. It does not run the
tests. To test a program, copy it to Haiku R1/beta6 (for example, in
QEMU) and start it from a Terminal.
