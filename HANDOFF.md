# 交接文档：RE6 Fps Unlock v1.2 → GitHub 发布

> 本文件面向接手发布的另一个会话。**本文件所在目录就是已经清洗过的公开仓库暂存目录**；只需要查看/上传本目录，不要回查或上传旧的私有工作区、旧发行 zip 或用户本机游戏目录。文中只使用占位符，不含真实用户名、机器名、Steam 账号、邮箱、Token 或本机绝对路径。

## 1. 当前进度（已完成并发布）

- 项目：`RE6 Fps Unlock` —— 生化危机 6 Steam 版（32 位 `BH6.exe` v1.1.0.0）的 `VARIABLE` 帧率上限补丁，当前版本 **v1.2**。
- 本地实装、自动验收、配置测试均已完成。**已于 2026-12-20（+08）发布到 GitHub：** <https://github.com/680098793/RE6-Fps-Unlock>；Release `v1.2`：<https://github.com/680098793/RE6-Fps-Unlock/releases/tag/v1.2>。
- 公开内容已整理到本目录：源码、GPL-3.0 许可证、默认 INI、经哈希验证的 `dist/dinput8.dll`、已去除本机路径的安装/卸载脚本、公开的中英文 README、本交接文档、`.gitignore`。
- 接手会话不需要运行游戏或重新编译；直接按第 4 节发布即可。若用户要求改代码/版本号，再另做构建与验证。

## 2. 可公开的项目事实

| 项目 | 内容 |
|---|---|
| 适用游戏 | Resident Evil 6，Steam AppID `221040` |
| 适用主程序 | `BH6.exe` v1.1.0.0，32 位，SHA-256 `B8BCEAF09272D5F30B89940737763AFA6DFB78647C81165AF1AA8A10D0AFEB35` |
| 当前版本 | v1.2（可配置上限） |
| 默认上限 | `FPSLimit=500`，配置范围 `30..1000`，`0` = 1000 FPS “无限制”哨兵；非法/缺失值安全回退 500 |
| 实现形式 | 游戏目录 `dinput8.dll` 代理，进程内补丁；不改 `BH6.exe`、DXVK、Special K/SKIF、存档或游戏自身 `config.ini` |
| 源码许可 | GPL-3.0；定位思路参考 ThirteenAG/WidescreenFixesPack 的 RE6 Fusion Fix `FrameRate.ixx`（GPL-3.0），本项目是独立 C 实现、非 Fusion Fix 构建产物 |
| 发行 DLL | `dist/dinput8.dll`，19,861 字节，SHA-256 `190EC759C1D8B9EF990D09A94637327FED4C86D6D860FA9708441B7D90C1897B` |
| 默认配置 | `dist/RE6FpsUnlock.ini`，SHA-256 `CF5D7737172B78A4FF4E0BC822E4A712F7DA80404142E4353528EFC7D7834C00` |

**必须在使用说明中醒目标明（已写入中英文 README 与 Release notes）：** 解锁帧数后，帧数过高会使载具和敌方飞机的速度变快；高帧率并不只是画面更流畅。发现异常加速时应降低 `FPSLimit` 后完全重启游戏，或改用原版 30/60 FPS。英文说明使用 “very high FPS can make vehicles and enemy aircraft move faster” 的表述并放在顶部警告区。

**代码引用出处（已写入中英文 README、源码文件头和本交接）：** 可调上限方案与补丁点位置基于 ThirteenAG/WidescreenFixesPack 的 Resident Evil 6 Fusion Fix `source/ResidentEvil6.FusionFix/FrameRate.ixx`（GPL-3.0），本次核对的上游提交为 `f398c4d75aa2674bf0c3348ec92eecc96305a742`；本项目是独立 C 实现，不是 Fusion Fix 构建产物，与上游作者无隶属关系。

已验证摘要（可写进 Release notes）：

