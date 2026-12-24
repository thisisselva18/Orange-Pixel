# agent.md — Orange Pixel watchface

Instructions for any agent working on this project. Read this whole file before
changing code.

## Goal

Build the **Orange Pixel** Pebble watchface (C, Pebble SDK 4.x) so that it matches
the reference design pixel for pixel in style:

`src/c/Watchface 1.0 - Selvaganesh Arunmozhi.png`

The reference has two parts:

- **Left panel (specimen sheet):** the blocky pixel font. It shows the big digits
  `1234567890` and the small-caps day names `MON TUE WED THUR FRI SAT SUN`.
- **Right panel (watch preview):** the face itself on a 144×168 screen (drawn at
  4× scale, 576×672 px in the image). From top to bottom:
  - the hour (`12`) in orange
  - the minute (`46`) in grey
  - the date line: the day of the month (`08`) in orange, then the weekday
    (`TUE`) in grey

Everything is drawn with filled squares ("cells") on a black background. There
are **no TTF fonts and no TextLayers**: the glyphs are bitmaps written in the C
source.

## Specification (measured from the reference image)

### Palette

| Role               | Image color | Pebble color      | B&W fallback |
|--------------------|-------------|-------------------|--------------|
| Background         | `#000000`   | `GColorBlack`     | black        |
| Hours, date number | `#FD5108`   | `GColorOrange`    | white        |
| Minutes, weekday   | `#AAAAAA`   | `GColorLightGray` | white        |

Use `COLOR_FALLBACK(color, GColorWhite)` so aplite, diorite and flint still build
and show the face.

### Big digit font: 5 × 7 cells

In the specimen sheet one cell is 32 image px. `#` is a filled cell. The `1` is
3 cells wide; every other digit is 5.

```
1      2      3      4      5      6      7      8      9      0
.#.    #####  .###.  ...##  #####  #####  #####  #####  #####  #####
##.    #...#  #...#  ..#.#  #...#  #...#  #...#  #...#  #...#  #...#
.#.    ....#  ....#  .#..#  #....  #....  ....#  #...#  #...#  #...#
.#.    #####  ..###  #...#  #####  #####  ...#.  #####  #####  #.#.#
.#.    #....  ....#  #####  ....#  #...#  ..#..  #...#  ....#  #...#
.#.    #...#  #...#  ....#  #...#  #...#  .#...  #...#  #...#  #...#
###    #####  .###.  ....#  #####  #####  ###..  #####  #####  #####
```

### Small font: 5 rows

In the specimen sheet one cell is 16 image px. These are the letters the weekday
names need:

```
A     D     E     F     H     I    M      N     O     R     S     T      U     W
####  ###.  ####  ####  #..#  ###  #...#  ####  ####  ###.  ####  #####  #..#  #...#
#..#  #..#  #...  #...  #..#  .#.  ##.##  #..#  #..#  #..#  #...  ..#..  #..#  #...#
####  #..#  ####  ####  ####  .#.  #.#.#  #..#  #..#  ###.  ####  ..#..  #..#  #.#.#
#..#  #..#  #...  #...  #..#  .#.  #...#  #..#  #..#  #..#  ...#  ..#..  #..#  ##.##
#..#  ###.  ####  #...  #..#  ###  #...#  #..#  ####  #..#  ####  ..#..  ####  #...#
```

Small digits are 4 × 5 (the `1` is 3 wide). The image only shows `0` and `8`; the
rest follow the same style. The small `0` is a box with **one centred dot**: a
square one cell in size, placed at `x = (4·cell − cell)/2`, `y = 2·cell` inside
the glyph box. On a cell of 2 px that is a 2×2 dot at (3, 4).

```
0     1    2     3     4     5     6     7     8     9
####  .#.  ####  ####  ..##  ####  ####  ####  ####  ####
#..#  ##.  ...#  ...#  .#.#  #...  #...  ...#  #..#  #..#
#.·#  .#.  ####  .###  #..#  ####  ####  ..#.  ####  ####
#..#  .#.  #...  ...#  ####  ...#  #..#  .#..  #..#  ...#
####  ###  ####  ####  ...#  ####  ####  ##..  ####  ####
```

Weekday names, indexed by `tm_wday` (0 = Sunday):
`SUN MON TUE WED THUR FRI SAT`. **Thursday is four letters, `THUR`.**

### Layout (reference: 144 × 168, big cell `c = 7`, small cell `p = 2`)

Every distance comes from `c` and `p`, so the face scales to any display.

| Item                                   | Formula     | At c=7, p=2 |
|----------------------------------------|-------------|-------------|
| Big digit box                          | `5c × 7c`   | 35 × 49     |
| Gap between hour/minute columns        | `2c − 2`    | 12          |
| Gap between hour row and minute row    | `2c`        | 14          |
| Gap between minute row and date line   | `3c − 2`    | 19          |
| Small glyph height                     | `5p`        | 10          |
| Gap between small letters              | `p + p/2`   | 3           |
| Gap between date number and weekday    | `5p`        | 10          |
| Small cell from big cell               | `p = (2c + 3) / 7` | 2    |
| Block width                            | `12c − 2`   | 82          |
| Block height                           | `19c − 2 + 5p` | 141      |
| Left column drop (stagger)             | `c`         | 7           |

