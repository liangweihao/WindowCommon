# ghidra_decompiler（Apache-2.0）

Ghidra 原生 C++ decompiler + x86 SLEIGH，裁剪树（`ghidra/`）。接线形状参考 Fathom Decompiler 插件，**不**纳入其 GPL 插件源。

- 钉版：`VENDOR_SOURCE.txt`
- 缺源：`pwsh -File fetch-ghidra.ps1`
- 构建：`ghidra_decomp`（OBJECT）+ `ghidra_sleigh` → `decompiler/*.sla`
- Lab 适配：`NovusLab/src/decompile/GhidraDecompileService.*`
