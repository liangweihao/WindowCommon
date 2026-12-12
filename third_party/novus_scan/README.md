# novus_scan (D48)

C++ exact-value **dword** scanner for NovusLab.

- Semantics aligned to ForgeLab `TMemScan.firstscan(soExactValue, vtDword, …)` (G2).
- Opens its own `OpenProcess` from **pid** (D46 H1); does not use Titan debug handles.
- **Not** a vendored copy of ForgeLab Pascal sources (D46 E1).

Smoke: `nl_scan_smoke` plants a dword in-process and scans self.

Do not wire `ScanModePage` in this knife.
