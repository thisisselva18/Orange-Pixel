# Orange Pixel

A blocky pixel watchface for Pebble. The hour is orange, the minutes are grey,
and the date and weekday sit underneath. It is written in C, and every digit is
drawn from bitmaps in the source, so there are no fonts or images to load.

<p>
  <img src="docs/screenshots/basalt.png" width="144" alt="Pebble Time: 12 in orange above 46 in grey, with 08 TUE below">
  &nbsp;
  <img src="docs/screenshots/emery.png" width="200" alt="The same face, larger, on Pebble Time 2">
  &nbsp;
  <img src="docs/screenshots/gabbro.png" width="260" alt="The same face centred on the round Pebble Round 2">
  &nbsp;
  <img src="docs/screenshots/flint.png" width="144" alt="The same face in white on black on Pebble 2 Duo">
</p>

Left to right: Pebble Time, Pebble Time 2, Pebble Round 2, Pebble 2 Duo.

- Follows your watch's 12-hour or 24-hour setting.
- Scales to every Pebble screen, rectangular or round.
- Shows white on black on watches without a colour screen.
- Redraws once a minute.

## Supported watches

| Watch                          | Platform  | Screen          | Colour |
|--------------------------------|-----------|-----------------|--------|
| Pebble, Pebble Steel           | `aplite`  | 144 × 168       | No     |
| Pebble Time, Pebble Time Steel | `basalt`  | 144 × 168       | Yes    |
| Pebble Time Round              | `chalk`   | 180 × 180 round | Yes    |
| Pebble 2                       | `diorite` | 144 × 168       | No     |
| Pebble 2 Duo                   | `flint`   | 144 × 168       | No     |
| Pebble Time 2                  | `emery`   | 200 × 228       | Yes    |
| Pebble Round 2                 | `gabbro`  | 260 × 260 round | Yes    |

## Install it on your watch

Both options install through your phone, so set that up first:

1. Install the [Pebble mobile app](https://repebble.com/app), sign in with your
   Pebble account and connect your watch.
2. Open the **Devices** tab, tap the three-dot icon on your watch and turn on
   **Dev Connection**. The toggle only appears while the watch is connected.

### Option 1: in the browser

[CloudPebble](https://cloudpebble.repebble.com) builds the watchface online, so
you don't need to install anything on your computer.

1. [Import this project into CloudPebble](https://cloudpebble.repebble.com/ide/import/github/thisisselva18/Orange-Pixel),
   signing in with the same Pebble account as on your phone.
2. Open **Build & Run** and build the project.
3. Under **Run On**, choose **Phone**, then **New Cloud Dev Connection**.
4. Click **Install and Run**.

### Option 2: from the command line

[Set up the Pebble SDK](#set-up-the-pebble-sdk), then run:

```sh
git clone https://github.com/thisisselva18/Orange-Pixel.git
cd Orange-Pixel
pebble build
pebble login                    # same Pebble account as on your phone
pebble install --cloudpebble
```

To install over Wi-Fi without signing in on your computer, turn on
**Settings > Phone > Connectivity > Use LAN developer connection** in the mobile
app, then switch **Dev Connection** off and on again. Use the IP address shown
under the toggle:

```sh
pebble install --phone 192.168.1.42
```

Anyone on the same network can install apps on your watch while the LAN
connection is on, so only use it on a network you trust.

## Set up the Pebble SDK

The SDK runs on macOS and Linux. On Windows, use
[WSL](https://learn.microsoft.com/windows/wsl/install) with Ubuntu 24.04 or
newer and run every command inside it.

1. Install the system packages.

   macOS:

   ```sh
   brew install node libpng
   ```

   Ubuntu or WSL:

   ```sh
   sudo apt install build-essential nodejs npm libsdl2-2.0-0 libglib2.0-0 libpixman-1-0 zlib1g libsndio7.0
   ```

2. Install [uv](https://docs.astral.sh/uv/getting-started/installation/), then
   the Pebble tool and the SDK. The tool needs Python 3.10 to 3.13.

   ```sh
   uv tool install pebble-tool
   pebble sdk install latest
   ```

For Fedora and for installation problems, see the
[official SDK guide](https://developer.repebble.com/sdk/).

## Contributing

Bug reports, fixes and new ideas are welcome. For a larger change, please open an
[issue](https://github.com/thisisselva18/Orange-Pixel/issues) first so we can
agree on the approach.

1. Fork the repository, clone your fork and create a branch:

   ```sh
   git clone https://github.com/<your-username>/Orange-Pixel.git
   cd Orange-Pixel
   git switch -c my-change
   ```

2. Make your change, then build it and run it in an emulator. You don't need a
   watch for this.

   ```sh
   pebble build
   pebble install --emulator basalt
   ```

3. Take a screenshot if the change is visible:

   ```sh
   pebble screenshot --no-open --no-correction --emulator basalt shot.png
   ```

   `--no-correction` keeps the exact colours. Without it, the tool imitates the
   real screen and the orange looks salmon.

4. Push your branch and open a pull request that says what changed and which
   platforms you tested. Include the screenshot.

If you change the layout, test at least `basalt`, `emery`, `gabbro` and `flint`.
Together they cover small, large, round and black-and-white screens.

If an emulator stops responding, run `pebble kill` and install again. This closes
every running emulator.

### Where things are

| Path                             | What it is                                             |
|----------------------------------|--------------------------------------------------------|
| [`src/c/OrangeGrey.c`](src/c/OrangeGrey.c) | The whole watchface                          |
| [`src/c/Watchface 1.0 - Selvaganesh Arunmozhi.png`](src/c/Watchface%201.0%20-%20Selvaganesh%20Arunmozhi.png) | The original design |
| [`agent.md`](agent.md)           | Design spec: glyph grids, colours and layout formulas  |
| [`package.json`](package.json)   | Name, UUID, version and target platforms               |
| [`wscript`](wscript)             | Build rules, which rarely need editing                 |

### Common changes

- **Colours:** edit `COLOR_BG`, `COLOR_ORANGE` and `COLOR_GREY` at the top of
  `OrangeGrey.c`. The second value in `COLOR_FALLBACK` is for black-and-white
  watches.
- **Digits and letters:** edit the `BIG_DIGITS` and `SMALL_GLYPHS` grids, where
  `#` is a filled cell. Update the matching grid in `agent.md` too.
- **Weekday names:** edit `WEEKDAYS`. The small font only has the letters the
  English names use, so add any new ones to `SMALL_GLYPHS`; missing letters are
  skipped.
- **Spacing:** edit `prv_layout_for_cell()`. Every distance is based on the cell
  size, which is how the face fits each screen. Please don't hard-code screen
  sizes.

### Releasing your own version

Give your version its own identity in `package.json`, or it will replace this one
on any watch that has both. Change `displayName` and `author`, and set `uuid` to
a new value:

```sh
python3 -c "import uuid; print(uuid.uuid4())"
```

## Credits

Designed by [Selvaganesh Arunmozhi](https://x.com/ThisIsSelva_18).

## License

Released under the [MIT License](LICENSE). You can use, change and share it, as
long as you keep the copyright and license notice.
