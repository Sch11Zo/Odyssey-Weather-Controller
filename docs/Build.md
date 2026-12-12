# Archived build instructions

The original engine tree is in `src/engine/`, with `src/` and `tools/` subdirectories preserved. Its historical cross-build script is `tools/build_cross.sh` (Clang and LLD, x64 Windows target). The original panel build directory is `src/panel/`. It contains `WeatherPanel.pyw`, its assets, `Build_Requirements.txt`, `Build_EXE.bat` and the original validation packaging scripts. These scripts are supplied for review, not as a new approved release pipeline.

The panel build expects Windows with Python 3.11.9 x64 and pinned Python dependencies. Its validation packaging script expects an independently built `OdysseyWeatherController.asi` in the panel directory. No binary is included in this repository. The original validation build does not reproduce all later distribution-only packaging changes (including removal of Microsoft runtime DLLs and addition of upstream notices). The distributed release uses the official Microsoft Visual C++ x64 Redistributable externally. Do not overwrite other mods or publish a validation build.

No compilation or runtime execution was performed when preparing this snapshot. Byte-identical reproduction has not been demonstrated.
