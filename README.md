# WindowCommon

Shared Windows reverse-engineering **core library** for:

- [ForgeLab](https://github.com/liangweihao/ForgeLab) (CE-compatible)
- [NovusDbg](https://github.com/liangweihao/NovusDbg) (x64dbg-compatible; adjust URL if different)

Host UIs stay in their own repos. Reusable parse/CLI/plugin shells live here.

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

## First capability

**Safe PE optional-header summary** — answer to ForgeLab built-in PE Info AV on packed/malformed PE.

## License

MIT (see `LICENSE`).
