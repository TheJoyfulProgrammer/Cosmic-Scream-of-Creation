# AstroCosmic Systems Theme Song (SFML 3 • C++26)

> *Submitted for your approval:* a fullscreen, self-running “theme song splash show” for **AstroCosmic Systems** — animated background (ShaderToy-derived distortion), crisp logo/title overlays, timed lyric subtitles, and an end-card message… then it loops like it owns the place.

This project is intentionally simple to build and fun to customize: swap the MP3, tweak the lyric timeline, drop in a new background/logo, or tune the shader intensity.

---

## What it does

- **Fullscreen show** (starts on a keypress)
- **Background fade-in** → **music begins**
- **Logo + titles fade in** (after a short delay), then fade out at a specific song time
- **Lyric lines** appear in the lower third based on a **MM:SS timeline**
- **Final message** fades in, holds, fades out
- **Background fades out** → a few seconds of darkness → **automatic loop restart**
- **ESC** exits immediately (because sometimes you need to bail out of the Twilight Zone)

---

## Quick preview (repo assets)

Background image [scaled down for distribution purposes]:

![Theme Background](assets/Theme-Song-Background-v1.png)

Logo [trademarked] (embedded via HTML because GitHub + spaces in filenames can be… temperamental):

<img src="assets/AstroCosmic%20Systems%20LOGO%20-%20225x225.png" width="225" alt="AstroCosmic Systems Logo" />

Audio (download/play locally from the repo):

- `assets/Cosmic Scream of Creation - V1.mp3`

---

## Controls

| Action                         | Input       |
| ------------------------------ | ----------- |
| Start the show (when prompted) | **Any key** |
| Quit                           | **ESC**     |

> Note: The window is created **fullscreen immediately**, even while waiting for the “press any key” prompt.

---

## Requirements

### Build tools

- **CMake** ≥ 3.24
- **Ninja** (recommended; used by the provided scripts)
- A **C++26-capable** compiler (Clang/MSVC/GCC new enough to handle `-std=c++26`)

### Libraries

- **SFML 3** (components: `Graphics`, `Audio`)

> The CMake build expects SFML 3 to be discoverable via `find_package(SFML 3 REQUIRED COMPONENTS Graphics Audio)`.

---

## Build & Run

### Option A: Use the provided scripts (Linux / macOS / MSYS2 Bash)

From the repository root:

```bash
./BuildRun.sh
```

Or separately:

```bash
./Build.sh
./Run.sh
```

What they do:

- Configure in `./build`
- Build Release with Ninja
- Run `AstroCosmicThemeSong` (or `.exe`)

### Option B: Manual CMake (any platform)

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Run it:

```bash
./build/AstroCosmicThemeSong
# or on Windows:
./build/AstroCosmicThemeSong.exe
```

---

## Runtime assets (important)

This app loads runtime assets from `assets/` and the shader from `shaders/`.

Good news: the **CMake build copies** these folders next to the executable after building:

- `build/assets/...`
- `build/shaders/scramble.frag`

So the easiest workflow is:

1) build
2) run from `build/`

If you run the executable from somewhere else, you’ll need the `assets/` and `shaders/` folders alongside it.

---

## Project structure

```
.
├── assets/
│   ├── AstroCosmic Systems LOGO - 225x225.png
│   ├── Cosmic Scream of Creation - V1.mp3
│   ├── NovaSquare-Regular.ttf
│   ├── Rye-Regular.ttf
│   └── Theme-Song-Background-v1.png
├── shaders/
│   └── scramble.frag
├── src/
│   └── main.cpp
├── CMakeLists.txt
├── Build.sh
├── Run.sh
└── BuildRun.sh
```

---

## How it works (high level)

1. **Loads assets** (background, logo, fonts, MP3).
2. Creates a **RenderTexture** (`sceneRT`) sized to the window.
3. Draws the **background** into `sceneRT`.
4. Draws `sceneRT` to the window using a **fragment shader** (`scramble.frag`) that warps/distorts the image over time.
5. Draws **crisp overlays** (logo/title/lyrics/final text) *on top* (not shader-distorted), with timed alpha fades.
6. Uses `sf::Music` to play audio and derives **song time** from `music.getPlayingOffset()` for lyric scheduling.

---