- 原版无 Mod、`VARIABLE`：引擎上限 120，DXVK HUD 实测约 118.3–119.9 FPS。
- v1.2 默认配置 500：已安装 DLL 由 Steam 正常启动自动加载，日志 `CONFIG: FPSLimit=500 -> VARIABLE cap applied` / `PATCH OK: VARIABLE cap = 500 FPS`；运行时 `[main+0x44]=500.0`、`g_fpsCap=500.0`、getter `120`。默认 500 档的实际 HUD 实测 `499.9 FPS`（在 v1.1 同逻辑构建上测得，v1.2 默认保持同一上限）。
- 版本 v1.1 历史实测：30 / 60 / 原 VARIABLE(1000) 档约 29.9 / 59.9 / 999.x FPS，菜单往返切档稳定。v1.2 没有改动补丁逻辑，只增加启动时 INI 读取。
- v1.2 配置测试：`500 / 300 / 240 / 0` → 引擎上限 `500 / 300 / 240 / 1000`，getter 均为 `120`；`29 / 1001 / abc / -60 / 缺键 / 缺文件` → 回退 `500` 并在日志写明原因。
- 上限配置为 300 时，用原 setter 回归 `60 → 30 → 120`：引擎上限 `60 → 30 → 300`，getter `60 → 30 → 120`，进程正常。
- 已安装版本改游戏目录 INI：`500 → 300 → 500`，每次完整重启后上限随之变化，游戏响应正常；游戏自身 `config.ini` 始终保持 `FrameRate=VARIABLE`。
- 未验证：其他配置值的逐档 HUD 录屏、长时间战斗/过场在高帧率下的稳定性、其他游戏版本/渲染栈。不要把这些写成已验证。

## 3. 公开目录内容（只提交这些）

```text
.
├─ README.md                  英文说明（已脱敏）
├─ README.zh-CN.md            中文说明（完整译文）
├─ HANDOFF.md                 本文件（已脱敏，可公开）
├─ LICENSE                    GPL-3.0 全文
├─ .gitignore
├─ dist/
│  ├─ dinput8.dll             已验证的 v1.2 二进制
│  └─ RE6FpsUnlock.ini        默认 FPSLimit=500
├─ scripts/
│  ├─ install.ps1             -GameDir 必填，无硬编码本机路径
│  └─ uninstall.ps1           -GameDir 必填，保留用户改过的 INI
└─ src/
   ├─ re6_fps_unlock.c        单文件无 CRT 的 C 源码（含 INI 读取/解析/日志）
   ├─ kernel32_32.def         32 位 kernel32 导入清单（含 ReadFile@20）
   └─ build.ps1               WinLibs gcc -m32 + dlltool 重建脚本
```

关键校验：

- `dist/dinput8.dll` 必须保持 SHA-256 `190EC759…D90C1897B`，与本地实装并验证的文件是同一个。不要用 `src/build.ps1` 重新生成后覆盖它——重建可能因链接时间戳得到不同哈希，应作为未验证候选另行处理。
- 不要提交 `src/built/`、`src/kernel32_32.a`、`*.log`、测试 INI 覆盖、运行时产物；`.gitignore` 已覆盖。
- 公开安装/卸载脚本使用 `[Parameter(Mandatory=$true)][string]$GameDir`，不含任何具体磁盘路径；README 示例里的 `X:\SteamLibrary\...` 是占位符。
- 中英文 README 必须同步维护：顶部均有语言切换与高帧率速度副作用警告；引用出处须保留上游项目、源文件、GPL-3.0 许可和“独立实现、非 Fusion Fix 构建、无隶属关系”的说明。

## 4. 推荐上传步骤（另一个会话执行）

### 4.1 先向用户确认或推断仓库参数

- 需要：GitHub 登录账号/组织（owner）、仓库名、public/private。建议仓库名 `RE6-Fps-Unlock`，描述 “Configurable frame-rate cap for Resident Evil 6 (Steam) v1.2”，公开可见，但以用户指令为准。
- 如果无法确定 owner 或认证身份，先问用户；不要猜测或写入任何个人邮箱。

