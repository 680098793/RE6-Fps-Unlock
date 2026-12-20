# RE6 Fps Unlock（生化危机6帧数解锁补丁）

**简体中文** | [English](README.md)

适用于 **Resident Evil 6（Steam，AppID 221040）** 的可配置帧数上限／解锁补丁，已使用 `BH6.exe` **v1.1.0.0（32 位）** 测试。

> **重要提示——高帧率下的速度副作用：** 解锁帧数上限后，帧数过高会使载具和敌方飞机的速度变快，高帧率并不只是画面更流畅。如果发现载具或敌方飞机异常加速，请降低 `FPSLimit`（修改后需完全退出并重启游戏），或改用游戏自带的 `30 FPS` / `60 FPS` 选项。

游戏自带的 `GRAPHICS SETTINGS → FRAME RATE → VARIABLE` 选项上限为 120 FPS。RE6 Fps Unlock 会将这个内置上限替换为从 INI 文件读取的数值（默认 **500 FPS**，最高可设为 1000 FPS 的“无限制”哨兵值）。原有的 30 FPS / 60 FPS 选项保持原行为，游戏仍会保存 `FrameRate=VARIABLE`。

本补丁是一个放在游戏目录中的小型 `dinput8.dll` 代理。它只修改运行中进程的内存，将六个 DINPUT8 导出函数转发给系统 DLL，**不会改写** `BH6.exe`、DXVK、Special K / SKIF、存档或游戏自身的 `config.ini`。

## 环境要求

- Windows，以及 Steam 版《生化危机6》，主程序 `BH6.exe` 版本为 `1.1.0.0`（SHA-256 `B8BCEAF09272D5F30B89940737763AFA6DFB78647C81165AF1AA8A10D0AFEB35`）。
- 游戏目录中不能已经有其他 `dinput8.dll`。安装脚本拒绝覆盖未知文件。
- 已在该游戏的 x86 DXVK `d3d9.dll` v3.0.2 渲染栈下测试；其他渲染器版本未验证。

## 安装

下载 Release 压缩包（或获取本仓库），保持 `dist/` 和 `scripts/` 的目录结构，然后在 PowerShell 中运行：

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\install.ps1 -GameDir "X:\SteamLibrary\steamapps\common\Resident Evil 6"
```

- 请先关闭游戏。
- 全新安装时会把 `dinput8.dll` 和默认的 `RE6FpsUnlock.ini` 复制到游戏目录。
- 支持按已知哈希从 v1.1 升级；已有的 `RE6FpsUnlock.ini` 永远不会被覆盖。
- 像往常一样通过 Steam 启动游戏。
- 运行日志位于游戏目录下的 `RE6FpsUnlock.log`。

默认配置下的预期日志：

```text
RE6FpsUnlock loaded; exe base 0x400000
CONFIG: FPSLimit=500 -> VARIABLE cap applied
PATCH OK: VARIABLE cap = 500 FPS; config token stays 120, 30/60 untouched
```

## 配置

编辑游戏目录中的 `RE6FpsUnlock.ini`。该文件**只在游戏启动时读取一次**，修改后必须完全退出并重新启动 `BH6.exe`。

```ini
[RE6FpsUnlock]
FPSLimit=500
```

| `FPSLimit` | 对 `VARIABLE` 的效果 |
|---:|---|
| `30`..`1000` | 将引擎的有效帧数上限设为该整数 FPS。默认 `500`。 |
| `0` | 不施加额外上限，使用引擎内置的 1000 FPS“无限制”哨兵值。 |
| 文件缺失、缺键、非整数、负数、`<30` 或 `>1000` | 安全回退到 `500` FPS，并在 `RE6FpsUnlock.log` 中记录原因。 |

说明：

- 键名不区分大小写；接受 `=` 两边的空格／制表符，以及数字后面的 `;` 或 `#` 行尾注释。支持 CRLF、LF 和 UTF-8 BOM。
- 游戏内帧率必须设为 `VARIABLE`。手动选择内置的 `30 FPS` / `60 FPS` 时，行为与原版固定选项相同。
- **实际 FPS 取决于所有生效的上限中最严格的一个。** 本补丁只限制游戏引擎；垂直同步、显示器刷新率、GPU／场景负载以及其他工具的限制仍然生效。例如，如果 Special K 自己的 `TargetFPS` 是 500，那么把本 INI 设为 800，实际输出最多也只有 500，除非提高或关闭那个限制。
- `FPSLimit=30` 或 `60` 是合法值，但此时自定义 `VARIABLE` 上限在数值上等于原版固定档位。

