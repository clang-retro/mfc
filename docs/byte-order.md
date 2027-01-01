# Byte order

MFC, ATL and the portable layer operate on little-endian and big-endian
processors. PowerPC and 68k are big-endian. This page tells you which
data has which byte order.

## Rules

| Data | Byte order |
| --- | --- |
| Files, streams and the clipboard of the system | Little-endian, as on Windows |
| `CArchive`, OLE and ATL property streams | Little-endian |
| Resources that `LockResource` gives (dialogs, menus, strings, icons, `DLGINIT`) | The order of the processor |
| Resources that the library does not know (`RCDATA` and your own types) | The bytes of the file |
| Dialog templates that your program makes | The order of the processor |
| The header of a DIB in memory (`BITMAPINFO`) | The order of the processor |
| The pixels of a DIB or a `CreateBitmap` bitmap | Little-endian: blue, green, red, alpha |
| PCM samples (`waveOut`, `acmStreamConvert`, WAVE files) | Little-endian |
| Cryptographic key blobs | Little-endian |
| Item lists of the shell (`ITEMIDLIST`) in memory | The order of the processor |

Thus a file that a PowerPC computer writes opens on Windows, and a file
that Windows writes opens on a PowerPC computer.

## Pixels

A 32-bit pixel has the bytes blue, green, red and alpha, in this order.
On a big-endian processor, do not write the value `0xAARRGGBB` to the
pixel. Write the four bytes, or use `_AfxLeOrder`:

    DWORD* pixels;  // from CreateDIBSection
    pixels[i] = _AfxLeOrder((DWORD)0x00336699);

## Functions

`afxbyteorder.h` has the functions. `afx.h` and `atlcomcli.h` include it.
On a little-endian processor, the functions do not change the value.

| Function | What it does |
| --- | --- |
| `_AfxLeOrder(v)` | Changes a number from the order of the processor to little-endian, or back. |
| `_AfxLoadLe<T>(p)` | Reads a little-endian number at any address. |
| `_AfxLeOrderBytes(p, cb)` | Changes a number of `cb` bytes in its place. |

The portable layer adds functions in `port/src/byteorder.h`: for GUIDs,
file times, bitmap file headers and DIB headers, and to write numbers to
a buffer.

## Limits

- `DispCallFunc` operates on 32-bit PowerPC with the System V convention
  (Linux) and on 68k. On Mac OS X for PowerPC it gives `E_NOTIMPL`.
  Thus ATL event sinks with `IDispEventSimpleImpl` do not operate there.
- On PowerPC and 68k, a program can have 1,024 ATL windows and dialogs
  open at the same time. Refer to [ATL window thunks](web.md).

## Test

To run the tests on an emulated PowerPC processor, refer to
[PowerPC Linux](testing.md#powerpc-linux).
