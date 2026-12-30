# RELEASE NOTES — voidImageViewer-i18n 3.8

发布日期：2026-12-30  
上一版本：3.7（2026-11-18）

## 一句话版本

3.8 全面收口为**纯 x64 + 自动跟随系统语言**的双文件发布形态（`voidImageViewer.exe` 与 `voidImageViewer-Setup.exe`），新增**关于窗口一键检查更新**（仅提示并跳转项目地址，不自动下载），补齐全部 **8 种外语的 v3.7/v3.8 翻译**，并完成一轮从解码器、线程生命周期、剪贴板/注册表到对话框排版的深度 bug 修复与安全加固。

---

## 一、纯 x64 与统一双文件发布（重要变更）

- **不再提供 x86（32 位）构建**：VS 解决方案与工程移除全部 `Debug|Win32`、`Release|Win32` 配置，仅保留 `x64`。
- **不再拆分 `en-US` / `zh-CN` 安装包**：合并为单个 `voidImageViewer-Setup.exe`，启动与卸载时自动检测 Windows 系统界面语言（中文系统显示简体中文向导，其他系统显示英文向导）。
- **固定只发布 2 个 x64 文件**（输出目录 `release/3.8/`）：
  - 便携版：`voidImageViewer.exe`
  - 安装版：`voidImageViewer-Setup.exe`
- **一键打包脚本**（`build_release_both.bat` 与 `nsis/build_installer.ps1`）：自动定位 Visual Studio 与 NSIS，读取 `nsis/version.nsh` 版本号，一次产出上述 2 个文件。

## 二、全局跟随系统语言（新增「跟随系统」入口）

- 软件默认 `language=-1`，每次启动自动匹配 Windows UI 语言（支持简体中文、英语、日语、韩语、法语、德语、西班牙语、葡萄牙语、意大利语、阿拉伯语，其余系统回退英语）。
- 「查看 → 语言」菜单顶部新增 **「跟随系统 / Follow System」** + 分隔线：手动切换语言后，随时可一键恢复跟随系统。
- 菜单单选勾选改按 `config_language` 判断，避免跟随系统时与当前识别出的语言同时打两个勾。
- **补齐全部 8 种外语缺失翻译**：将 `ja/ko/de/fr/es/pt/it/ar` 语言表中原本挤在一行的 71 条 v3.7 英文回退文本全部翻译并规范为一行一条；同步新增 v3.8 文案，全部 10 张语言表严格对齐 **341 条**（UTF-8 BOM 完整、占位符零误差）。

## 三、关于窗口一键检查更新（新增）

- 在「关于」窗口底部 **「项目地址」左侧** 新增 **「检查更新」** 按钮（按钮顺序：`检查更新` → `项目地址` → `确定`）。
- 使用 Windows 自带 `WINHTTP.dll`（零第三方依赖，支持 Win7–11 系统代理）异步请求 GitHub 正式版接口：
  `https://api.github.com/repos/HaiSeaman/voidImageViewer-i18n/releases/latest`
- 独立纯 C 解析模块 `src/update_check.h`：仅读取 JSON 最外层 `tag_name`、`draft`、`prerelease`，忽略草稿/预发布与嵌套字段；支持 `v` 前缀、2–4 段版本号与 `-i18n` 后缀（兼容 `3.7-i18n` 等标签）。
- 检查期间按钮显示「检查中...」且不会卡死窗口；独立临界区 + 引用计数管理线程生命周期，中途关窗或退出程序均安全。
- **不自动下载、不擅自改文件**：发现新版本时弹窗显示当前版本与最新版本，确认后调用默认浏览器跳转到 `https://github.com/HaiSeaman/voidImageViewer-i18n`。

## 四、交互与排版优化

- 筛选条默认快捷键由 `Alt+F` 改为 **`Ctrl+F`**，消除与英文菜单 `&File` 的冲突；筛选条弹出位置自动避开顶部自绘标题栏。
- 精简无边框右键一级菜单中的重复项（低频功能保留在对应子菜单内）；按住 `Shift + 右键` 始终呼出右键菜单。
- 修正多个对话框在高 DPI / 多语言下的裁剪与对齐：扩宽设置页/关联分组框、自定义速率、编辑快捷键、筛选条、收藏夹与图片信息窗口；收藏夹支持缩放与横向滚动条；图片信息窗口改用 `MapDialogRect` 按对话框单位换算像素；移除关于窗口多余的取消按钮；为编辑快捷键框禁用输入法，避免中文输入法干扰按键录制。
- 清单文件补充 Windows 7 / 8 / 8.1 / 10 / 11 `<supportedOS>` 兼容声明；修正多显示器下的初始居中与最大化工作区计算。