## 已验证行为（v1.2）

下文中的游戏代码地址使用 `BH6.exe` 的 RVA／主对象偏移表示；补丁在写入任何字节之前都会先验证全部签名。

| 测试 | 观察结果 |
|---|---|
| 原版游戏、无 Mod、`VARIABLE` | 引擎上限 120；DXVK HUD 实测 118.3–119.9 FPS |
| 默认配置上限 500 | `[main+0x44] = 500.0`、`g_fpsCap = 500.0`、getter 返回 `120`；测试机上 DXVK HUD 实测 499.9 FPS |
| 配置 `300` / `240` / `0` | 引擎上限与 `g_fpsCap` = `300.0` / `240.0` / `1000.0`；getter 返回 `120` |
| 配置 `29`、`1001`、`abc`、`-60`、缺键／缺文件 | 在日志中记录原因，并回退到上限 `500.0` |
| 上限设为 `300`，再用原版菜单 setter 依次设 `60 → 30 → 120` | 引擎上限 `60 → 30 → 300`；getter `60 → 30 → 120`；进程保持响应 |
| 已安装版本真实重启 | 默认 INI 给出上限 500；把游戏目录 INI 改为 `300` 并重启后上限为 300；改回 `500` 后上限恢复 500，getter 返回 120 |

延迟／FPS 数值取决于硬件和场景。默认的 500 档有 DXVK HUD 实测数据；其他配置值通过游戏实际的引擎上限字段以及 getter／setter 行为验证，并未逐档录制 HUD 数据。

## 工作原理

