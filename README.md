# SVCHOST_UPDATE — Educational Win32 Systems Programming Demo

> **⚠️ LEGAL NOTICE: This is an educational/research project demonstrating Windows systems programming techniques. Running this on systems you don't own is illegal (CFAA, Computer Misuse Act, etc.). Only execute in an isolated VM you control. The author accepts zero liability for any misuse or damage.**

---

## Overview

A single-file C++ Win32 application showcasing low-level Windows APIs:
- Process enumeration & termination (Toolhelp32)
- Fullscreen borderless window (GDI/GDI+)
- Embedded asset loading (JPEG via GDI+, WAV via MCI)
- Raw input / power management hooks
- Registry manipulation & persistence mechanisms
- Multi-threaded architecture with synchronization

**Target:** Windows 10/11 (x64)  
**Compiler:** MinGW-w64 (GCC 16.2) or MSVC (VS 2022)

---

## Repository Structure

```
svchost-update/
├── src/
│   ├── virus.cpp       # Main source (single file, ~18 KB)
│   └── assets.h        # Embedded assets (auto-generated, ~70 MB)
├── assets/
│   ├── creepy_face.jpg # Source image (58 KB)
│   └── nuclear_siren.wav # Source audio (10.6 MB, 2-min WAV)
├── build/
│   ├── build.bat       # MinGW-w64 build script
│   └── build_msvc.bat  # MSVC build script
├── scripts/
│   ├── convert_assets.py  # Binary → C hex array converter
│   └── create_siren.py    # Procedural siren WAV generator
├── docs/
│   └── INSTRUCTIONS.md    # Step-by-step build/run guide
├── svchost_update.exe     # Prebuilt executable (10.8 MB)
├── LICENSE                # MIT License
├── .gitignore
└── README.md
```

---

## Quick Start

### Prerequisites

**MinGW-w64 (recommended):**
```bash
# Download from https://winlibs.com/
# Extract, add bin/ to PATH
# Verify: g++ --version
```

**MSVC:**
- Visual Studio 2022 Community + "Desktop development with C++" workload
- Use "Developer Command Prompt for VS 2022"

### Build (MinGW)
```cmd
cd build
build.bat
```
Output: `../svchost_update.exe`

### Build (MSVC)
```cmd
cd build
build_msvc.bat
```

### Run (INSIDE VM ONLY!)
1. Create Windows 10/11 VM (VirtualBox/VMware/Hyper-V)
2. **Take snapshot**
3. Copy `svchost_update.exe` into VM
4. Run it
5. **To stop:** Ctrl+Alt+Del → Task Manager (race condition) or hypervisor power-off
6. Revert VM snapshot

---

## Features Demonstrated

| Category | APIs/Techniques |
|----------|-----------------|
| **Process Control** | `CreateToolhelp32Snapshot`, `Process32First/Next`, `OpenProcess`, `TerminateProcess` |
| **Windowing** | `CreateWindowEx` (WS_EX_TOPMOST \| WS_POPUP), `SetLayeredWindowAttributes` |
| **Graphics** | GDI+ `Bitmap::FromStream`, `GetHBITMAP`, `StretchBlt`, `BitBlt` color inversion |
| **Audio** | `mciSendString` (open/play/seek/setaudio), volume/pitch control |
| **Input** | `BlockInput`, `RegisterRawInputDevices` |
| **Power** | `WM_POWERBROADCAST` (`PBT_APMSUSPEND`) |
| **Registry** | `RegOpenKeyEx`, `RegSetValueEx`, `SHChangeNotify` |
| **Persistence** | Startup folder + `HKCU\Run` key |
| **VM Detection** | **No anti-VM** (anti-debug/anti-sandbox only); runs in VMs |
| **Dynamic API Resolution** | All Win32 APIs resolved at runtime via PEB + export table hashing |
| **XOR String Encryption** | Runtime-decrypted strings with compile-time key |
| **Threading** | `_beginthreadex`, volatile flags, `Sleep` loops |

---

## Asset Pipeline

```bash
# Convert your own assets:
python scripts/convert_assets.py assets/your_image.jpg assets/your_audio.wav > src/assets.h

# Generate siren from scratch:
python scripts/create_siren.py
```

---

## Customization

Edit `src/virus.cpp` before building:

```cpp
#define PASSWORD       "michalmasluchtocwel"
#define KILL_INTERVAL  100      // TaskMgr check (ms)
#define BLOCK_DELAY    0        // Input block delay (ms)
#define VOLUME_RAMP_MS 0        // 0 = instant 100% volume
```

---

## Antivirus / Evasion Notes

Reduces AV triggering; **not** claiming undetectable. Core malicious behavior in .exe is inherently flagged by behavioral engines.

- **No static imports for virus APIs** — `BlockInput`, `TerminateProcess`, `CreateToolhelp32Snapshot`, `OpenProcess`, `CreateProcessW`, `RegSetValueExW`, `CopyFileW`, `DeleteFileW`, `mciSendStringW`, `SHGetFolderPathW`, etc. resolved dynamically
- **Dynamic API resolution** — PEB module walking + ROL5 hash export lookup; `LoadLibraryW`/`GetProcAddress` found via PEB
- **GDI+ loaded dynamically** — not linked; only needed `Gdip*` entries resolved at runtime
- **No CRT junk added**; stripped (`-s`/`--strip-all`), gc-sections, ASLR/DEP/high-entropy-va
- **constexpr XOR string encryption** — virus strings encrypted at compile time, decrypted at runtime (`XW()`)
- **Embedded VERSIONINFO + application manifest**; optional self-sign (`signtool` + `sign_cert.pfx`)
- **UPX-packed** in build script
- **Anti-debug / anti-sandbox** — `IsDebuggerPresent`, PEB `BeingDebugged`, `NtQueryInformationProcess`, timing, hardware; **no anti-VM**
- **Process tree impersonation**; named `svchost_update.exe`
- **Clean .exe + generated `.bat` in `shell:startup`** — extra behaviors (persistence, hide icons, fake browser, clear temp, explorer restart) emitted to a `.bat`, not compiled
- For research: submit to VirusTotal to observe detection rates

---

## Learning Resources

- [Win32 API Reference](https://learn.microsoft.com/en-us/windows/win32/apiindex/)
- [GDI+ Programming](https://learn.microsoft.com/en-us/windows/win32/gdiplus/)
- [MCI Audio](https://learn.microsoft.com/en-us/windows/win32/multimedia/mci)
- [Toolhelp Process Walking](https://learn.microsoft.com/en-us/windows/win32/api/tlhelp32/)
- [Registry](https://learn.microsoft.com/en-us/windows/win32/sysinfo/registry)

---

## License

MIT License — see [LICENSE](LICENSE)

> **Educational use only.** This code demonstrates defensive-relevant Windows internals. Use this knowledge to detect, analyze, and defend against malware — not to deploy it.