### 4.2 检查认证，不打印敏感凭据

- 若环境有 `gh`，先运行 `gh auth status` 判断是否已登录；若没有 `gh`，检查现有 git 凭据管理器/SSH 是否可用。只报告“已登录/未登录”，**不要把 token、邮箱、cookie 输出到回复或文件**。未登录时停下来请用户登录，不要索要明文 token。
- 建议仅在临时/已授权环境操作。不要在命令行中粘贴 GitHub PAT 或 OAuth token，也不要写进 remote URL。

### 4.3 在本目录初始化全新 Git 仓库

```powershell
# 当前目录必须是本 HANDOFF.md 所在目录
git init -b main
git add .
git status --short
git ls-files
git diff --cached --check
```

- 确认 `git ls-files` 只包含第 3 节列出的文件。若出现任何 `.log/.dmp/.ini.bak/backups/evidence/` 或未知文件，停止并移除后再提交。
- **不要复制或初始化自任何旧私有仓库的 `.git`**；必须是全新历史、全新作者身份。
- Git 提交身份使用公开安全值（如果 `gh` 已登录，可只读取当前 login/id 生成 GitHub noreply 地址，写入**本仓库局部** `git config user.name` / `git config user.email`，不要 `--global`；不要使用私人邮箱）。文档与提交中不要出现真实设备名、用户名、Steam ID。

```powershell
git commit -m "Release RE6 Fps Unlock v1.2"
```

### 4.4 隐私/敏感信息终检（push 前必须通过）

只扫描已暂存/已跟踪文件，不要把命中值原样贴到公开 issue 或回复里。需要关注：

- 个人路径：Windows 用户目录（`%USERPROFILE%` 下的真实展开路径）、Linux 家目录、带具体盘符的 Steam 库路径等本机路径。
- 身份/账号：真实用户名、机器名、邮箱、SteamID64、`STEAM_0:`、好友列表、Steam 账号别名/头像/余额截图。
- 凭据：GitHub 经典 PAT / Fine-grained PAT / OAuth token 的前缀或完整值、密码、cookie、私钥、`.env`、浏览器/Steam 配置。
- 设备/网络：具体显卡/外设名称、私有 IP、MAC、主机名。
- 二进制残留：本轮已检查 `dist/dinput8.dll` 原始字节无本机路径、用户名、邮箱、token、SteamID、硬件名；`LICENSE`/源码/默认 INI 也无敏感串。若接手会话改了二进制或脚本，必须重新扫描。

可在仓库根用 ripgrep 等工具对跟踪文件检查（正则按需调整，不要把真实敏感值写入命令历史或文档）。凡是命中上述模式的真实值，先删除/替换再 push。

### 4.5 创建远端并推送

用户确认 owner/仓库名/可见性后，例如：

```powershell
gh repo create <owner>/<repo> --public --source . --remote origin --push
# 或先手动创建空仓库，再 git remote add origin <url>; git push -u origin main
```

- 不要 force-push 到无关仓库，不要覆盖已有同名项目；若远端已存在，先向用户确认是否追加/改版本。
- push 后核对 `git remote -v` 不含凭据，`git log -1 --format=fuller` 的作者/提交者不是私人邮箱。

### 4.6 重新构建干净的 Release 资产并发布

**严禁上传本地旧发行 zip**（如旧版 `RE6_FpsUnlock_v1.2.zip`）：它们在本机打包时夹带了 `backups_before_v1.2/` 游戏配置备份（含外设名称）、本机路径脚本、测试证据等，不适合公开。请只从本暂存目录重建干净 zip：