- 通过 `BH6.exe + 0x0146E1B4` 处的全局指针取得引擎主对象；有效帧数上限是 `float [main + 0x44]`。
- 四处引用共享 `120.0f` 常量的指令操作数（RVA `0x0114CDF`、`0x009583AF`、`0x00AE17C7`、`0x005DBEA1`）被重定向到本模块自己的 `g_fpsCap`。
- 配置 getter（RVA `0x00134130`）与 setter（RVA `0x00134170`）入口钩子让 `config.ini` 保持为 `FrameRate=VARIABLE`，而运行时上限为 `g_fpsCap`；原有固定值 30/60 仍可正常往返读写。
- 菜单初始化处（RVA `0x005DB947`）使用一小段纯整数代码洞穴：当运行时上限等于 `g_fpsCap` 时在菜单中显示 `VARIABLE`。原版菜单的 **apply** 例程（RVA `0x005DBE7F`）保持不变，因此切换到 30/60 时仍然稳定。
- 可调上限方案与补丁点位置参考 [ThirteenAG/WidescreenFixesPack — Resident Evil 6 Fusion Fix，`FrameRate.ixx`](https://github.com/ThirteenAG/WidescreenFixesPack/blob/f398c4d75aa2674bf0c3348ec92eecc96305a742/source/ResidentEvil6.FusionFix/FrameRate.ixx)（GPL-3.0）。完整出处见[代码出处与致谢](#代码出处与致谢)。

## 构建

源码是无运行库依赖的 32 位 C，使用 `-m32 -nostdlib -ffreestanding` 链接（原始构建使用 WinLibs gcc 16.2.0 的 `-m32` 代码生成器，以及 `dlltool -m i386 -k -S as.exe -f --32`）。不需要 32 位 C 运行库。

```powershell
powershell -ExecutionPolicy Bypass -File .\src\build.ps1
```

输出：`src/built/dinput8.dll`。重新构建的文件功能等价，但 PE／导入库时间戳可能导致二进制哈希不同。已验证的发行二进制是 `dist/dinput8.dll`，SHA-256 `190EC759C1D8B9EF990D09A94637327FED4C86D6D860FA9708441B7D90C1897B`。

## 卸载／回退

先关闭游戏，然后运行：

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\uninstall.ps1 -GameDir "X:\SteamLibrary\steamapps\common\Resident Evil 6"
```

- 仅当哈希与本发行版匹配时，才删除 `dinput8.dll`、`RE6FpsUnlock.log` 和默认的 `RE6FpsUnlock.ini`。
- 用户修改过的 INI 会保留并给出提示；如不再需要可手动删除。
- 手动回退：删除游戏目录中的 `dinput8.dll`。原版游戏可执行文件和配置永远不会被原地改写。

## 仓库结构

```text
.
├─ README.md                  英文说明
├─ README.zh-CN.md            中文说明
├─ HANDOFF.md                 项目交接／发布检查清单
├─ LICENSE                    GPL-3.0
├─ .gitignore
├─ dist/
│  ├─ dinput8.dll             已验证的 v1.2 二进制
│  └─ RE6FpsUnlock.ini        默认配置（FPSLimit=500）
├─ scripts/
│  ├─ install.ps1
│  └─ uninstall.ps1
└─ src/
   ├─ re6_fps_unlock.c        单文件、无 CRT 的 C 源码
   ├─ kernel32_32.def         最小 32 位 kernel32 导入清单
   └─ build.ps1
```

## 已知限制

- **高帧率下的游戏速度副作用：** 解锁帧数后，帧数过高会使载具和敌方飞机速度变快，高帧率不只是视觉设置。出现这种情况时，请降低 `FPSLimit`（然后完全重启游戏），或选择游戏自带的 30/60 FPS 选项。
- 仅限单人／离线使用。不提供反作弊绕过、在线作弊或账号规避功能。
- 仅针对 `BH6.exe` v1.1.0.0；版本签名不匹配时，DLL 会记录 `FAIL: version signature mismatch; nothing patched`，不会改动内存。
- 高帧率下的长时间游玩、过场动画时序、物理效果及其他渲染器版本未做穷尽测试。更高的上限可能暴露其他引擎时序问题；可以在 INI 中选择 240/300 等较低数值。
- INI 只在启动时读取，不支持热重载。
- 本仓库不包含任何原版游戏文件、存档、第三方游戏二进制或用户数据。

## 代码出处与致谢

- **上游项目：**[ThirteenAG/WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack)，采用 GPL-3.0 许可。
- **引用源码：**[`source/ResidentEvil6.FusionFix/FrameRate.ixx`](https://github.com/ThirteenAG/WidescreenFixesPack/blob/f398c4d75aa2674bf0c3348ec92eecc96305a742/source/ResidentEvil6.FusionFix/FrameRate.ixx)，对应上游提交 [`f398c4d75aa2674bf0c3348ec92eecc96305a742`](https://github.com/ThirteenAG/WidescreenFixesPack/commit/f398c4d75aa2674bf0c3348ec92eecc96305a742)。
- **使用方式：** 本项目的可调上限方案与 RE6 补丁点位置基于上述上游源码。RE6 Fps Unlock 是独立的极简 C 实现，不是 Fusion Fix 的构建产物，与上游作者无隶属关系，也不由其背书。
- **许可证：** 上游项目与本项目均以 GPL-3.0 分发。详见 [LICENSE](LICENSE)。

## 许可证

GPL-3.0。详见 [LICENSE](LICENSE)。
