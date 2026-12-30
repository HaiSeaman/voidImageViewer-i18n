# RELEASE NOTES — voidImageViewer-i18n 3.8

Release date: 2026-12-30  
Previous version: 3.7 (2026-11-18)

## One-line summary

3.8 streamlines releases to **x64-only with automatic OS language matching** (just two executables: `voidImageViewer.exe` and `voidImageViewer-Setup.exe`), adds a **Check for Updates** button in the About dialog (checks GitHub and opens the project page — never auto-downloads), completes **all 8 remaining v3.7/v3.8 translations**, and delivers a comprehensive stability, decoding, UI/DPI, and security bug-fix pass.

---

## 1. x64-only & two-file releases

- **Drops x86 (32-bit) builds**: `Debug|Win32` and `Release|Win32` configurations are removed from `vs2026/voidImageViewer.sln` and `voidImageViewer.vcxproj`; only `x64` remains.
- **Unified auto-language installer**: replaces separate `en-US` and `zh-CN` installers with a single `voidImageViewer-Setup.exe` that automatically selects Simplified Chinese on Chinese Windows and English on all other systems (both install and uninstall).
- **Only two release artifacts** under `release/3.8/`:
  - Portable x64: `voidImageViewer.exe`
  - Installer x64: `voidImageViewer-Setup.exe`
- **One-click packaging**: `build_release_both.bat` and `nsis/build_installer.ps1` locate Visual Studio and NSIS automatically, read the version from `nsis/version.nsh`, and output only those two files.

## 2. Follow System language

- Defaults to `language=-1`, automatically matching the Windows display language on every launch across all 10 built-in languages (English fallback for others).
- Adds **Follow System** plus a separator at the top of **View → Language** so users can revert anytime after a manual override.
- Radio checkmarks now track `config_language`, avoiding double checks when Follow System is active.
- **Completes 8 translations**: translates all 71 v3.7 English fallback entries in `ja/ko/de/fr/es/pt/it/ar` into proper one-entry-per-line entries; all 10 language tables now align at **341 entries** (UTF-8 BOM intact, zero format-placeholder mismatches).

## 3. Manual Check for Updates (About dialog)

- Adds a **Check for Updates** button to the **left** of **Project** in the About dialog (`Check for Updates` → `Project` → `OK`).
- Uses built-in Windows `WINHTTP.dll` (no extra dependencies, respects system proxies on Win7–11) on a background thread to query:
  `https://api.github.com/repos/HaiSeaman/voidImageViewer-i18n/releases/latest`
- Standalone parser `src/update_check.h` reads only top-level `tag_name`, `draft`, and `prerelease`, skips drafts/prereleases, and supports optional `v` prefix, 2–4 numeric parts, and `-i18n` suffixes (matching tags such as `3.7-i18n`).
- Shows “Checking...” while running and never blocks the UI; protected by a per-task critical section and reference count so closing the dialog or app mid-request is completely safe.
- **No auto-download**: when a newer release exists, a prompt shows current vs. latest versions and opens `https://github.com/HaiSeaman/voidImageViewer-i18n` in your browser on confirmation.

## 4. UI & interaction improvements

- Changes the default filter shortcut from `Alt+F` to **`Ctrl+F`** (avoids colliding with `&File`), and positions the filter bar below the borderless caption strip.
- Removes duplicate top-level items from the borderless context menu (commands remain in their submenus); `Shift + Right-Click` always opens the menu.
- Improves dialog layouts and high-DPI scaling: wider Options/Associations, Custom Rate, Edit Key, Filter, Favorites (resizable + horizontal scrollbar), and Image Information (uses `MapDialogRect`); removes the redundant Cancel button from About; disables IME during shortcut key capture.
- Adds Windows 7–11 `<supportedOS>` entries to the manifest and fixes multi-monitor centering and maximized work-area calculation.

## 5. Bug fixes & hardening

- **HEIC/HEIF orientation (critical)**: sets `ignore_transformations = 1` in `libheif` so orientation is applied once by the viewer, and fixes `heif_get_orientation()` missing the `+ 4` byte offset past the big-endian Exif header (which previously made orientation read `0` on every HEIC file); adds overflow/alignment checks in `__imp__aligned_malloc` and stride validation.
- **Animation, rendering & timing**: fixes animated WebP downscale/preload bounds, DC bitmap selection ordering during rotate/delete, multi-page TIFF/ICO `DimensionIDs[0]` tracking, `frame_delay` null guard, `_viv_get_mipmap` `C4715` missing return, `_viv_StretchBltStitch` non-zero `xSrc/ySrc` and tile capping, pixel sampling bounds/`CLR_INVALID`, XP-safe monotonic `os_get_tick_ms()` transitions, and aborting stale fades on resize.
- **Files, threads & system integration**: fixes `_viv_reply_add` double-free, `CreateThread` failure cleanup, load-thread wait on exit, `_viv_com_ok`/`_viv_gdiplus_ok` shutdown guards, atomic animation timer flags, rename/move playlist sync, `.`/`..`/reparse-point skipping, clipboard `GlobalLock`/`SetClipboardData` leak guards, fixed ASCII INI keys in `viv_menu_name_to_ini_name`, safer single-instance closing, `config_appdata` rollback on UAC cancel, and association ownership checks with `SHChangeNotify`.
- **Core libraries & metadata**: adds missing Property System GUIDs, `ReleaseDC` fix, `os_browse_for_folder`, and datetime length check in `os.c`; fixes negative `%f`, 4-byte UTF-8 surrogate pairs, null `%s/%S`, and `INT64_MIN` in `string.c`; updates `wic.c`, `webp.c`, `ini.c`, `mem.c`, `debug.c`, `config.c`; guards `_WIN32_IE`/`_WIN32_WINNT` in `viv.h` to clear `C4005`.
- **Installer**: unquotes `UninstallString`, updates copyright to `2025-2026`, uses random per-run `$PLUGINSDIR` during uninstall, and adds 4 DLU clearance to `InstallOptions2*.ini`.
- **Real unit tests**: extracts `src/filter_logic.h` and `src/update_check.h`; replaces the tautological `if (0)` test in `test_filter_logic.c`; adds `test_update_check.c` (26 assertions) and INI/string regression checks in `test_config_paths.c`.

## 6. Release files (x64 only)

- Portable x64: `voidImageViewer.exe`
- Installer x64 (auto Chinese/English UI): `voidImageViewer-Setup.exe`

## 7. Upgrade notes & known limitations

- Replace the old exe or run `voidImageViewer-Setup.exe`; `voidImageViewer.ini` remains backward compatible.
- Existing configs that explicitly saved `language=0/1` can switch back via **View → Language → Follow System**.
- The borderless caption strip remains fully transparent with no dark gradient overlay.
- Unauthenticated GitHub API requests are limited to 60/hour per IP (HTTP `403` when exceeded); without connectivity or a system proxy, update checks time out after ~8–10 seconds with an error code.
- No automated GUI click testing was performed; please manually verify UI visuals and portrait HEIC (`orient=6/8`) samples.
