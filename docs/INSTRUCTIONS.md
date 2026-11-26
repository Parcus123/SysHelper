# SVCHOST_UPDATE — Build & Run Instructions

## ⚠️ LEGAL WARNING
**This code is for educational/research purposes only.**
- Running this on computers you don't own is **illegal** (Computer Fraud and Abuse Act, etc.)
- It deletes files, modifies registry, blocks input, and prevents shutdown.
- Only run in an **isolated VM** that you own and can destroy.
- The author accepts **zero liability** for any damage.

---

## 1. PREREQUISITES

### Option A: MinGW-w64 (Recommended, Free)
1. Download: https://winlibs.com/ (GCC 16.x + MinGW-w64 14.x, UCRT)
2. Extract to `C:\mingw64`
3. Add `C:\mingw64\bin` to your **System PATH**
4. Verify: Open **new** PowerShell/cmd → run `g++ --version`

### Option B: MSVC (Visual Studio)
1. Install **Visual Studio Community 2022** (free) or **Build Tools**
   - Workload: "Desktop development with C++"
2. Use **"Developer Command Prompt for VS 2022"** (start menu)
   - This sets up `cl.exe`, `link.exe`, and libs automatically

---

## 2. PROJECT STRUCTURE

Clone or extract to a folder (e.g., `C:\svchost-update\`):

```
C:\svchost-update\
├── src/
│   ├── virus.cpp       (main source)
│   └── assets.h        (generated, ~70 MB)
├── assets/
│   ├── creepy_face.jpg (58 KB)
│   └── nuclear_siren.wav (10.6 MB)
├── build/
│   ├── build.bat       (MinGW)
│   └── build_msvc.bat  (MSVC)
├── scripts/
│   ├── convert_assets.py
│   └── create_siren.py
├── docs/
│   └── INSTRUCTIONS.md
├── svchost_update.exe  (prebuilt, 10.8 MB)
├── README.md
├── LICENSE
└── .gitignore
```

---

## 3. PREPARE ASSETS (Optional — already included)

### Image (`assets/creepy_face.jpg`)
- Any JPEG, recommended ≤ 500 KB for fast loading
- Will be stretched to fullscreen

### Audio (`assets/nuclear_siren.wav`)
- **Must be WAV** (PCM, 44.1 kHz, 16-bit, mono/stereo)
- If you have MP3 → convert:
  ```bash
  ffmpeg -i nuclear_siren.mp3 -ar 44100 -ac 1 -sample_fmt s16 nuclear_siren.wav
  ```
- Duration: 10–30 seconds (loops automatically)

---

## 4. BUILD

### Using MinGW (build.bat)
```cmd
cd C:\svchost-update\build
build.bat
```

### Using MSVC (build_msvc.bat)
```cmd
REM Must run from "Developer Command Prompt for VS 2022"
cd C:\svchost-update\build
build_msvc.bat
```

### Manual Compile (MinGW)
```cmd
cd C:\svchost-update
g++ -O2 -s -mwindows -static \
    -Wl,--strip-all -Wl,--gc-sections -Wl,--discard-all \
    -Wl,--nxcompat -Wl,--dynamicbase -Wl,--high-entropy-va \
    -fdata-sections -ffunction-sections \
    -DUNICODE -D_UNICODE -DXOR_KEY=0xB7 \
    src/virus.cpp \
    -lgdi32 -luser32 -lkernel32 -lcomctl32 -lshlwapi -lole32 -luuid \
    -o svchost_update.exe
```

### Manual Compile (MSVC)
```cmd
cd C:\svchost-update
cl /O2 /GS- /GL /Gy /MD /W3 /Brepro ^
   /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN ^
   /DXOR_KEY=0xB7 ^
   src/virus.cpp ^
   /link /OPT:REF /OPT:ICF /LTCG /SUBSYSTEM:WINDOWS ^
   gdi32.lib user32.lib kernel32.lib comctl32.lib shlwapi.lib ole32.lib uuid.lib ^
   /OUT:svchost_update.exe
```

---

## 5. OUTPUT

On success: `svchost_update.exe` (~10.8 MB with embedded assets, statically linked)

---

## 6. RUN (INSIDE VM ONLY!)

1. **Create a Windows 10/11 VM** (VirtualBox, VMware, Hyper-V)
   - Disable shared folders / clipboard
   - Take a **snapshot** before running
2. Copy `svchost_update.exe` into the VM
3. Run it (double-click or `.\svchost_update.exe`)

### What Happens
- Fullscreen creepy face (jittering, color flashes)
- Nuclear siren loops at full volume
- Task Manager killed every 100 ms
- Explorer restarts if killed
- Mouse/keyboard blocked instantly
- Power button flashes red + beep (blocks shutdown)
- `%TEMP%` cleared, desktop icons hidden
- Persistence: copies itself to Startup + Run key

### How to Stop (in VM)
- **Ctrl+Alt+Del** → Task Manager (race condition: you have ~100 ms)
- Or: Power off VM from hypervisor (Host key: Right Ctrl in VirtualBox)
- Or: Type password `michalmasluchtocwel` in hidden console

### Cleanup (Revert VM Snapshot)
Just revert to the snapshot you took before running.

---

## 7. TROUBLESHOOTING

| Error | Fix |
|-------|-----|
| `g++: command not found` | Add MinGW `bin` to PATH, restart terminal |
| `fatal error: gdiplus.h: No such file` | Use MSVC or ensure MinGW has gdiplus |
| `ld: cannot find -lgdiplus` | Link order matters; put `-lgdiplus` last |
| `Unresolved external: GdiplusStartup` | Add `gdiplus.lib` (MSVC) or `-lgdiplus` (MinGW) |
| `creepy_face_data not found` | Run `python scripts/convert_assets.py` first |
| Exe crashes on start | No VM detection — it should run normally |
| Audio doesn't play | Ensure `nuclear_siren.wav` is valid PCM WAV |

---

## 8. CUSTOMIZATION

Edit `src/virus.cpp` before building:
- `PASSWORD` — exit password (`michalmasluchtocwel`)
- `KILL_INTERVAL` — TaskMgr kill interval (ms)
- `BLOCK_DELAY` — input block delay (ms)
- `VOLUME_RAMP_MS` — volume ramp time (ms, 0 = instant)
- Image jitter: `rand() % 21` → range -10..+10
- Color flash interval: `2000` ms in `VisualLoopThread`

---

## 9. ANTIVIRUS / EVASION NOTES

Reduces AV triggering; **not** claiming undetectable. Core malicious behavior in .exe is inherently flagged by behavioral engines.

- **No static imports for virus APIs** — `BlockInput`, `TerminateProcess`, `CreateToolhelp32Snapshot`, `OpenProcess`, `CreateProcessW`, `RegSetValueExW`, `CopyFileW`, `DeleteFileW`, `mciSendStringW`, `SHGetFolderPathW`, etc. resolved dynamically
- **Dynamic API resolution** — PEB module walking + ROL5 hash export lookup; `LoadLibraryW`/`GetProcAddress` found via PEB
- **GDI+ loaded dynamically** — not linked; only needed `Gdip*` entries resolved at runtime
- **No CRT junk added**; stripped (`-s`/`/GS-`/`--strip-all`), `/OPT:REF /OPT:ICF`, gc-sections, ASLR/DEP
- **constexpr XOR string encryption** — compile-time key (`XOR_KEY`), strings decrypted at runtime
- **Embedded VERSIONINFO + application manifest**; optional self-sign (`signtool` + `sign_cert.pfx`)
- **UPX packing** — `--best --ultra-brk`
- **Anti-debug / anti-sandbox** — `IsDebuggerPresent`, PEB `BeingDebugged`, `NtQueryInformationProcess`, timing, hardware; **no anti-VM**
- **Process tree impersonation**; named `svchost_update.exe`
- **Clean .exe + generated `.bat` in `shell:startup`** — extra behaviors (persistence, hide icons, fake browser, clear temp, explorer restart) emitted to a `.bat`, not compiled
- For research: submit to VirusTotal to see detection rates

---

## 10. LEARNING RESOURCES

- Win32 API: https://learn.microsoft.com/en-us/windows/win32/apiindex/
- GDI+: https://learn.microsoft.com/en-us/windows/win32/gdiplus/
- MCI Audio: https://learn.microsoft.com/en-us/windows/win32/multimedia/mci
- Process Toolhelp: https://learn.microsoft.com/en-us/windows/win32/api/tlhelp32/
- Registry: https://learn.microsoft.com/en-us/windows/win32/sysinfo/registry

---

**Remember: With great power comes great responsibility. Use this knowledge to defend, not attack.**