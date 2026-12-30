# voidImageViewer-i18n 3.8 开发者变更说明

本文件概括 3.8 相对 3.7 的架构、代码落点、关键修复与验证结果。完整规格见 `00/01/02/03` 文档。

## 1. 核心代码落点

| 模块 | 文件 | 说明 |
|---|---|---|
| 纯逻辑筛选与更新解析 | `src/filter_logic.h`、`src/update_check.h` | 独立头文件（沿用 `left_drag.h` 模式），供主程序与单测共用 |
| 异步检查更新 UI/网络 | `src/viv.c`、`res/resource.h`、`res/voidImageViewer.rc` | `WINHTTP.dll` 异步请求 + `IDC_ABOUTUPDATE`（1081）+ 独立锁/引用计数 |
| 跟随系统语言 | `src/localization.h/.c` + 10 张语言表、`src/viv.h/.c` | `LOCALIZATION_ID_LANGUAGE_AUTO`、`VIV_ID_LANGUAGE_AUTO`、`config_language = -1` |
| HEIC/WebP/WIC 解码 | `src/heif.c`、`src/webp.c`、`src/wic.c` | `ignore_transformations = 1`、EXIF `+ 4` 偏移修复、溢出/步长保护 |
| 稳定性与基础库 | `src/viv.c`、`src/os.c/.h`、`src/string.c`、`src/ini.c`、`src/config.c`、`src/mem.c`、`src/debug.c`、`src/viv.h` | 时钟、线程/COM/GDI+ 守卫、剪贴板、关联、元数据、UTF-8 格式化、宏守卫 |
| 界面与清单 | `res/voidImageViewer.rc`、`res/voidImageViewer.Manifest` | 对话框 DLU 扩宽、Win7–11 `<supportedOS>` |
| x64 单包构建与安装 | `vs2026/voidImageViewer.sln/.vcxproj`、`build_release_both.bat`、`nsis/installer.nsi`、`nsis/build_installer.ps1`、`nsis/version.nsh`、`nsis/InstallOptions2*.ini` | 移除 Win32 配置；单一自动中/英安装器输出 `release/3.8/` |
| 单元测试 | `tests/test_update_check.c`、`tests/test_filter_logic.c`、`tests/test_config_paths.c`、`tests/build_and_run_test.bat` | 真实链接产品纯逻辑，新增 26 条更新解析断言与 INI/string 回归 |

## 2. 关键技术实现

### 2.1 检查更新（无自动下载）
- `src/update_check.h`：
  - `update_parse_version()`：支持可选 `v`/`V`、2–4 段数字、`-i18n`/`+build` 后缀，拒绝溢出/非法字符。
  - `update_parse_github_release()`：按 JSON 对象深度 `depth == 1` 与字符串转义状态解析，仅取顶层 `tag_name`/`draft`/`prerelease`，单响应上限 256 KB。
- `src/viv.c`：
  - `_viv_update_query_github()`：优先 `WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY`（Win7 回退 `DEFAULT_PROXY`），强制 HTTPS 与 `TLS 1.2`，校验重定向后 URL 仍为 `https://`，仅接受 HTTP `200`。
  - `_viv_update_task_t` 持有独立 `CRITICAL_SECTION` 与 `refcount = 2`（UI 线程与工作线程各持一份，归零释放），避免关闭关于窗口或立刻退出主程序时访问已销毁句柄/临界区。
  - 发现新版后仅弹 `MB_YESNO`，确认则 `ShellExecuteA(..., "open", "https://github.com/HaiSeaman/voidImageViewer-i18n", ...)`。