## Editing lyrics (timeline-driven subtitles)

Lyrics are currently hard-coded in `src/main.cpp` inside:

```cpp
static std::vector<LyricLine> makePlaceholderLyrics()
```

Each line uses:

- `start` time `"MM:SS"`
- `end` time `"MM:SS"`
- the lyric text

Example:

```cpp
add("00:24", "00:30", "The galaxies are trembling with a heavy weight");
```

### Tips

- Keep times increasing and non-overlapping for clean results.
- The app computes when to begin the final message based on the **last lyric end time**.
- If your lyric times are all `00:00`, there’s a fallback pacing so the ending doesn’t trigger instantly.

---

## Customization knobs (the fun switches)

In `main()` you’ll find timing constants like:

- `kBackgroundFadeInSeconds`
- `kOverlayFadeInDelaySeconds`
- `kIntroFadeOutStartSongSeconds`
- `kLyricsStartSongSeconds`
- `kFinalTextHoldSeconds`
- `kDarkAfterFinalSeconds`

You can tailor the show pacing without touching the rest of the logic.

### Swap assets

These filenames are defined near the top of `main()`:

- Background: `Theme-Song-Background-v1.png`
- Logo: `AstroCosmic Systems LOGO - 225x225.png`
- Fonts: `NovaSquare-Regular.ttf`, `Rye-Regular.ttf`
- Music: `Cosmic Scream of Creation - V1.mp3`
- Shader: `shaders/scramble.frag`

Drop in new files and either:

- rename them to match, **or**
- update the constants.

---

## Shader note & credit

The fragment shader in `shaders/scramble.frag` is a **ShaderToy → SFML** port and is credited in-file:

- ShaderToy source reference is included in the comments
- It implements a controlled “scrambling / warping” style effect
- The shader uses uniforms:
  - `iTime`
  - `iResolution`
  - `iChannel0` (SFML current texture)

If you want the logo to be distorted too, uncomment the line in `main.cpp`:

```cpp
// sceneRT.draw(logoSceneSprite);
```

(Then the logo will be part of `iChannel0` and get the same treatment.)

---

## Troubleshooting

### “Failed to load …” (assets/shader missing)

- Make sure you’re running from `build/` **or** that `assets/` and `shaders/` are next to the executable.
- Rebuild once to trigger the post-build copy step.

### “Shaders aren't available on this system.”

- SFML reports shaders unavailable when the underlying graphics stack can’t support them.
- Try updating GPU drivers or running on a machine with proper OpenGL support.

### Audio won’t play / MP3 won’t open

- Some platform builds can be finicky with MP3 depending on how SFML was packaged.
- Quick workaround: convert your track to **OGG** and update the filename constant + asset file.

### Fullscreen is… too fullscreen

Yep. This is a “show” app. If you want windowed mode:

- replace `sf::State::Fullscreen` with a normal window state
- pick a resolution (e.g. 1280x720) instead of `getDesktopMode()`

---

## Contributing

If you want to extend this into a full “AstroCosmic Show Engine,” some obvious next steps:

- Load lyrics from a `lyrics.json` / `lyrics.srt` file
- Add a debug overlay (show song time, current lyric index, FPS)
- Add hotkeys:
  - Space = pause/resume
  - Left/Right = scrub ±5 seconds
  - F = toggle fullscreen
- Add multiple shader “scenes” and crossfade between them

PRs are welcome — keep it clean, keep it reproducible, keep it cosmic.

---

## License

This repository currently has the **Mozilla Public License  Version 2.0** license.

The **AstroCosmic Systems** logo is a trademark and is owned by Walter W. Whitman.

The song included in this project is copyright 2026, by Walter W. Whitman. All Rights Reserved.

The background image used in this project, scaled down for distribution purposes, is copyrighted 2026, by Walter W. Whitman. All Rights Reserved.

---

## Credits

- Built with **SFML 3** (Graphics + Audio)
- Shader effect ported from **ShaderToy** (see `shaders/scramble.frag` header for specifics)
- AstroCosmic Systems branding/audio/art assets included under this repo’s licensing terms (see above)

---

*And so the curtain rises: a logo, a song, a shimmering distortion of spacetime… and a small reminder that the future doesn’t arrive politely. It kicks the door in.*