Placement rules:

- Centre the whole block both ways inside the window bounds. On 144×168 this
  puts the hour row at y = 13 and the minute row at y = 76, the same 63 px
  pitch as the preview (12 / 75).
- **Stagger: the left digit column sits one cell (`c`) lower than the right
  column**, in both the hour and minute rows. That is the `1` of `12` and the
  `4` of `46` in the preview. The date line's position is measured from the
  right column's bottom, so the drop doesn't change the block height.
- **Left digit column is right-aligned** in its 5-cell box and **right column is
  left-aligned**, so a narrow `1` hugs the centre. The preview shows this with the
  `1` of `12`.
- The date line (`DD` + gap + `DAY`) is centred as a single unit.
- **Choosing `c`:** try `c` from large to small and keep the first that fits:
  - rectangular screens: the block must fit inside the bounds less a margin of
    one cell (`c`) on each side
  - round screens (chalk, gabbro): the block's corner `(W/2, H/2)` must lie
    inside the circle of radius `min(w, h)/2 − c`

  This gives c = 7 on 144×168 and on chalk, and c = 10 on emery and gabbro.

### Behaviour

- Hours and minutes are always two digits with a leading zero. Respect
  `clock_is_24h_style()`; in 12-hour mode midnight and noon show `12`.
- The date is always two digits (`08`).
- Redraw once per minute (`tick_timer_service_subscribe(MINUTE_UNIT, …)`).
- `package.json` → `pebble.watchapp.watchface: true`. A watchface has no button
  handlers.

### Known differences from the mockup (deliberate)

- The specimen sheet top-aligns every digit, but the face follows the preview's
  stagger (see Placement rules).
- The preview's cells are about 6.75 watch px, which is not a whole pixel. The
  face uses whole-pixel cells (7 px on 144×168) so every edge stays sharp.

## Architecture (`src/c/OrangeGrey.c`)

One file, in this order:

1. Palette `#define`s
2. Glyph tables (`BIG_DIGITS`, `SMALL_GLYPHS`) as `'#'`/`'.'` strings that you
   can check by eye against the grids above
3. `prv_draw_rows()`: draws one bitmap, filling runs of `#` as single rects
4. `Layout` struct and `prv_layout_for()`: every size derived from `c`, plus the
   fit test
5. Canvas `update_proc`: computes the layout from the layer bounds, then draws
   the hour row, the minute row and the date line
6. Tick handler, window load/unload, `init`/`deinit`

## Build order (one piece at a time, checking each)

1. **Project:** set `watchface: true` and remove the button code. Get a black
   screen running.
2. **Big font:** add `BIG_DIGITS` and `prv_draw_rows()`. Draw the hour in orange
   and check every digit against the grid.
3. **Minutes:** add the second row in grey, then the column alignment rules.
4. **Small font:** add the letters and small digits, the centred dot on `0`, and
   the date line in orange and grey.
5. **Layout:** add the `c`/`p` fit loop and check it on every platform:
   aplite, basalt, diorite and flint at 144×168, chalk at 180 round, emery at
   200×228, and gabbro at 260 round.
6. **Time:** add the minute tick, 12/24-hour handling and the weekday table.
7. **Compare:** take an emulator screenshot on basalt and put it next to the
   right panel of the reference.

## Building and testing

The Pebble SDK runs in WSL (`Ubuntu-24.04`); `pebble` is not on the Windows
PATH. **Test on the Basalt emulator** (144×168, colour).

```sh
P="/mnt/c/path/to/Orange-Pixel"   # your clone, as WSL sees it
wsl -d Ubuntu-24.04 -- bash -lc "cd '$P' && pebble build"
wsl -d Ubuntu-24.04 -- bash -lc "cd '$P' && pebble install --emulator basalt"
wsl -d Ubuntu-24.04 -- bash -lc "cd '$P' && pebble screenshot --no-open --no-correction --emulator basalt shot.png"
```

- The build compiles with `-Werror`, so a warning fails the build.
- Always pass `--no-correction` to `pebble screenshot`. Without it the tool
  simulates the real screen's colours: orange comes out salmon
  `(230,110,107)` instead of `(255,85,0)`, so the colours can't be compared
  with the reference.
- If install or screenshot prints `Connected, but the watch didn't answer.`,
  retry it once. Basalt in particular tends to hang after a few minutes. If it
  keeps failing, restart that emulator and install again. `pebble kill` stops
  **every** emulator; to restart just one, kill its `qemu` and `pypkjs` pids,
  which are listed in `/tmp/pb-emulator.json`.
- Basalt and Emery can run at the same time: install to each with
  `--emulator basalt` / `--emulator emery`. Expected on Emery (200×228): big
  cell 10 px, small cell 3 px, block centred with margins of about 41 px
  left/right and 12 px top/bottom.
- To compare with the design, scale the screenshot 4× (nearest neighbour) and
  put it next to the crop `(2800, 92)–(3376, 764)` of the reference image.
  That crop is the watch preview.

## Rules

- Lay out from the layer bounds; never hard-code 144×168.
- Don't add TTF fonts or image resources for the digits. The bitmaps in the
  source are the font.
- If you change a glyph, change the grid in this file too, so this file stays
  the source of truth for the design.
