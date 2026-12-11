# WindowCommon

Shared Windows reverse-engineering **core library** for:

- [ForgeLab](https://github.com/liangweihao/ForgeLab) (CE-compatible)
- [NovusDbg](https://github.com/liangweihao/NovusDbg) (x64dbg-compatible)

Host UIs stay in their own repos. Reusable parse/CLI/plugin shells live here.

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
| NovusDbg | `plugins/novus/` | `build.bat` → `bin\x64\plugins\WindowCommonPe.np64` |

Both call `wc_pe_parse_memory` and show ImageBase / EntryPoint RVA without Access Violation on malformed directories.

Built `.np64` / `.dll` are **not** tracked in git — each machine rebuilds.

## Sync when building LessonSnap (default)

NovusDbg `src/plugins/LessonSnap/build.bat` **calls** `plugins/novus/build.bat` after LessonSnap succeeds, so WindowCommon PE plugin updates are not left stale on another machine.

- Skip: `set SKIP_WC=1` before LessonSnap `build.bat`
- Standalone: `plugins\novus\build.bat` or `plugins\forgelab\build.bat`
- Docs: NovusDbg `docs/WindowCommon.md` · MyAgents skill `x64dbg-lesson` §5.1b

## Multi-machine build (required)

Fixes and script changes must still compile on **another PC** (different drive letter, VS path, with/without Ninja).

| Rule | Detail |
|------|--------|
| Roots | Resolve with `%~dp0` + sibling layout (`../NovusDbg`, `../ForgeLab`). Do not hardcode one machine’s `D:\code\...` as the only path. |
| VS | Probe several `vcvars64.bat` locations; allow `VCVARS64` override. A personal `E:\VS\...` may be *one candidate*, never the only one. |
| Generator | Prefer Ninja if present; otherwise fall back to `Visual Studio 17 2022`. |
| Libs | Accept both `build/` (Ninja) and `build/Release/` (VS) for `WindowCommon_static` / `pe-parse`. |
| Before merge | Ask: another machine with only Community + no Ninja — does `plugins/*/build.bat` still have a path? |

## First capability

**Safe PE optional-header summary** — answer to ForgeLab built-in PE Info AV on packed/malformed PE.

## License

MIT (see `LICENSE`).