```powershell
$stage = (Get-Location).Path   # 本 HANDOFF.md 所在目录
$rel = Join-Path $env:TEMP 'RE6_FpsUnlock_v1.2_clean'
if (Test-Path -LiteralPath $rel) { Remove-Item -LiteralPath $rel -Recurse -Force }
New-Item -ItemType Directory -Force -Path $rel | Out-Null
Copy-Item -LiteralPath (Join-Path $stage 'README.md') -Destination $rel
Copy-Item -LiteralPath (Join-Path $stage 'README.zh-CN.md') -Destination $rel
Copy-Item -LiteralPath (Join-Path $stage 'LICENSE') -Destination $rel
Copy-Item -LiteralPath (Join-Path $stage 'dist') -Destination $rel -Recurse
Copy-Item -LiteralPath (Join-Path $stage 'scripts') -Destination $rel -Recurse
$zip = Join-Path $stage 'RE6_FpsUnlock_v1.2_clean.zip'   # 打包后建议放到 $env:TEMP，不要把 zip 提交进 Git
Compress-Archive -Path (Join-Path $rel '*') -DestinationPath $zip -CompressionLevel Optimal
Get-FileHash -LiteralPath $zip -Algorithm SHA256
```

- 发布前解压到临时目录，确认只含 `README.md`、`README.zh-CN.md`、`LICENSE`、`dist/dinput8.dll`、`dist/RE6FpsUnlock.ini`、`scripts/install.ps1`、`scripts/uninstall.ps1`，再次确认哈希与体积。
- 用 `gh release create v1.2 <clean-zip-path> --title "RE6 Fps Unlock v1.2" --notes-file <notes>` 发布；Release notes 用第 2 节已验证摘要，只写已确认数据，并醒目写明高帧率会使载具和敌方飞机加速的副作用与代码出处。不要在 notes 写本机用户名、Steam 账号、私人路径或未验证承诺。
- 发布后从 GitHub API/网页读回资产列表，核验 zip SHA-256、DLL SHA-256、源码与 README 渲染；报告仓库 URL/Release URL 给用户。

## 5. 隐私红线：绝不能上传的内容

以下只存在于私有工作区或用户本机，**不是本暂存目录的一部分，也绝不要为“补全证据”复制进来**：

- 旧私有发行包：`RE6_FpsUnlock_v1.0`、`RE6_FpsUnlock_v1.1_500FPS`、`RE6_FpsUnlock_v1.2` 原件及其 zip；其中 v1.2 私有包含本机配置备份、本机绝对路径安装脚本、指向本机文件链接的 README、设备名称。公开版只能用本暂存目录重建。
- `research/`、`reports/`、`evidence/`、`notes/`、`backups/`、`logs/`、`vendor/` 等研究/测试目录：可能含桌面截图（Steam 账号别名、好友/成就/余额、其他窗口）、崩溃转储、PID/句柄/内存地址、SKIF/Special K 日志（好友 SteamID 缓存、安装路径、账号信息）、下载工具与安装包、原版文件备份等。
- 用户游戏目录的原始/现有文件：`BH6.exe`、`dxgi.dll`、`d3d9.dll`、`steam_api.dll`、`dxgi.ini`、`SK_Res/`、存档、游戏截图/视频、日志。
- 任意盘符下的 Special K / SKIF 安装目录、`Documents\My Mods\SpecialK`、Steam 安装目录/`userdata`/`localconfig.vdf`、注册表导出、浏览器数据、桌面/文档/下载目录。
- 环境变量、宿主/会话配置、任何 `.env`、token、cookie、私钥、`.git/config` 带凭据的 remote。
- 不要为发布上传 DXVK/Special K/Fusion Fix 等第三方二进制；本项目仅分发自己的源码与已构建的 `dist/dinput8.dll`（以及 GPL 许可证与默认 INI）。

## 6. 发布后自检与回滚

- 用全新临时目录 `git clone <新远端>`，检查 `git ls-files` 与第 3 节一致、二进制哈希一致、`git log` 只有一个干净的发布提交、作者邮箱为 noreply/公开安全身份。
- 再对 clone 的跟踪文件跑一次第 4.4 节隐私模式扫描；用临时解压的 Release 资产复核哈希、内容清单。
- 如发现任何真实隐私/凭据进入 Git：立即停止发布，告知用户；若涉及 token 立刻建议吊销/轮换；需要重写历史并强推时先获得用户明确同意。不要悄悄 force-push。
- 上传是最终动作；如认证或用户对仓库参数不明确，停在“已准备干净目录，需要 owner/仓库名/登录”，不要伪造成功结果。

