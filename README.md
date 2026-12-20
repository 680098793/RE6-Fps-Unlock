# RE6 Fps Unlock

**English** | [简体中文](README.zh-CN.md)

Configurable frame-rate cap / unlock for **Resident Evil 6 (Steam, AppID 221040)**, tested with `BH6.exe` **v1.1.0.0 (32-bit)**.

> **Important gameplay side effect:** When the frame-rate cap is unlocked, very high FPS can make vehicles and enemy aircraft move faster. A higher frame rate is not purely visual. If vehicles or enemy aircraft become abnormally fast, lower `FPSLimit` (then fully exit and relaunch the game) or use the built-in `30 FPS` / `60 FPS` options.

The game's `GRAPHICS SETTINGS → FRAME RATE → VARIABLE` option is capped at 120 FPS. RE6 Fps Unlock replaces that built-in cap with a limit read from an INI file (default **500 FPS**, or up to the 1000 FPS "unlimited" sentinel). The original 30 FPS / 60 FPS options keep their behavior, and the game still saves `FrameRate=VARIABLE`.

It is a small `dinput8.dll` proxy loaded from the game directory. It patches only the running process in memory, forwards the six DINPUT8 exports to the system DLL, and does **not** modify `BH6.exe`, DXVK, Special K / SKIF, saves, or the game's own `config.ini`.

## Requirements

- Windows, Steam release of Resident Evil 6 with `BH6.exe` version `1.1.0.0` (SHA-256 `B8BCEAF09272D5F30B89940737763AFA6DFB78647C81165AF1AA8A10D0AFEB35`).
- The game directory must not already contain another `dinput8.dll`. The installer refuses to overwrite unknown files.
- Tested with the game's x86 DXVK `d3d9.dll` v3.0.2 stack. Other renderer versions are untested.

## Install

Download the release archive (or clone this repository), keep the `dist/` and `scripts/` layout, then run PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\install.ps1 -GameDir "X:\SteamLibrary\steamapps\common\Resident Evil 6"
```

- Close the game first.
- On a fresh install, `dinput8.dll` and a default `RE6FpsUnlock.ini` are copied into the game directory.
- Upgrading from v1.1 is supported by known hash; an existing `RE6FpsUnlock.ini` is never overwritten.
- Launch the game normally through Steam.
- Runtime log: `RE6FpsUnlock.log` in the game directory.

Expected default log:

```text
RE6FpsUnlock loaded; exe base 0x400000
CONFIG: FPSLimit=500 -> VARIABLE cap applied
PATCH OK: VARIABLE cap = 500 FPS; config token stays 120, 30/60 untouched
```

## Configuration

Edit `RE6FpsUnlock.ini` in the game directory; the file is read **once at game startup**, so fully exit and relaunch `BH6.exe` after changing it.

```ini
[RE6FpsUnlock]
FPSLimit=500
```

| `FPSLimit` | Effect on `VARIABLE` |
|---:|---|
| `30`..`1000` | Sets the engine's effective frame-rate cap to that integer FPS. Default is `500`. |
| `0` | No additional cap beyond the engine's 1000 FPS "unlimited" sentinel. |
| Missing file, missing key, non-integer, negative, `<30` or `>1000` | Safe fallback to `500` FPS, with the reason in `RE6FpsUnlock.log`. |

Notes:

- The key is case-insensitive; spaces/tabs around `=` and trailing `;` / `#` comments after the number are accepted. CRLF, LF and UTF-8 BOM are supported.
- In-game frame rate must be set to `VARIABLE`. Manually choosing the built-in `30 FPS` / `60 FPS` behaves as the original fixed options.
- **Effective FPS is the minimum of all active limiters.** This mod caps the game engine; VSync, display refresh rate, GPU/scene load and other tools still apply. For example, if Special K's own `TargetFPS` is 500, setting this INI to 800 will still output at most 500 unless that other limiter is raised or disabled.
- `FPSLimit=30` or `60` is valid, but at those values the custom VARIABLE cap numerically equals the original fixed tier.

## Verified behavior (v1.2)

Game code addresses are expressed as `BH6.exe` RVA / main-object offsets; the patch validates all signatures before writing.

| Test | Observed |
|---|---|
| Original game, no mod, `VARIABLE` | Engine cap 120; DXVK HUD measured 118.3–119.9 FPS |
| Default configured cap 500 | `[main+0x44] = 500.0`, `g_fpsCap = 500.0`, getter `120`; DXVK HUD measured 499.9 FPS on the test machine |
| Config `300` / `240` / `0` | Engine cap and `g_fpsCap` = `300.0` / `240.0` / `1000.0`; getter `120` |
| Config `29`, `1001`, `abc`, `-60`, missing key/file | Logged reason and fell back to cap `500.0` |
| Config cap `300`, then original menu setter values `60 → 30 → 120` | Engine cap `60 → 30 → 300`; getter `60 → 30 → 120`; process stayed responsive |
| Installed copy, real restart | Default INI gave cap 500; editing the game-directory INI to `300` and relaunching gave cap 300; restoring `500` gave cap 500 with getter 120 |

