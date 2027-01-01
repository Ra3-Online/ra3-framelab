# Ra3 FrameLab / FpsTest

**当前源码候选为 `0.2.4-dev8-freezefix2`（维和步兵冷冻候选 2），红警3online团队研发。** 本版修正霰弹枪模式的盾牌可见性读取，并在冻结材质绘制时处理隐藏盾牌。原版两档网格的身体和冰壳绘制均已通过离线顶点验证，实机画面待复测。依据和结果见[冷冻模型调查](docs/FROZEN_INFANTRY_INVESTIGATION.md)。

此前的预发行版本为 [highfps5](https://github.com/Ra3-Online/ra3-framelab/releases/tag/v0.2.4-dev5-highfps5)。它基于 visual6 增加 120–240 高帧调度、单位 / 炮塔显示、右键卷屏归一，并补上骨骼附着、结构显示及 mode-0 建造进度读取。此前用户对 165 档的总体认可不覆盖本次新发现的冷冻场景。

> highfps5 的总体手测认可**不等于全兵种、240 实际呈现率或高帧跨帧联机已经验收**。其 `VISUALOBJ` 字段 / 容量问题仍保留，不能作为可靠的对象级结论。新的 `FREEZE` 记录使用另行核对的字段，并列明记录缺口；CPU 状态记录仍不能代替 GPU 画面。此前范围见 [动画与位移复核报告](docs/HIGH_FPS_AUDIT.md)，实现演进见 [高帧研究报告](docs/HIGH_FPS_RESEARCH.md)。

红警 3（Red Alert 3）1.12 的实验性客户端帧率工具。图形界面提供 **30 / 60 / 90 / 120 / 165 / 180 / 240 FPS**；此候选默认 165，并预选额外特效以复现冷冻测试场景，均可手动修改。30 / 60 / 90 保留原调度；120 以上是新的实验路径。DLL 通过运行时内存补丁工作，包含动画时钟、车身悬挂及诊断工具。

手动复测时打开本候选的 `Ra3FpsTest.exe`，核对标题“维和步兵冷冻候选 2”。用 165 FPS、勾选额外特效，将一名霰弹枪模式和一名持盾模式的维和步兵一起冻住，对照两人的装备，再观察解冻后的切换。画面异常时点击“保存现场／问题日志”，GUI 会把 `report-*.txt` 写入桌面的 `Ra3FrameLab-日志` 并打开文件夹。报告中的 `FREEZESHIELD` 记录实际绘制次数。

目标帧率可根据显示器刷新率和实际负载选择。GUI 的“显示更新 /s”是引擎计数，不是实际 D3D Present。不同帧率联机需要重新配对自然 CRC 及状态记录；不能继承旧 DLL 的有限通过结果。

## 首次开发

从本仓库签出源码或解压源码 ZIP。在 Windows 上安装 C++ 生成工具和 Python 后，按[构建与自检](#从源码构建)运行一次即可。无需其他项目、预编译 DLL、游戏资源或维护者的配置。要测试当前候选，请使用本次生成的 `build/Ra3FpsTest.exe`。下方历史下载对应旧版。

## 下载与运行

下载 [highfps5 预发行](https://github.com/Ra3-Online/ra3-framelab/releases/tag/v0.2.4-dev5-highfps5) 中的 `Ra3FrameLab-0.2.4-dev5-highfps5-windows-x86.zip`，完整解压后手动运行 `Ra3FpsTest.exe`。也提供独立的 `Ra3FpsTest.exe`；它已内嵌 DLL，无需手动复制 DLL。完整说明、GPL v3、致谢与对应源码 ZIP 在同一发行页，校验值见 `SHA256SUMS.txt`。GUI 标题、底部及文件属性均含“红警3online团队研发”。

可按下方步骤自行构建，建议使用独立构建目录保留已有产物。默认动画标尺探针继续关闭。施工显示保留逻辑时间加插值、初始姿态和围墙首显保护；光团保留五顶点 / 200 字节原 writer 范围及限定模板核验。60 / 90 的可见寿命不变，120 以上按显示步长缩小交接余量；八小时量级的浮点精度反例仍保留，详情见高帧报告。

历史公开包：[0.2.2-dev1-gui-fix2 研究预发行](https://github.com/Ra3-Online/ra3-framelab/releases/tag/v0.2.2-dev1-gui-fix2) 最高 90，保留其原有工件。普通用户无需安装 Python、Visual Studio，也无需手工复制 DLL 到游戏目录。各发行的运行范围和记录分别解释。

2026-10-08 修正了旧 GUI 启动时报“并行配置不正确”的错误：内嵌启动清单的 XML 注释包含非法的连续减号。旧 `v0.2.2-dev1` Windows 包也存在此问题，请使用上述修复包。构建现已校验清单 XML，并在 Windows 上解析最终 EXE 的激活上下文；打包已有产物时也执行检查。此次修复包保留原研究预发行 DLL 的完整字节（SHA-256 `9b500e2fa1e4e808cd646cb4ed62172305bea57a33022353bbe9e60a60e01d46`），联机研究结果的覆盖范围不变。

此前公开基线保留在 [v0.2.1](https://github.com/Ra3-Online/ra3-framelab/releases/tag/v0.2.1)，其默认模拟门配置与新版不同。两个发行的工件和验收结论分别记录。每个发行提供对应源码ZIP、技术报告、许可和SHA-256校验清单。

1. 选择合法安装的红警 3 游戏目录；工具按目录识别主程序及 SkuDef。
2. 新高帧候选先选 120 FPS，再逐步验证 165 / 180 / 240；保留 30 / 60 / 90 对照。额外特效修复属于实验功能。
3. 由工具启动游戏并查看状态、日志。目标帧率需要显卡、显示器及游戏场景实际支持；垂直同步也会限制实际呈现率。
4. 测试结束退出游戏。切换补丁版本或恢复原版时，退出游戏后重新启动；游戏运行期间关闭或卸载补丁曾出现冻结，不能当作可靠的恢复流程。

使用外部 MOD、启动器、已加载的帧率补丁或不同主程序构建时，特征校验可能拒绝安装。请保留日志中的失败原因，不要绕过校验。发行包不包含游戏主程序、游戏数据或回放。

2026-10-08 视频确认光团熄灭、建筑完整模型闪现及选择停顿；visual1 手测确认选择卡顿消失，但建造动画步进、光团仍闪。2026-10-09 的 visual2 对照确认完整墙墩闪现和光团短促增亮；visual3 手测仍失败。visual4 修正了已证实的五顶点过滤错误，最新手测确认苏联电厂、矿场光团正常，但围墙闪现仍在。visual5 的苏联围墙施工已获用户确认；帝国画面及新 DLL 的完整对局联机仍待验收。连续帧、同局日志、上游对照及证据限制见 [光效与建造显示调查](docs/EFFECTS_INVESTIGATION.md)。

较早一次运行确实因另一自动加载器把基准改为 120 而拒装。源码已增加启动前冲突检查及 `Ra3FpsTest.exe --check-conflicts "<游戏目录>"` 只读命令；识别引用 `CnCFpsUnlocker.dll` 的已知代理组合，不会自动删除游戏目录文件。返回 22 也可能是基准已被其他补丁改写；仅把另一工具的 fps 改为 30 仍会留下代码补丁。启动防护不构成画面问题已修复的声明。

## 支持范围与已知问题

支持基线为 2009 构建的 32 位 RA3 1.12。已检查镜像为 9,306,120 字节，SHA-256：

```text
e212791928aca4fc3898c6af28f9081ffa28fc3758b009b44479037429f3b1fc
```

这是离线验证镜像的标识；运行时仍按 PE、特征码、预期操作数及数值进行检查，并非对所有标称 1.12 的版本作兼容保证。

- highfps5 补显示读点后，2026-10-28 用户反馈总体手测没有明显问题；对应日志为 165 档，调度 `fault=0`、退出还原 `81/81`。反馈未逐项列出全部兵种、形态、开火、远景 LOD，也未测试高帧联机；旧 DLL 的 13 组矩阵及 visual6 长局不覆盖新候选。
- 本次手测的 `VISUALOBJ` 出现零模板标识、不合理轨道字段及大量表溢出，布局与采样范围仍需复核。不能据此认定具体单位动画流畅或联机同步；详见复核报告。发布保留用户已测 DLL，没有把诊断问题悄悄改入同一工件。
- 历史实机反馈包括60/90 FPS基础运行、动画和车身节拍修复。公开v0.2.1的便携化整理当时以重建和离线检查验收；旧研究候选的13组实机记录另列。
- 历史候选存在实际不同步：交换房主双端曾在3375逻辑帧分叉，NewMap三开在3150帧分叉，旧无限岛三开在7065帧出现90端与30/60端CRC差异，首个捕获字节差缩小到同一单位的武器子快照。原失败和原因覆盖限制保留；不能以新版有限匹配宣布历史原因全部排除。敌方单位偶尔不可见的旧反馈也未完成专门验收。
- 旧无限岛全观战矩阵实际完成13组、READY后合计95.023分钟，双开覆盖30/60、30/90、60/90及房主交换，并完成30/60/90三开长窗；共同完整自然CRC及所采raw未见差异、没有新的原生不同步。11组取得闭合有限记录；第4组C末scope缺失、第6组B的214.5969ms torn读取缺口均保留UNKNOWN。60档房主另有独立900秒三开，不能覆盖原缺口。此前889.593496秒10秒TTL失败未改判，R12独立核心采集在那轮测试中未再触发该TTL。所有客户端为原生观战、两个凶残AI、50000开局资金；逐帧完整状态、跨机器、无诊断DLL和实际Present仍未验收。
- visual1 选择卡顿修正得到用户确认，visual2 / visual3 视觉手测均失败。visual4 的 90 帧苏联电厂、矿场光团手测正常，visual5 的苏联围墙施工手测正常；其他阵营围墙、帝国光效、60 帧及新 DLL / 特效包联机仍需分别验收。
- visual6 的 Pool Party 90 / 30 长局从启动到退出约60分钟，READY后3496.319秒。883个共同自然CRC完整键覆盖45–39735逻辑帧，无已记录值或标量差异；最终90端以0xC0000005退出，不能记为正常完整胜负或普遍安全。用户接受此观察时长并取消后续两组测试。窗口截图未取得，查询时三个光团profile均零命中，因此该局没有证明帝国光效处理实际执行或画面正常。
- 旧 60 / 90 调度在实际显示更新不足时仍可能变慢；120 以上按墙钟安排原生逻辑批次，但实际更新低于约 30 次/秒仍受吞吐限制，部分既有视觉时钟也会随实际 / 目标显示帧率偏慢。新路径的回放快进等特殊速度尚未适配验收。
- 公开 `v0.2.1` 的 `SIMPIN`、`SIMGATE` 默认关闭。`0.2.2-dev1` 在规范零售 30 / 逻辑 15 基线的 60 / 90 目标下，三处边界门不依赖请求掩码而自动必需；修改共享派生 FPS 时，三处逻辑高度读者也必须保持原版时间尺度。30 FPS 和 measure 模式不新增边界门。安装状态反映实际成功提交的补丁，不能作为联机安全证书。

新机制、最新上游源码对照和验收边界见 [高帧研究报告](docs/HIGH_FPS_RESEARCH.md)；旧机制与历史实测见 [基线技术报告](docs/TECHNICAL.md)。

## 从源码构建

需要 Windows、PowerShell 5.1 或更新、Visual Studio 2022 / Build Tools 的 **Desktop development with C++** 组件（MSVC x86 与 Windows SDK），以及可从 PATH 调用的 Python 3（建议 3.12，也可用 `FLAB_PYTHON` 指定）。普通构建与离线自检不需要游戏。

在仓库根目录执行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\build.ps1 -Target all -RunTests
# 测试通过后，按需启动图形界面
.\build\Ra3FpsTest.exe
```

脚本自动发现 VS / SDK，以 x86 MSVC 构建。默认输出到仓库 `build`，包含 DLL、CLI、GUI 和五个测试程序。目录可以含中文和空格；CLI 和日志路径使用 Unicode 文件接口。依赖检查确保产物无需作者电脑上的环境或 VC 运行库安装路径。

`-Target gui-only` 可围绕指定构建目录已有的 DLL 仅重建 GUI，避免改变已验证 DLL 的完整字节；此模式的 `-RunTests` 执行 13 项 GUI 冲突检查。正常 `all -RunTests` 执行五个离线测试程序（含 GUI 日志测试）。构建检查仍核对 GUI 内嵌载荷与构建目录的 DLL 一致。

可选环境变量：

| 变量 | 用途 |
| --- | --- |
| `FLAB_BUILD_DIR` | 自定义构建输出目录，默认仓库 `build`；探针使用同一设置 |
| `FLAB_PYTHON` | Python 可执行文件；构建入口从 PATH 查找 python / python3，部分探针也支持 py |
| `FLAB_IMAGE` | 自己持有的 RA3 1.12 主程序，用于可选离线特征扫描及真实二进制视觉布局检查 |
| `FLAB_GAME_ROOT` | 开发探针所需的游戏安装目录 |
| `FLAB_SKUDEF` | 启动配置文件；默认发现唯一的 `*_1.12.SkuDef` |
| `FLAB_REPLAY_DIR` | 回放目录；默认当前用户 Documents 下的 RA3 Replays |
| `FLAB_IDA_DUMP` | 可选逆向分析工具所需的 IDA 文本导出 |
| `RA3FL_LOG` | DLL 日志文件完整路径；父目录应已存在且可写 |
| `FLAB_RUNTIME_DIR` | 内嵌 DLL、补丁日志及命令行日志的可写运行目录；默认系统临时目录下 Ra3FrameLab |
| `FLAB_REPORT_DIR` | GUI 日志及合并报告的完整输出目录；默认系统桌面上的 Ra3FrameLab-日志；桌面不可写时明确提示并回退临时 reports |
| `RA3FL_GROUPS` | GUI 专家调试组掩码；普通用户无需设置 |

自定义 VS 安装或工具链覆盖参数见 [SETUP.md](SETUP.md) 和 `Get-Help .\tools\build.ps1 -Full`。输入路径属于使用者配置，仓库不预置作者的游戏目录、账号、Python、IDE、回放名称或符号导出位置。

## 离线检查与开发探针

```powershell
.\build\test_schedule.exe
.\build\test_visual_timing.exe
.\build\test_gui_report.exe
.\build\test_loader.exe .\build\Ra3FrameLab.dll
.\build\test_sim_contract.exe
python .\tools\re\check_exports.py .\build\Ra3FrameLab.dll .\src\framelab.def
python .\tools\re\check_deps.py .\build\Ra3FpsTest.exe .\build\Ra3FrameLab.dll
# 仅在设置 FLAB_IMAGE 或提供自己的主程序时进行特征扫描：
python .\tools\re\dryscan.py .\src\framelab.cpp "$env:FLAB_IMAGE"
```

启动型探针需要明确的游戏目录和 `-Replay`，附加型探针需要明确 PID。它们会运行或操作游戏，执行前阅读脚本参数；离线检查不会启动游戏。脚本为测试回放生成唯一副本，保留输入回放。不会自动选取私人回放或假定安装语言。

`test_sim_contract` 使用自己声明的专用 PE 数据区作为模拟指令页。固定地址来自受检游戏指令的相对位移合同；使用前核验该页完整位于测试数组内且属于当前测试映像，条件不满足就拒绝运行。它不附加游戏、不覆盖未知内存，也不执行游戏函数。

CLI 必须与 `Ra3FrameLab.dll` 放在同一目录。自动化时显式提供 PID，例如 `flctl.exe status 0 <PID>`、`flctl.exe dryrun 90 <PID>`、`flctl.exe simstatus 0 <PID>`。查询命令的进程退出码就是返回值：正常 `status` 可为 30 / 60 / 90，`simstatus` 可为补丁位组合 15；不能一律把非零退出码当作查询失败。成功 `enable` 返回 0，高帧率安装后另打印 `SIMSTATUS`。原始 `disable` / `unload` 命令保留给研究，已知冻结风险见运行说明。

生成当前研究分支的候选包：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\package-release.ps1 -Rebuild
```

默认包名取自源码中的 `FL_VERSION`，当前为 `0.2.4-dev8-freezefix2`，CI 增加提交短 SHA，与历史工件分别标识。打包检查源码、GUI 与 DLL 的实际版本一致，提取 GUI 的实际 RCDATA/101 资源并核验完整 DLL 字节及 SHA，拒绝同版本异载荷；另核验内嵌启动清单与 Windows 激活上下文，并运行五项离线测试。本研究树拒绝冒用公开 `0.2.1` 标签或未经源码版本更新的正式版本号；候选标识不代表已通过联机验收。

输出便携二进制 ZIP、对应源码 ZIP 和 SHA-256 清单。内容包括本许可、版权说明、README、技术报告与当前跨帧率研究记录；不包含作者的本地归档、日志、游戏或回放。CI 在 Windows 上重建和运行离线检查，游戏镜像扫描需由拥有游戏的开发者本地完成。

## 仓库结构

| 路径 | 内容 |
| --- | --- |
| `src/` | DLL、六阶段调度、车身及实验模拟门控 |
| `tests/` | 纯数学调度、非游戏进程加载、自有内存的边界门安装及故障还原合同测试 |
| `tools/gui/` | FpsTest 图形界面及嵌入资源 |
| `tools/flctl.cpp` | CLI 注入、控制与诊断 |
| `tools/*.ps1` | 构建、打包、按配置执行的开发探针 |
| `tools/re/` | 离线 PE、特征、符号与日志分析工具 |
| `docs/TECHNICAL.md` | 技术报告、240 FPS 对照、验证限制 |
| `docs/HIGH_FPS_RESEARCH.md` | 高帧调度、右键卷屏、炮塔与单位插值研究历史 |
| `docs/HIGH_FPS_AUDIT.md` | highfps5 的 MCV / 整体位移复核、三处显示读点、诊断字段及待验证项 |
| `docs/FROZEN_INFANTRY_INVESTIGATION.md` | 冷冻姿态、骨骼可见性、复测步骤与验证范围 |

## 许可与贡献

自 2026-10-15 起，当前 `main` 的项目自有源码、文档及相应程序采用 **[GNU General Public License version 3（GPL v3）](LICENSE)**，版本选择为 **`GPL-3.0-only`**。根目录 `LICENSE` 是未经修改的 GNU 官方 GPL v3 全文；第三方单独标注的材料继续适用各自许可。

**非商业使用倡议：开发者希望本项目仅用于个人学习、非商业研究和免费分享，反对将其用于商业销售、收费整合或营利服务。** 这是开发者的使用倡议，**不是 GPL v3 的附加许可限制，不剥夺 GPL v3 已授予的商业使用、修改或再分发权利**。正式授权以 `LICENSE` 为准；完整中英文倡议见 [NON_COMMERCIAL_REQUEST.md](NON_COMMERCIAL_REQUEST.md)。

分发源码或二进制时须遵守 GPL v3，包括其适用的源码提供义务，并保留适用版权、许可及修改说明。提交贡献即表示你有权提供该贡献，并同意按本项目 GPL v3 许可分发。EA 游戏内容及名称的权利不由本项目授予，详情见 [NOTICE.md](NOTICE.md)。

此次调整适用于当前源码及随后按此许可制作的包；历史标签和已发布包保留各自原有的许可文件与记录，不重写旧发行物。

特别感谢 [TheeHorse](https://github.com/TheeHorse) 开发并开源 [CnC-FPS-Unlocker / SAGE-Unlocked](https://github.com/TheeHorse/SAGE-Unlocked)，其公开源码、技术研究与问题分析为本项目的高帧率调度、显示插值和特效修复提供了重要参考与启发。完整致谢与许可说明见 [NOTICE.md](NOTICE.md)。