### 2.2 语言与本地化
- 全部 10 张表统一为 **341 条**（334 + 1「跟随系统」+ 6 检查更新），保留 UTF-8 BOM + LF。
- `localization_set_language(-1)` 会写入 `config_language = -1`、重新调用 `localization_init()` 检测 `GetUserDefaultUILanguage()` 并保存配置。
- `_viv_check_menus()` 中语言菜单单选勾选全部改用 `config_language`（而非 `localization_language`），保证「跟随系统」互斥正确。
- `viv_menu_name_to_ini_name()` 为全部 11 个语言菜单项使用固定 ASCII 键名（含 `view_language_auto_keys`）。

### 2.3 HEIC EXIF 方向偏移（关键缺陷）
- `libheif` 返回的 `Exif` 元数据前 4 字节为大端偏移（如 `00 00 00 06` 跳过 `Exif\0\0`），偏移基准是**第 4 字节之后**。
- 原先写成 `tiff = p + offset`，导致 `shelf-christmas-decoration.heic` 中实际存在的标签 `274`（值为 `1`）被读成 `0`。已修正为 `tiff = p + 4 + offset; tiff_size = size - 4 - offset;` 并用无符号校验 `(size_t)offset <= size - 4`。
- `heif_load()` 设置 `dec_opts->ignore_transformations = 1`，统一由 `viv.c` 按 EXIF 旋转一次。

### 2.4 构建与发布约束
- 仅保留 `Debug|x64` 与 `Release|x64`；`build_release_both.bat` 自动定位 VS 与 NSIS，读取 `nsis/version.nsh`，仅向 `release/3.8/` 产出 `voidImageViewer.exe` 与 `voidImageViewer-Setup.exe`。
- `nsis/installer.nsi` 内嵌 `English` 与 `SimpChinese`，在 `.onInit` 与 `un.onInit` 中按 `GetUserDefaultUILanguage() & 0x3FF == 4` 动态切换 `$LANGUAGE`、`LicenseLangString`、`LangString` 和运行期选用的 `InstallOptions*.ini`。
- `third_party/staging-*-x86` 与历史 `release/3.5..3.7`、`nsis/voidImageViewer-3.*.exe` 按约定保留未删；临时目录 `dist_test/` 已加入 `.gitignore`。

### 2.5 无边框顶部样式决定
- 曾按方案尝试顶部半透明渐变遮罩，实测视觉欠佳后已彻底移除；`_VIV_CAP_BTN_H` 保持 `28px`（按 DPI 缩放），文件名文字保持纯白 `RGB(255, 255, 255)`。

## 3. 验证记录

- `cmd /c build_release_both.bat`：`Release|x64` 0 错误 0 警告；`MakeNSIS v3.12` 0 错误 0 警告（Install/Uninstall 均为 2 语言表）。
- `cmd /c tests\build_and_run_test.bat`：全部通过（`test_left_drag` 16/16、`test_playlist_delete` 含 `--show-bug`、`test_config_paths` 含 INI 与 `string.c` 回归、`test_filter_logic` 链接真实 `filter_logic.h`、`test_update_check` 26/26 `/W4 /WX`）。
- 线上 WinHTTP 实测：`api.github.com/.../releases/latest` 返回 HTTP `200`（`15443` 字节），解析出 `tag=3.7-i18n`（`3.7.0.0 < 3.8.0.0`）。
- 无界面 HEIF 实测：`autumn.heic` / `autumn.heif`（`orient=0`）与 `shelf-christmas-decoration.heic`（`orient=1`）解码通过。
- 语言自动识别实测：12 组 `LANGID` 映射、手动切阿拉伯语 `RTL=1` 及切回「跟随系统」`RTL=0` 全过。
- 10 张语言表核验：`bom=True`、`count=341`、`fmtErr=0`、`dbl_n=False`。
- `dumpbin /dependents release\3.8\voidImageViewer.exe`：仅依赖 Windows 系统 DLL（新增 `WINHTTP.dll`）。
- PE 头核验：`0x8664`（x64），版本资源 `3.8.0.0` / 安装器 `3.8.x64`。
- 未执行自动化 GUI 点击测试；界面与竖拍 HEIC（`orient=6/8`）仍需人工验收。