## 7. 版本沿革（供 Release notes / 后续维护）

- v1.0：`VARIABLE` 上限 1000 FPS 哨兵；确定了 4 处常量引用 + getter/setter + 菜单初始化钩子，菜单 apply 保持原版。
- v1.1：上限从 1000 改为 500；默认 500 档 HUD 实测 499.9 FPS；原版 30/60 切换回归通过。
- v1.2：新增 `RE6FpsUnlock.ini` 的 `FPSLimit`，启动时读取；支持 `30..1000`、`0=1000哨兵`、非法回退 500；已安装版经 `500→300→500` 真实重启验证。
- 后续若要加“运行时热重载/命令行覆盖/其他版本适配”，应作为新候选在隔离副本验证，不直接覆盖本目录已验证的发行二进制与哈希；发布前更新 README/HANDOFF 并重新做隐私终检。
- 公开文档补充：新增完整中文 `README.zh-CN.md`，英文 `README.md` 增加语言切换；两份说明顶部及限制章节均加入高帧率下载具／敌方飞机会变快的警告，并补充上游源码出处、GPL-3.0 与独立实现声明。程序源码、配置、脚本与 DLL 二进制均未改动。

## 8. 发布完成记录（2026-12-20 19:00 +08）

- 发布账号 `680098793`，公开仓库 `680098793/RE6-Fps-Unlock`（PUBLIC、非 fork、默认分支 `main`），所有提交作者/提交者为 GitHub noreply 身份。
- 仓库最终快照共 12 个文件，与公开暂存目录一致；新增并发布 `README.zh-CN.md`，更新 `README.md`、`HANDOFF.md`，程序源码、GPL-3.0 LICENSE、脚本、默认 INI 与已验收 DLL 未改写。DLL 保持 19,861 字节，SHA-256 `190EC759C1D8B9EF990D09A94637327FED4C86D6D860FA9708441B7D90C1897B`；默认 INI 保持 SHA-256 `CF5D7737172B78A4FF4E0BC822E4A712F7DA80404142E4353528EFC7D7834C00`。
- Release `v1.2`（标题 `RE6 Fps Unlock v1.2`，非草稿、非预发布）附件 `RE6_FpsUnlock_v1.2_public.zip`：31,821 字节，SHA-256 `0B9CEDC48E4B20BF20AA9B33919980A3956DB9C3283F7E9B66995CFD978DD193`；只含 `README.md`、`README.zh-CN.md`、`LICENSE`、`dist/dinput8.dll`、`dist/RE6FpsUnlock.ini`、`scripts/install.ps1`、`scripts/uninstall.ps1`。没有使用或上传旧私有 zip。
- 发布前复核：文本与 DLL 未发现真实本机用户名/绝对路径、本机名、私人邮箱、Steam 账号/SteamID、凭据、硬件标识等隐私命中；仅含公开仓库/账号 URL、文档明确说明的 `X:\SteamLibrary\...` 安装示例占位符，以及公开版本号／软件名。DLL 实际导入仅 KERNEL32 的 20 个必要函数，无网络相关导入；发行 DLL 与默认 INI 哈希仍与交接值一致。最终导入表不含 `CreateRemoteThread`、`OpenProcess`、`VirtualAllocEx` 等声明清单中的未使用条目（DLL 仅导入实际引用函数）。
- 中英文 README 顶部和限制章节均写明“高帧率会使载具和敌方飞机速度变快”，并给出降低 `FPSLimit`／改用 30/60 FPS 的建议；Release notes 用中英双语重复该警告，并给出上游项目、源文件、固定提交 `f398c4d75aa2674bf0c3348ec92eecc96305a742`、GPL-3.0 与独立实现声明。