Latency/FPS figures depend on hardware and scene. The default 500 value has a DXVK HUD measurement; other configured values were verified through the game's actual engine cap field and getter/setter behavior, not per-value HUD recordings.

## How it works

- Engine main object is reached through a global pointer at `BH6.exe + 0x0146E1B4`; effective frame cap is `float [main + 0x44]`.
- Four instruction operands referencing the shared `120.0f` constant (`RVA 0x0114CDF`, `0x009583AF`, `0x00AE17C7`, `0x005DBEA1`) are redirected to the module's own `g_fpsCap`.
- Config getter (`RVA 0x00134130`) and setter (`RVA 0x00134170`) entry hooks keep `config.ini` at `FrameRate=VARIABLE` while the live cap is `g_fpsCap`; original fixed 30/60 values still round-trip.
- A small integer-only code cave at menu init (`RVA 0x005DB947`) shows `VARIABLE` when the live cap equals `g_fpsCap`. The original menu **apply** routine (`RVA 0x005DBE7F`) is left untouched so switching to 30/60 remains stable.
- The adjustable-cap approach and the patch-site locations are based on [ThirteenAG/WidescreenFixesPack — Resident Evil 6 Fusion Fix, `FrameRate.ixx`](https://github.com/ThirteenAG/WidescreenFixesPack/blob/f398c4d75aa2674bf0c3348ec92eecc96305a742/source/ResidentEvil6.FusionFix/FrameRate.ixx) (GPL-3.0). See [Credits and upstream code references](#credits-and-upstream-code-references).

## Build

Source is freestanding 32-bit C linked with `-m32 -nostdlib -ffreestanding` (the original build used WinLibs gcc 16.2.0's `-m32` code generator and `dlltool -m i386 -k -S as.exe -f --32`). No 32-bit C runtime is required.

```powershell
powershell -ExecutionPolicy Bypass -File .\src\build.ps1
```

Output: `src/built/dinput8.dll`. Rebuilds are functionally equivalent, but the binary hash can differ because of PE/import-library timestamps. The verified release binary is `dist/dinput8.dll`, SHA-256 `190EC759C1D8B9EF990D09A94637327FED4C86D6D860FA9708441B7D90C1897B`.

## Uninstall / rollback

Close the game, then run:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\uninstall.ps1 -GameDir "X:\SteamLibrary\steamapps\common\Resident Evil 6"
```

- Removes `dinput8.dll`, `RE6FpsUnlock.log`, and the default `RE6FpsUnlock.ini` only when hashes match this release.
- A user-modified INI is preserved and reported; delete it manually if desired.
- Manual rollback: delete `dinput8.dll` from the game directory. The original game executable and config are never rewritten in place.

## Repository layout

```text
.
├─ README.md                  English README
├─ README.zh-CN.md            Chinese README
├─ HANDOFF.md                 project handoff / release checklist
├─ LICENSE                    GPL-3.0
├─ .gitignore
├─ dist/
│  ├─ dinput8.dll             verified v1.2 binary
│  └─ RE6FpsUnlock.ini        default configuration (FPSLimit=500)
├─ scripts/
│  ├─ install.ps1
│  └─ uninstall.ps1
└─ src/
   ├─ re6_fps_unlock.c        single-file freestanding C source
   ├─ kernel32_32.def         minimal 32-bit kernel32 import list
   └─ build.ps1
```

## Limitations

- Single-player/offline use. No anti-cheat bypass, online cheating, or account-evasion functionality.
- Only `BH6.exe` v1.1.0.0 is targeted; signature mismatch causes the DLL to log `FAIL: version signature mismatch; nothing patched` and leave memory untouched.
- **High-FPS gameplay side effect:** unlocking the frame rate can make vehicles and enemy aircraft move faster when FPS is too high. High FPS is not only a visual setting. Lower `FPSLimit` (then fully restart the game) or choose the built-in 30/60 FPS options if this happens.
- Long gameplay sessions at high FPS, cutscene timing, physics and other renderer versions were not exhaustively tested. Higher caps may expose other engine timing quirks; lower values such as 240/300 are available via the INI.
- The INI is startup-only; there is no hot reload.
- No original game files, saves, third-party game binaries, or user data are distributed in this repository.

## Credits and upstream code references

- **Upstream project:** [ThirteenAG/WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack), licensed under GPL-3.0.
- **Referenced source:** [`source/ResidentEvil6.FusionFix/FrameRate.ixx`](https://github.com/ThirteenAG/WidescreenFixesPack/blob/f398c4d75aa2674bf0c3348ec92eecc96305a742/source/ResidentEvil6.FusionFix/FrameRate.ixx), at upstream commit [`f398c4d75aa2674bf0c3348ec92eecc96305a742`](https://github.com/ThirteenAG/WidescreenFixesPack/commit/f398c4d75aa2674bf0c3348ec92eecc96305a742).
- **How this project uses it:** the adjustable-cap approach and the RE6 patch-site locations are based on that upstream source. RE6 Fps Unlock is an independent, minimal implementation in C; it is not a build of Fusion Fix and is not affiliated with or endorsed by the upstream author.
- **License:** the upstream project and this project are both distributed under GPL-3.0. See [LICENSE](LICENSE).

## License

GPL-3.0. See [LICENSE](LICENSE).
