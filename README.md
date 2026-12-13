# WindowCommon

Shared Windows reverse-engineering **core library** for:

- [ForgeLab](https://github.com/liangweihao/ForgeLab) (CE-compatible)
- [NovusDbg](https://github.com/liangweihao/NovusDbg) (x64dbg-compatible)

Host UIs stay in their own repos. Reusable parse/CLI/plugin shells live here.

**Product shell (WIP):** [`NovusLab/`](NovusLab/) — unified Qt+MSVC UI (debug A + scan B + inspect W). Decisions in [`docs/product-decision-ledger.md`](docs/product-decision-ledger.md).

**NovusLab grind sync (2026-12-13):** progress through **D461** (batch ★A+B; latest **D432–D461 编通待手测**), next-batch protocol, pitfalls, and architecture notes → [`docs/novuslab-grind-progress-sync.md`](docs/novuslab-grind-progress-sync.md). Capability lines: [`docs/capability-ledger-A-novus.md`](docs/capability-ledger-A-novus.md) (N-27) · [`docs/capability-ledger-B-forgelab.md`](docs/capability-ledger-B-forgelab.md) (F-07). Cross-machine build: [`docs/cross-machine-novuslab.md`](docs/cross-machine-novuslab.md).

## PE engine

PE parsing is **vendored [trailofbits/pe-parse](https://github.com/trailofbits/pe-parse)** under `third_party/pe-parse` (bounded buffers; does not AV on bad directories like ForgeLab’s built-in PE Info).

PE-bear remains a good standalone GUI; this repo embeds the **library** class of tool into host plugins.

## Layout (relative paths)

Expected sibling checkout:

```text
<code>/
  WindowCommon/     ← this repo
  ForgeLab/
  NovusDbg/
```

From either host: `../WindowCommon`

## Build core + CLI

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Artifacts:

- `WindowCommon_static` / `WindowCommon.dll`
- `wc_peinfo.exe` — safe PE header summary (does **not** walk bad Import/Export dirs)

```bat
build\Release\wc_peinfo.exe path\to\app.exe
```

## Plugins (thin shells)

| Host | Path | Build |
|------|------|-------|
| ForgeLab | `plugins/forgelab/` | `build.bat` → `WindowCommonPe.dp64` |
| NovusDbg PE | `plugins/novus/` | `build.bat` → `WindowCommonPe.np64` |
| NovusDbg Path | `plugins/novus_path/` | `build.bat` → `WindowCommonPath.np64` |

PE shells call `wc_pe_parse_memory`. Path shell is **★A 入库 only**: host ops + menu/`wcpathui`; session + Win32 panel live in `wc_path_*` (core).

Built `.np64` / `.dll` are **not** tracked in git — each machine rebuilds.

## Path Trace (B1 UI)

```text
开录 → 灌步(可多次) → 停
```

Empty `.trace64` (~200B) = forgot 灌步. Panel warns.

**CAP-A (API timeline)** — same Path panel: **开API录** / **停API**. Debugger BP on a classroom whitelist + `only_from_app` (`mod.base([csp])==mod.main()`). UX inspired by [drltrace](https://github.com/mxmssh/drltrace/); mechanism closer to Debug+IAT/BP (not embedding DynamoRIO/Pin).

## Sync when building LessonSnap (default)

NovusDbg `LessonSnap/build.bat` syncs **both** `plugins/novus` and `plugins/novus_path`.

- Skip: `set SKIP_WC=1`
- Standalone: `plugins\novus_path\build.bat`
- Docs: NovusDbg `docs/WindowCommon.md` · MyAgents `x64dbg-lesson`

## x32 / x64 parity (required)

Novus ships **32-bit and 64-bit** debuggers. Plugin **features must match** across arches (menus, commands, version semantics)—not only x64.

| Rule | Detail |
|------|--------|
| Pair | Ship `*.np32` under `NovusDbg/bin/x32/plugins` **and** `*.np64` under `bin/x64/plugins` for the same capability. |
| Shells | `WindowCommonPe` + `WindowCommonPath` (+ any new shell): both arches, or document explicit debt. |
| Core | Prefer arch-neutral `wc_*` in this repo; thin shells link `novus32` / `novus64` separately. |
| Build | Do not treat “x64 `build.bat` green” as done. Plan x32 link (`-A Win32` / x86 vcvars + `novus32.lib`). |
| **Status (2026-12-11)** | `plugins/novus` + `novus_path` `build.bat both\|x32\|x64` → `*.np32` + `*.np64`; static lib in `build/` (x64) / `build32/` (x32). tips `ARCH-ALIGN` **done**. |

## Multi-machine build (required)

Fixes and script changes must still compile on **another PC** (different drive letter, VS path, with/without Ninja).

| Rule | Detail |
|------|--------|
| Roots | Resolve with `%~dp0` + sibling layout (`../NovusDbg`, `../ForgeLab`). Do not hardcode one machine’s `D:\code\...` as the only path. |
| VS | Probe several `vcvars64.bat` locations; allow `VCVARS64` override. A personal `E:\VS\...` may be *one candidate*, never the only one. |
| Generator | Prefer Ninja if present; otherwise fall back to `Visual Studio 17 2022`. |
| Libs | Accept both `build/` (Ninja) and `build/Release/` (VS) for `WindowCommon_static` / `pe-parse`. |
| Before merge | Ask: another machine with only Community + no Ninja — does `plugins/*/build.bat` still have a path? |
| Arch | Same as **x32/x64 parity** above — multi-machine does not excuse shipping only one arch. |

## First capability

**Safe PE optional-header summary** — answer to ForgeLab built-in PE Info AV on packed/malformed PE.

## License

MIT (see `LICENSE`).
