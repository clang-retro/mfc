# License

Copyright (C) clang-retro contributors.

clang-retro MFC is free software under the Apache License v2.0 with LLVM
Exceptions (`Apache-2.0 WITH LLVM-exception`), the license of the LLVM
Project. The full text is in [LICENSE](../LICENSE). If you compile a
program with the SDK and parts of the SDK go into the program, the LLVM
exception lets you distribute the program without the notices that
sections 4(a), 4(b) and 4(d) of the license ask for.

These parts come from other projects and keep their own licenses:

- `port/src/third_party/` holds `stb_image.h`, `stb_image_write.h` and
  `stb_truetype.h` by Sean Barrett. You can use each of them under the
  MIT license or as public domain; the text is at the end of each file.
- `port/src/glaux_solids.h` holds the teapot data of freeglut, by Pawel
  W. Olszta, under the MIT license. The notice is at the start of the
  file. The rest of the file is ours
  (`MIT AND Apache-2.0 WITH LLVM-exception`).
- `port/src/font_builtin.inc` is made from the X11 misc-misc fonts 6x13
  and 6x13B, which are in the public domain.
- `port/softgl` is [clang-retro/softgl](https://github.com/clang-retro/softgl).
  Its GLU is under the SGI Free Software License B, version 2.0.

Each contributor keeps the copyright in their own work and contributes
it under the same license; refer to [CONTRIBUTING.md](../CONTRIBUTING.md).