## 五、深度 Bug 修复与稳定性加固

- **HEIC/HEIF 方向修复（关键修复）**：禁用 `libheif` 解码自动旋转（`ignore_transformations = 1`），改由程序统一按 EXIF 旋转，避免双重旋转；同时修复 `heif_get_orientation()` 中 EXIF 偏移缺少 `+ 4`（未跳过 4 字节大端偏移头）导致所有 HEIC 照片方向标签读为 `0` 的缺陷；补充 `__imp__aligned_malloc` 溢出/对齐校验与行步长边界检查。
- **动画与渲染修复**：修复动画 WebP 缩放移位与预加载越界/泄漏；修复 GDI 位图仍被 DC 选中时执行旋转/释放的隐患；修复多页 TIFF/ICO 帧维度 `DimensionIDs[0]` 丢失与 `frame_delay` 空指针；修复 `_viv_get_mipmap` 缺返回值警告（`C4715`）及缩放拼接 `_viv_StretchBltStitch` 非零起点偏移与超大图瓦片限制；修复取色越界/`CLR_INVALID`、`_viv_transition_get_alpha` 改用 XP 兼容的 64 位单调时钟 `os_get_tick_ms()`；切换窗口大小时中止过期的淡出快照。
- **文件、线程与系统交互修复**：修复 `_viv_reply_add` 双重释放、`CreateThread` 失败泄漏、关闭时等待加载线程退出、`_viv_com_ok`/`_viv_gdiplus_ok` 成对反初始化、`Interlocked*` 原子动画定时器事件；修复重命名/移动文件后同步播放列表/最近/收藏/标题与失败保留当前图；跳过 `.`/`..` 与重解析点（防死循环）；修复快捷键编辑误删/取消、剪贴板 `GlobalLock`/`SetClipboardData` 失败泄漏；修复 `viv_menu_name_to_ini_name` 改用固定 ASCII 键名（避免非 ASCII 菜单撞车）；修复单实例关闭进程、提权失败回滚 `config_appdata`、卸载关联归属校验与 `SHChangeNotify` 刷新。
- **基础库与元数据修复**：`os.c` 补齐镜头/EXIF 版本/GPS 全套属性 GUID、`ReleaseDC` 句柄配对、`os_browse_for_folder` 与日期长度保护；`string.c` 修复负数 `%f` 舍入、4 字节 UTF-8 代理对、NULL `%s`/`%S` 防护、`INT64_MIN` 格式化；`wic.c` 补齐无 Alpha 格式列表；`webp.c`、`ini.c`、`mem.c`、`debug.c`、`config.c` 边界与错误处理加固；`viv.h` 消除 `C4005` 宏重定义警告。
- **安装脚本加固**：`installer.nsi` 剥离 `UninstallString` 引号后再取目录、版权年份更新为 `2025-2026`、卸载临时副本改用每次随机独立的 `$PLUGINSDIR` 路径；`InstallOptions2*.ini` 分组框底部增加 4 DLU 留白。
- **单元测试真实化**：新增纯逻辑头文件 `src/filter_logic.h` 与 `src/update_check.h`；`test_filter_logic.c` 直接测产品逻辑（移除 `if (0)` 假测试）；新增 `test_update_check.c`（26 项断言）；`test_config_paths.c` 补充缺失/空 INI 与 `string.c` 回归断言。

## 六、发布文件（仅 2 个 x64 文件）

- 便携版 x64：`voidImageViewer.exe`
- 安装版 x64（自动匹配中/英文向导）：`voidImageViewer-Setup.exe`

## 七、升级说明与已知限制

- 可直接替换旧版 `voidImageViewer.exe` 或运行 `voidImageViewer-Setup.exe` 覆盖安装；配置 `voidImageViewer.ini` 向后兼容。
- 若旧配置曾手动指定 `language=0/1`，在「查看 → 语言」中点选一次「跟随系统」即可恢复自动匹配系统语言。
- 顶部无边框标题条保持纯透明原样（不添加暗色渐变遮罩）。
- GitHub 未登录 API 对同一 IP 限制每小时 60 次；若国内网络无系统代理，检查更新会在 8–10 秒超时后给出错误代码提示。
- 本次未做自动化 GUI 点击测试，界面排版与竖拍 HEIC（`orient=6/8`）实拍效果建议用户打开实测。
