# Environment setup

当前工作候选为 `0.2.4-dev8-freezefix2`。`-Target all -RunTests` 运行五个离线测试程序及 GUI 本地冲突检查。设置 `FLAB_IMAGE` 可在本地 1.12 映像上核对冻结材质、骨骼上传及模型时间步的原生布局。验证范围见[冷冻调查](docs/FROZEN_INFANTRY_INVESTIGATION.md)。

在仓库根目录运行 `powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\build.ps1 -Target all -RunTests`。安装 Visual Studio 2022 或 Build Tools 的 Desktop development with C++（MSVC x86 和 Windows SDK），Python 3（建议 3.12）放到 PATH 或设置 `FLAB_PYTHON`。构建入口通过 vswhere / VsDevCmd 发现安装位置，不要求特定驱动器或固定 SDK 小版本。可用环境变量 `FLAB_VSWHERE` / `FLAB_VSDEVCMD` 指定发现程序或开发环境脚本。

### 重新构建与交接

从仓库根目录打开 Windows PowerShell，普通构建仅使用 Python 标准库。第一次构建时可以不设任何 `FLAB_*` 变量。五个测试程序、GUI 冲突检查、导出表和依赖检查都应通过。未配置游戏时出现 `Signature scan NOT RUN` 符合预期。成功后可运行 `.\build\Ra3FpsTest.exe`，需要实测时在界面中选择自己的游戏目录。

维护者可在提交前运行以下命令。第一条检查可移动目录、路径及环境配置，第二条扫描源码，最后一条重新生成并校验源码包、便携包和 SHA-256 清单。若只设置了 `FLAB_PYTHON`，请用 `& $env:FLAB_PYTHON` 代替 `python`。

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\test-portability.ps1
python -B .\tools\re\check_portable_source.py
python -B .\tools\re\test_local_config.py
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\package-release.ps1 -Rebuild
```

GUI 入口在 `tools/gui/ra3fps_gui.cpp`，DLL 主入口在 `src/framelab.cpp`。修改显示逻辑时同步检查 `tests/test_visual_timing.cpp` 所包含的测试片段。新增源码类型时检查 `tools/package-release.ps1` 的收集范围。设备、账号和本地安装参数仅在开发者自己的进程环境中设置。分享现场报告前请移除个人路径。

### 输出与可选输入

默认输出为仓库 `build`；`FLAB_BUILD_DIR` 可改输出位置。GUI 资源从本次输出中的 DLL 生成，避免嵌入其他目录的旧版本。Git Bash / MSYS 的 `tools/re/build_msvc.sh` 委托 PowerShell 构建入口；实际编译仍使用 Windows MSVC，不支持用 MinGW 替代裸函数钩子。

构建和自检不需要游戏。设置 `FLAB_IMAGE` 时，构建还只读扫描自己持有的受支持 1.12 镜像，并检查原 GPU 几何表 / writer 布局、施工时戳与轨道初始化；不执行游戏。未提供镜像时明确跳过，不计为通过。独立检查为 `python -B tools/re/check_visual_contract.py "<自己的 .game 路径>"`；可加 `--glow-asset "<自己解出的 SovietPowerGlow.asset 路径>"` 检查零售资源几何类型，项目不提供或重分发该资源。GUI 普通运行不需要这些开发输入。

开发探针用 `-GameRoot` / `FLAB_GAME_ROOT`，`-Image` / `FLAB_IMAGE`，`-SkuDef` / `FLAB_SKUDEF`，`-ReplayDir` / `FLAB_REPLAY_DIR` 配置游戏。SkuDef 自动发现只接受唯一匹配，存在多个时显式指定。回放必须传 `-Replay`，不会挑选最大文件或作者以前的回放。附加型探针必须传目标 PID。

可选逆向分析工具读取 `FLAB_IDA_DUMP` 指定的本地 IDA 文本输出，缓存放在当前构建目录；没有导出时相关符号工具明确报告缺少输入。视频 / 图像分析脚本需要自行安装其实际用到的 Pillow、NumPy、OpenCV 等 Python 库，使用前查看 import 与命令行帮助；它们不属于基础构建依赖。

DLL 默认在其所在目录的 `logs` 写日志；`RA3FL_LOG` 可覆盖完整路径，父目录需要事先创建。内嵌载荷及补丁日志默认位于系统临时目录下的 `Ra3FrameLab`，由 `FLAB_RUNTIME_DIR` 覆盖。交互 GUI 的文本日志及合并问题报告默认位于 Windows 返回的当前桌面下 `Ra3FrameLab-日志`，支持重定向桌面和中文目录；`FLAB_REPORT_DIR` 可指定完整可写目录。无法使用桌面时会记录错误并回退运行目录的 `reports`。手动导出、游戏测量结束及关闭 GUI 时自动汇总，成功后通过 Shell API 打开文件夹。命令行检查保持运行目录日志、不弹出窗口。

请阅读 [README](README.md) 中的运行方式和风险，以及 [技术报告](docs/TECHNICAL.md) 中的版本指纹和验收边界。当前源码及相应程序的再分发须遵守 [GNU GPL v3](LICENSE)。[非商业使用倡议](NON_COMMERCIAL_REQUEST.md)表达开发者意愿，不是附加许可限制。
