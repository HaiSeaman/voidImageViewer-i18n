# void Image Viewer (Multilingual & Enhanced Fork)

<img src="assets/662838a0273479efb85589be9463328c.png" width="1461" height="826" alt="662838a0273479efb85589be9463328c.png">

English | [简体中文](README_CN.md)

> A lightweight, blazing-fast image viewer built for Windows, featuring seamless switching between 10 UI languages, 1:1 pixel-perfect zoom by default, and smooth animated GIF / WebP playback.
> This project is based on [voidtools/voidImageViewer](https://github.com/voidtools/voidImageViewer) with immersive-experience enhancements and multilingual support.
> **Current version: v3.8**

[Download](#download) | [Key Changes](#key-changes-compared-to-the-original) | [Features](#features) | [Usage](#usage) | [Building from Source](#building-from-source) | [License](#license-and-acknowledgements)

---

## About This Fork

First and foremost, our deepest respect goes to the original author **voidtools / David Carpenter**. `voidImageViewer` inherits the same design philosophy as [Everything](https://www.voidtools.com/) — ultra-lightweight, millisecond-level startup, and a low memory footprint.

This fork builds on that foundation with comprehensive enhancements: **10 UI languages**, **1:1 actual-size viewing by default with persistent settings**, plus immersive experience improvements such as cross-fade transitions.

### Key Changes Compared to the Original

| Area | Description |
| --- | --- |
| **Multilingual support (i18n)** | 10 built-in languages (Simplified Chinese, English, Japanese, Korean, French, German, Spanish, Portuguese, Italian, Arabic), automatic system-language detection, instant switching from the menu (no restart required), and automatic RTL layout for Arabic. |
| **Default 1:1 actual-size zoom** | Overrides the original fit-to-window zoom logic: images open at **1:1 (100%) original pixel size** by default, and the preference is persisted in `voidImageViewer.ini`. |
| **Slideshow cross-fade transition** | Adds a smooth fade-in/fade-out transition between slideshow slides. Enable it under "View → Transition Effect" with a customizable duration (50–2000 ms). |
| **Borderless immersive viewing** | Hides the title bar, menu bar, status bar and thick window borders by default; everything is controlled via the right-click menu and keyboard shortcuts to maximize the viewing area. |
| **Window fit & title options** | The window can auto-fit to the image size to eliminate white margins; the title bar can show the full path, the file name only, or nothing at all. |
| **Documentation** | Complete technical documentation, configuration guide and build instructions in both English and Chinese. |
| **Stability hardening (v3.2)** | Fixed a crash when deleting images during shuffle playback (use-after-free) and undefined behavior in animation pause / status-bar pixel values; consolidated duplicated parsing code in the Everything integration while keeping all safety checks; removed build artifacts and dead code from the repository. |
| **Experience & hardening (v3.3)** | Adds a top-left file-name caption aligned with the custom window buttons (hidden in fullscreen) and an ESC shortcut (exit fullscreen / close the viewer); fixes corrupted file-association descriptions for .jpg/.png/.tif/.tiff/.webp (8-bit string-id truncation); removes 25 never-effective ARM/MIPS compile units and dead project configurations; all build scripts are now vswhere-portable. |
| **Interaction fixes & audit (v3.4)** | Fixes ghosting/misalignment of the borderless overlay while dragging an image, and restores middle-button drag-scrolling (broken since an early version); replaces the "Help" submenu at the bottom of the context menu with a single "About" item and adds a repository link button to the About dialog; completes a full-database translation-completeness and code-cleanliness audit. |
| **Menu simplification & stability (v3.5)** | Trims the top level of the right-click menu (removes the four "Allow Shrinking / Keep Aspect Ratio / Fill Window / 1:1" entries that duplicated the View submenu — the commands and shortcuts are fully preserved); fixes six stability hazards (a failed string copy that did not terminate its buffer, a duplicated 1:1 check-mark refresh, uninitialized locals and image pointer, an unchecked pen handle, a duplicated header declaration); removes 15 unused resource IDs and leftover build artifacts. |
| **Battery-friendly & memory-safe (v3.6)** | The animation timer no longer polls every 1 ms — it now follows the actual frame duration and **truly stops when paused** (wake-ups drop from ~1000/s to ~10/s, which helps laptop battery life); adds a **memory guard for animated images** (decoding resolution is reduced automatically above 500 MB — measured reductions up to 94% — preventing huge animations from exhausting memory); the pixel-sampling path now reuses one cached DC; fixes three defects (long-filename buffer overflow, per-frame EXIF orientation flipping in animated WebP, division-by-zero NaN when resizing with no image), plus six latent hazards and five build-configuration issues. |
| **x64-only, auto OS language & update check (v3.8)** | Drops x86 and split `en-US`/`zh-CN` builds: releases now contain only `voidImageViewer.exe` (x64 portable) and `voidImageViewer-Setup.exe` (x64 installer auto-matching OS UI language). Adds a **Follow System** menu entry (default `language=-1`), a **Check for Updates** button in the About dialog (checks GitHub Releases API via WinHTTP and opens the project page without auto-downloading), fixes HEIC EXIF orientation offset (`+4`), changes filter shortcut to `Ctrl+F`, and completes all 8 v3.7/v3.8 translations plus stability/UI fixes. |
| **Browsing & image information (v3.7)** | Adds **Recent Files / Favorites** (File menu and context menu; 20 recent entries, 100 favorites); adds **playlist filtering by name** (`Ctrl+F` floating bar, file-name/full-path matching, works with shuffle and preloading); adds an **Image Information panel** (`Ctrl+I`, modeless, file/image/EXIF/GPS, Property System + GDI+ fallback, Copy All). Also fixes the greyed-out favorite command, wrong recent path during preload activation, zero-match filter clearing the playlist, RTL not restored, malformed EXIF handling and more. |

---

## Features

### Multilingual & Localization

- **Seamless switching between 10 languages**:
  - Simplified Chinese (`Simplified Chinese`)
  - English (`English`)
  - Japanese (`Japanese`)
  - Korean (`Korean`)
  - French (`French`)
  - German (`German`)
  - Spanish (`Spanish`)
  - Portuguese (`Portuguese`)
  - Italian (`Italian`)
  - Arabic (`Arabic` — supports RTL right-to-left mirrored layout)
- **Follow System language (default)**: automatically matches the Windows UI language on every launch (all 10 supported languages; falls back to English). Manual overrides are still available under **View → Language**, with a **Follow System** option to revert anytime.
- **Dynamic redraw**: switching languages takes effect instantly without a restart — the menu bar, context menu and dialogs all update on the fly.

### Image Formats & Decoding

- **Currently supported formats**:
  - **Common formats**: JPEG/JPG, PNG, BMP, TIFF/TIF, ICO (GDI+ / native Win32).
  - **WebP**: static WebP and multi-frame animated WebP (with a bundled lightweight `libwebp` decoder).
  - **Animated GIF**: frame-by-frame playback (native GDI+).
  - **HEIC/HEIF**: bundled `libheif` + `libde265` open-source decoders (MIT licensed), works out of the box — **no need** to install the system "HEIF Image Extensions" component; supports HEVC photos shot on iPhone and other devices, with automatic EXIF orientation rotation.
- **Extra-large image rendering**: high-resolution image rendering and panning, with a built-in safe-arithmetic library that guards against memory-size multiplication overflow.
- **Note**: decoders for formats such as AVIF, APNG, TGA, WMF/EMF and CUR/ANI are not implemented yet and have been removed from the file picker and the Everything search filters accordingly, avoiding "listed but cannot open" situations.

#### Supported Image Formats at a Glance

| Category | Extensions | Decoder / Implementation | Rendering Notes |
| :--- | :--- | :--- | :--- |
| **Common standard formats** | `.jpg`, `.jpeg`, `.png`, `.bmp`, `.tif`, `.tiff`, `.ico` | GDI+ / native Win32 | Exif auto-rotation, alpha transparency, crisp pixel rendering |
| **Animated GIF** | `.gif` | GDI+ frame decoding | Frame-by-frame animated GIF playback with playback controls |
| **WebP** | `.webp` | Bundled open-source `libwebp` decoder | Static WebP and smooth multi-frame animated WebP playback |
| **HEIC/HEIF** | `.heic`, `.heif` | Bundled `libheif` + `libde265` decoders (uses the system WIC component first when available) | Opens iPhone HEVC photos without the system HEIF extension |

### Viewing & Zooming

- **Multiple zoom modes**: 1:1 actual size (default) / Best fit / Fill window / Allow shrink / Maintain aspect ratio.
- **Pan & Scan**: fine-tuning in eight directions, centering, and proportional canvas/window adjustment.
- **Smart drag panning (v3.1)**: when the image is zoomed in beyond the window, hold the left mouse button and drag to pan around; when the image is fully visible, dragging a normal window still moves the window, and a maximized window will not be accidentally restored. Fullscreen and caption-visible modes behave as before.
- **High-performance mipmaps**: pre-generates multi-level downscaled images for zoomed-out display, eliminating pixel-aliasing artifacts and improving rendering performance.
- **Smooth zooming**: fine adjustment with the mouse wheel plus smooth zoom in/out via hotkeys.

### Animation & Slideshow

- **Animation controls**: play/pause, single-frame stepping, jump to first/last frame, and playback speed adjustment (faster/slower/reset).
- **Slideshow**: customizable interval from 250 ms to 60 s, or automatic playback following the animation's intrinsic frame rate.
- **Cross-fade transition**: fade-in/fade-out transition animation with a customizable duration (50 ms–2000 ms).
- **Sleep prevention**: automatically blocks the screensaver and system sleep while a slideshow or animation is playing.

### Navigation & Everything Integration

- **Smart preloading**: "preload next image" and "cache previous image" for lag-free image switching.
- **Flexible sorting**: by file name, file size, modification time, creation time, or full path, in ascending/descending order, with **Natural Sort** support.
- **Filter by name (v3.7)**: press `Ctrl+F` for a floating filter bar; live file-name or full-path matching, `Enter` jumps to the next match, `Esc` clears. Filtering only affects navigation candidates — it never deletes or reorders the playlist, and zero matches never clears it.
- **Recent Files / Favorites (v3.7)**: two new File submenus; up to 20 recent entries and 100 favorites, with a manager dialog for open/remove/clear.
- **Everything integration**: directly use local global search results from [Everything](https://www.voidtools.com/) as the image playlist.

### Image Information panel (v3.7)

- Press `Ctrl+I` to open a modeless information window; it refreshes while you browse.
- Two-column ListView: file information, image information, EXIF and GPS.
- EXIF is read from the Windows Property System first, with a GDI+ property fallback when core fields are missing; unreadable metadata is reported as “No readable EXIF data”.
- “Copy All” / `Ctrl+C`, remembered window geometry, RTL and high-DPI support.

### File & Editing Operations

- **File management**: open single files/folders, drag-and-drop loading, quick cut/copy/paste, and move/copy to a specified directory.
- **Clipboard & image handling**: copy the image to the clipboard in one click, copy the file path, automatic rotation by EXIF orientation (`System.Photo.Orientation`), and lossless rotation.
- **Wallpaper & printing**: set the image as the desktop wallpaper and invoke the system print dialog.

### About & Update Check (v3.8)

- Click **Check for Updates** (left of **Project** in the About dialog) to check the latest formal GitHub Release via built-in `WINHTTP.dll` (no auto-download, never blocks the UI). When a newer version is found, confirm to open `https://github.com/HaiSeaman/voidImageViewer-i18n` in your browser.

### Interface & Hotkey Customization

- **Key mapping**: every keyboard shortcut can be added, modified and removed.
- **Mouse hotkeys**: left button, right button, wheel, Ctrl+wheel, side buttons (XButton) and more can be freely assigned (e.g. drag-pan, wheel zoom, image switching).
- **Portable configuration**: settings are written to `voidImageViewer.ini`, saved either next to the executable or in `%APPDATA%`, with multi-instance support.

---

## Download

- **Release builds**: visit the GitHub [Releases](../../releases) page to download the latest build.
- **Official original resources**:
  - Voidtools forum thread: [https://www.voidtools.com/forum/viewtopic.php?t=5623](https://www.voidtools.com/forum/viewtopic.php?t=5623)
  - Voidtools GitHub repository: [https://github.com/voidtools/voidImageViewer](https://github.com/voidtools/voidImageViewer)

**v3.8 release files**: 64-bit (`x64`) only — no separate `x86`, `en-US`, or `zh-CN` builds. Both executables automatically follow the Windows UI language.

| Type | File |
| --- | --- |
| Portable x64 | `voidImageViewer.exe` |
| Installer x64 (auto language) | `voidImageViewer-Setup.exe` |

---

## Usage

### Quick Start

1. Double-click `voidImageViewer.exe` to launch, or drag image files directly into the program window.
2. **Right-click** to bring up the main menu (borderless immersive mode is enabled by default).
3. Scroll the mouse wheel or press `↑` / `↓` to switch to the previous/next image.
4. Press `Ctrl+F` to open the name filter bar; `Enter` jumps to the next match, `Esc` clears it.
5. Press `Ctrl+I` to open the Image Information panel (file / image / EXIF / GPS).
6. Right-click → File → Recent Files / Favorites to reopen an image quickly or favorite the current one.
7. Press `F` or use the right-click menu to enter fullscreen mode; the current image's file name is shown in the top-left corner.
8. Press `ESC`: exits fullscreen, or closes the viewer when not fullscreen.

### Switching the UI Language

By default the UI automatically follows your Windows display language (**Follow System**). To override temporarily, right-click and choose **View → Language**, and pick **Follow System** anytime to revert.

### Command-line Options

Run `voidImageViewer.exe /?` in a command prompt to see the help:

```text
Usage:
voidImageViewer.exe [/switches] [filename...]

Common switches:
/slideshow      Start playing a slideshow right after launch.
/fullscreen     Start in fullscreen mode.
/maximized      Start with the window maximized.
/window         Start in normal window mode.
/ontop          Keep the window always on top.
/minimal        Start in borderless mode.
/compact        Start with a compact border.
/x <x> /y <y> /width <w> /height <h>   Custom initial window position and size.
/rate <ms>      Slideshow interval in milliseconds.
/name           Sort by file name.
/size           Sort by file size.
/dm             Sort by modification time.
/shuffle        Shuffle the playlist.
/appdata        Force the configuration into the AppData directory.
/noappdata      Force the configuration next to the EXE (portable mode).
```

*Note: this fork also fully accepts switches with a `-` prefix (e.g. `-fullscreen`).*

---

## Configuration

All settings are stored in the `voidImageViewer.ini` file. Common key options:

| Key | Description | Default |
| --- | --- | --- |
| `language` | UI language (`-1` = auto detect, `0` = English, `1` = Chinese...) | `-1` |
| `auto_zoom` | Enable automatic zoom settings | `1` |
| `auto_zoom_type` | Auto zoom type (`0` = 50%, `1` = 100%, `2` = 200%, `3` = Auto fit) | `1` |
| `fit_window_to_image` | Auto-fit the window to the image size | `1` |
| `show_caption` | Show the window title bar | `0` (hidden) |
| `show_menu` | Show the main menu bar | `0` (hidden) |
| `show_status` | Show the bottom status bar | `0` (hidden) |
| `transition_type` | Slideshow transition effect (`0` = none, `1` = cross-fade) | `1` |
| `transition_duration` | Cross-fade transition duration in ms (50–2000) | `300` |
| `title_bar_format` | Title bar format (`0` = full path, `1` = file name only, `2` = none) | `1` |
| `preload_next` | Preload the next image | `1` |
| `cache_last` | Cache the previous image | `1` |
| `recent_count` / `recent_0..19` | Recent Files count and path list | `0` / empty |
| `favorite_count` / `favorite_0..99` | Favorites count and path list | `0` / empty |
| `info_x` / `info_y` / `info_wide` / `info_high` | Image Information window geometry | `0` (centered first time) |

---

## Building from Source

This project is written in standard C and depends on the Win32 API.

### Requirements

- **Compiler**: Microsoft Visual Studio 2026 or newer (with the "Desktop development with C++" workload; the project toolset is `v145`)
- **Build tool**: MSBuild
- **Supported systems**: Windows 7 / 8 / 10 / 11

### Build Steps

1. Clone the repository:
   ```bash
   git clone https://github.com/your-username/voidImageViewer.git
   cd voidImageViewer
   ```
2. Open `vs2026/voidImageViewer.sln` in Visual Studio.
3. Select the target platform (`x64`) and the configuration (`Release`).
4. Click **Build → Build Solution**. The compiled executable is placed under `vs2026/x64/Release/`.

To build and package both release artifacts (`release/3.8/voidImageViewer.exe` and `release/3.8/voidImageViewer-Setup.exe`), run:

```cmd
build_release_both.bat
```

---

## License and Acknowledgements

- **License**: this project is released under the [MIT License](LICENSE).
- **Original author**: [voidtools / David Carpenter](https://www.voidtools.com/).
- **Third-party decoder library**: bundles [libwebp](https://chromium.googlesource.com/webm/libwebp) to provide full WebP decoding support.
