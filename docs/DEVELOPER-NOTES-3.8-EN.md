# voidImageViewer-i18n 3.8 Developer Notes

This document summarizes the 3.8 architecture, code layout, key fixes, and verification results relative to 3.7. Full specifications live in `00/01/02/03`.

## 1. Where the code lives

| Module | Files | Notes |
|---|---|---|
| Pure helpers | `src/filter_logic.h`, `src/update_check.h` | standalone headers (same pattern as `left_drag.h`) shared with unit tests |
| Async update check | `src/viv.c`, `res/resource.h`, `res/voidImageViewer.rc` | `WINHTTP.dll` worker thread + `IDC_ABOUTUPDATE` (1081) + per-task CS/refcount |
| Follow System language | `src/localization.h/.c` + 10 tables, `src/viv.h/.c` | `LOCALIZATION_ID_LANGUAGE_AUTO`, `VIV_ID_LANGUAGE_AUTO`, `config_language = -1` |
| Decoders | `src/heif.c`, `src/webp.c`, `src/wic.c` | `ignore_transformations = 1`, Exif `+ 4` offset fix, overflow/stride guards |
| Stability & core | `src/viv.c`, `src/os.c/.h`, `src/string.c`, `src/ini.c`, `src/config.c`, `src/mem.c`, `src/debug.c`, `src/viv.h` | QPC tick helper, COM/GDI+ guards, clipboard, associations, metadata, UTF-8 printf, macro guards |
| UI & manifest | `res/voidImageViewer.rc`, `res/voidImageViewer.Manifest` | wider DLU dialogs, Win7–11 `<supportedOS>` |
| x64 packaging | `vs2026/voidImageViewer.sln/.vcxproj`, `build_release_both.bat`, `nsis/installer.nsi`, `nsis/build_installer.ps1`, `nsis/version.nsh`, `nsis/InstallOptions2*.ini` | Win32 configs removed; single auto-language installer outputting to `release/3.8/` |
| Unit tests | `tests/test_update_check.c`, `tests/test_filter_logic.c`, `tests/test_config_paths.c`, `tests/build_and_run_test.bat` | exercises real headers; adds 26 update-check assertions and INI/string regressions |

## 2. Key implementation notes

### 2.1 Update check (no auto-download)
- `src/update_check.h`: `update_parse_version()` accepts optional `v`/`V`, 2–4 numeric parts, and `-i18n`/`+build` suffixes; `update_parse_github_release()` scans only top-level `tag_name`, `draft`, and `prerelease` (depth `1`, string-escape aware, 256 KB cap).
- `src/viv.c`: `_viv_update_query_github()` tries `WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY` (falling back to `DEFAULT_PROXY` on Win7), enforces HTTPS/TLS 1.2 and checks the final URL remains `https://`, accepts HTTP `200` only.
- `_viv_update_task_t` owns its own `CRITICAL_SECTION` and `refcount = 2`, preventing races or UAF if the dialog or app closes mid-request.
- On newer release, prompts `MB_YESNO` and opens `https://github.com/HaiSeaman/voidImageViewer-i18n` via `ShellExecuteA`.

### 2.2 Localization
- All 10 tables are aligned at **341 entries** (UTF-8 BOM + LF).
- `localization_set_language(-1)` persists `config_language = -1` and immediately re-runs `localization_init()`.
- Radio checkmarks in `_viv_check_menus()` check `config_language` so Follow System never double-checks with the detected language.
- `viv_menu_name_to_ini_name()` maps all 11 language items to fixed ASCII keys (including `view_language_auto_keys`).

### 2.3 HEIC Exif orientation offset
- The 4-byte big-endian offset returned by `libheif` for `Exif` metadata counts bytes **after** those 4 bytes (e.g., `6` skips `"Exif\0\0"`). Previously `tiff = p + offset` missed `+ 4`, causing tag `274` in `shelf-christmas-decoration.heic` to read `0` instead of `1`. Fixed with `(size_t)offset <= size - 4` and `tiff = p + 4 + offset`.
- `heif_load()` passes `ignore_transformations = 1` so orientation is applied once by `viv.c`.

### 2.4 Build & packaging
- Only `Debug|x64` and `Release|x64` remain. `build_release_both.bat` locates VS and NSIS automatically, reads `nsis/version.nsh`, and outputs solely `release/3.8/voidImageViewer.exe` and `release/3.8/voidImageViewer-Setup.exe`.
- `nsis/installer.nsi` bundles `English` and `SimpChinese`, choosing `$LANGUAGE`, license, strings, and `InstallOptions*.ini` at runtime via `GetUserDefaultUILanguage() & 0x3FF == 4` in both `.onInit` and `un.onInit`.
- Existing `third_party/staging-*-x86` and historical `release/3.5..3.7` / `nsis/voidImageViewer-3.*.exe` remain on disk untouched; `dist_test/` is added to `.gitignore`.

### 2.5 Borderless caption overlay
- An experimental dark gradient scrim was tried and removed per user feedback; `_VIV_CAP_BTN_H` stays at `28px` (DPI-scaled) with pure white text `RGB(255, 255, 255)`.

## 3. Verification

- `cmd /c build_release_both.bat`: `Release|x64` 0 errors 0 warnings; `MakeNSIS v3.12` 0 errors 0 warnings (2 language tables in install and uninstall).
- `cmd /c tests\build_and_run_test.bat`: all tests pass (`test_left_drag`, `test_playlist_delete`, `test_config_paths`, `test_filter_logic`, `test_update_check` 26/26 at `/W4 /WX`).
- Live WinHTTP check: `api.github.com/.../releases/latest` HTTP `200`, parsed `3.7-i18n` (`3.7.0.0 < 3.8.0.0`).
- Headless HEIF test: `autumn.heic`/`autumn.heif` (`orient=0`) and `shelf-christmas-decoration.heic` (`orient=1`) pass.
- Localization auto-detect test: 12 `LANGID` mappings, Arabic RTL toggle, and Follow System revert pass.
- 10-table audit: `bom=True`, `count=341`, `fmtErr=0`, `dbl_n=False`.
- `dumpbin /dependents`: system DLLs only (adds `WINHTTP.dll`).
- PE header `0x8664` (x64), version `3.8.0.0` / installer `3.8.x64`.
- No automated GUI click testing was performed; UI visuals and portrait HEIC (`orient=6/8`) samples require manual inspection.
