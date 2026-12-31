# Third-party notices

## Pool+

By the PoolOverhead contributors, MIT licence. The layout of the objects of the game's pool script (`src/game_addresses.h`, `src/match.h`), the rules followed when they are not found and the height, lens and near clip of the camera above the table (`src/camera.h`) come from it. No Pool+ file is included.

```
MIT License

Copyright (c) 2026 PoolOverhead contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## VISE

`sdk/vise.h` is the plugin header of VISE 0.9.8, unchanged, by letilav0, MIT licence. The reading of SDL controllers (`readSdl` in `src/core.h`) is adapted from its `vicehook_pad.cpp`.

```
MIT License

Copyright (c) 2026 letilav0

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## Barlow Condensed and Figtree

The font of the cards, `assets/BarlowCondensed-Bold.ttf`, is Barlow Condensed Bold, unchanged.

The fonts of the MODS page, `src/shared_menu_title.ttf` and `src/shared_menu_text.ttf`, are modified versions of Barlow Condensed Bold and Figtree: `tools/make_fonts.py` keeps only the Latin letters, sets one weight and gives them other names.

All three are also inside `Poolfessional.asi`.

- Barlow Condensed: Copyright 2017 The Barlow Project Authors (https://github.com/jpt/barlow), [SIL Open Font License 1.1](licenses/BarlowCondensed-OFL.txt).
- Figtree: Copyright 2022 The Figtree Project Authors (https://github.com/erikdkennedy/figtree), [SIL Open Font License 1.1](licenses/Figtree-OFL.txt).

These fonts stay under that licence, not under the MIT licence of the rest. A package with the plugin must include both licence files.
