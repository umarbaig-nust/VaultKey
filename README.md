<div align="center">

# 🔐 VaultKey

**Mount and dismount your VeraCrypt volumes with global hotkeys, using one master password.**

A small Windows background utility written in plain C++17 and the Win32 API.
It has no installer, no UI, no runtime dependencies and no network access.

![Platform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011-0078D6?logo=windows)
![Language](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
![Crypto](https://img.shields.io/badge/crypto-AES--256--GCM%20%2B%20PBKDF2-success)
![License](https://img.shields.io/badge/license-MIT-blue)
![Dependencies](https://img.shields.io/badge/dependencies-none-brightgreen)

</div>

---

## Table of contents

- [Why VaultKey?](#why-vaultkey)
- [Features](#features)
- [How it works](#how-it-works)
- [Hotkeys](#hotkeys)
- [Requirements](#requirements)
- [Installation](#installation)
- [Configuration](#configuration)
- [Building from source](#building-from-source)
- [Project structure](#project-structure)
- [Security model](#security-model)
- [Troubleshooting](#troubleshooting)
- [Roadmap](#roadmap)
- [Contributing](#contributing)
- [License](#license)

---

## Why VaultKey?

If you keep several [VeraCrypt](https://www.veracrypt.fr/) containers, you have to open the
VeraCrypt GUI, pick a file, pick a drive letter and type a long password every time you mount one.
You also have to remember to dismount them when you walk away.

VaultKey turns that into a few keystrokes:

1. Press **Left Ctrl + Left Alt + U**, type your master password **into thin air** (no window
   needed) and press **Enter**.
2. Press **Left Ctrl + Left Alt + 1** to mount vault 1, **+ 2** to mount vault 2, and so on.
3. Lock your PC, put it to sleep or leave it idle, and every vault is dismounted and every
   decrypted password is wiped from memory.

## Features

- ⌨️ **Global hotkeys** that work over any window, captured with Raw Input and a low-level keyboard hook.
- 🔑 **One master password** unlocks up to **9 vaults**, each with its own VeraCrypt password.
- 🛡️ **Encrypted at rest**: vault passwords are stored with **AES-256-GCM**, using a key derived from
  your master password with **PBKDF2-HMAC-SHA256** (200,000 iterations by default) and a random 16-byte salt.
- 🙈 **Invisible password entry**: keystrokes typed while unlocking are swallowed, so they never reach
  the focused application.
- 🧹 **Memory hygiene**: secrets live in fixed-size buffers that are wiped with `SecureZeroMemory`
  as soon as they are no longer needed.
- 🔒 **Automatic lock-down** on:
  - Windows session lock (Win + L)
  - System suspend / sleep
  - Configurable idle timeout (15 minutes by default)
  - Quitting the app
- ⏱️ **Capture timeout**: password entry is cancelled after 10 seconds without a keypress.
- 🪶 **Tiny footprint**: one header-only codebase, built-in Windows libraries only (`bcrypt`,
  `crypt32`, `user32`, `wtsapi32`), single-instance guard.
- 🧰 **Admin CLI** (`VaultKeyAdmin.exe`) to set the master password and register vaults.

## How it works

```
 ┌──────────────┐  hotkeys   ┌──────────────┐   jobs    ┌──────────┐   CLI args   ┌───────────────┐
 │ Raw Input /  │ ─────────► │ StateMachine │ ────────► │  Worker  │ ───────────► │ VeraCrypt.exe │
 │ Keyboard hook│            └──────┬───────┘           │ (thread) │              └───────────────┘
 └──────────────┘                   │ unlock            └────┬─────┘
                                    ▼                        │ mount info
                             ┌──────────────┐  AES-GCM  ┌────▼──────────┐
                             │ VaultRegistry│ ◄──────── │ vaultkey.ini  │
                             │ (in memory)  │  decrypt  │ (ciphertexts) │
                             └──────────────┘           └───────────────┘
```

1. **`VaultKeyAdmin.exe`** asks for a master password, derives a 256-bit key with PBKDF2, then
   encrypts each vault's VeraCrypt password with AES-256-GCM and writes the IV, ciphertext and
   authentication tag (Base64) to `vaultkey.ini`.
2. **`VaultKey.exe`** runs in the background with a hidden message window. When you unlock, it
   derives the same key, decrypts the vault passwords into memory, and discards the key.
3. Mount and dismount requests run on a **worker thread** that calls `VeraCrypt.exe` with
   `/silent /quit /cache n`, so the hotkey handler never blocks.
4. Failures, such as a wrong master password, a vault that is still locked or a mount error,
   play a **warning beep**.

## Hotkeys

All hotkeys use **Left Ctrl + Left Alt**. The right-hand keys are ignored on purpose so that
AltGr layouts keep working.

| Hotkey                         | Action                                                        |
| ------------------------------ | ------------------------------------------------------------- |
| `LCtrl` + `LAlt` + `U`         | Start typing the master password, then press `Enter` to unlock |
| `LCtrl` + `LAlt` + `1`…`9`     | Mount vault *n* (requires unlock)                             |
| `LCtrl` + `LAlt` + `Shift` + `1`…`9` | Dismount vault *n*                                      |
| `LCtrl` + `LAlt` + `D`         | Dismount **all** vaults                                       |
| `LCtrl` + `LAlt` + `L`         | Re-lock: wipe the decrypted passwords from memory             |
| `LCtrl` + `LAlt` + `Q`         | Dismount everything, wipe secrets and quit                    |

While you are typing the master password:

| Key         | Action                     |
| ----------- | -------------------------- |
| `Enter`     | Submit                     |
| `Backspace` | Delete the last character  |
| `Esc`       | Cancel                     |
| *(10 s idle)* | Cancel automatically     |

## Requirements

- Windows 10 or 11 (x64)
- [VeraCrypt](https://www.veracrypt.fr/en/Downloads.html) installed
- One or more existing VeraCrypt volumes (file containers or partitions)
- *To build:* Visual Studio 2019 or newer, or the Build Tools, with the **Desktop development with C++** workload

## Installation

1. Download `VaultKey.exe`, `VaultKeyAdmin.exe` and `vaultkey.ini` from the
   [Releases](../../releases) page, or [build them yourself](#building-from-source).
2. Put all three files in the **same folder**, for example `C:\Tools\VaultKey\`.
   Both programs read `vaultkey.ini` from the folder they are in.
3. Edit `vaultkey.ini` if VeraCrypt is not installed in the default location.
4. Run **`VaultKeyAdmin.exe`** in a console:
   ```text
   Master password: ********
   Confirm master password: ********
   Drive letter for vault 1: X
   Volume path for vault 1: D:\Secure\work.hc
   Vault password: ********
   Confirm vault password: ********
   Vault 1 saved.
   Add another vault? (y/n): n
   ```
   Run it again later to add more vaults, and enter the **same** master password each time.
5. Start **`VaultKey.exe`**. Nothing appears on screen, which is expected. Press
   `LCtrl+LAlt+U`, type your master password, press `Enter`, then press `LCtrl+LAlt+1`.

### Start automatically with Windows

Press `Win + R`, type `shell:startup`, and put a shortcut to `VaultKey.exe` in the folder that opens.

## Configuration

`vaultkey.ini` lives next to the executables:

```ini
[vault]
; Full path to VeraCrypt.exe
veracrypt=C:\Program Files\VeraCrypt\VeraCrypt.exe
; Dismount and re-lock after this many minutes of no keyboard or mouse input (0 = never)
idle_minutes=15
; Developer diagnostics: compare hook and raw-input capture counts (debug builds only)
benchmark=0

; ---- Written by VaultKeyAdmin.exe; do not edit by hand ----
[master]
salt=<base64>
iterations=200000

[vault:1]
drive=X
volume=D:\Secure\work.hc
iv=<base64>
cipher=<base64>
tag=<base64>
```

| Key            | Default                                    | Description                                   |
| -------------- | ------------------------------------------ | --------------------------------------------- |
| `veracrypt`    | `C:\Program Files\VeraCrypt\VeraCrypt.exe` | Path to the VeraCrypt executable              |
| `idle_minutes` | `15`                                       | Idle auto-lock in minutes; `0` disables it    |
| `benchmark`    | `0`                                        | Debug-only input capture benchmark            |
| `iterations`   | `200000`                                   | PBKDF2 iteration count, set when the salt is created |

> ⚠️ Vault sections must be numbered without gaps (`vault:1`, `vault:2`, …). Loading stops at the first missing number.

> ⚠️ **Never commit your configured `vaultkey.ini`.** It holds encrypted passwords that can be
> attacked offline. The repository's `.gitignore` excludes the build output folders for this reason.

## Building from source

Open a **Developer Command Prompt for VS** (or "x64 Native Tools Command Prompt") in the repository folder.

```bat
:: Main background app (release)
build.bat

:: Admin / setup console tool
build_admin.bat

:: Debug build of the main app (enables OutputDebugString diagnostics)
build_debug.bat
```

Each script is a single `cl` invocation:

```bat
cl /nologo /std:c++17 /EHsc /W4 /O2 /DUNICODE /D_UNICODE main.cpp /Fe:VaultKey.exe ^
   /link /SUBSYSTEM:WINDOWS user32.lib wtsapi32.lib bcrypt.lib crypt32.lib
```

You can also open `VaultKey.slnx` in Visual Studio and build the **x64** configuration.

## Project structure

| File                                  | Responsibility                                                       |
| ------------------------------------- | -------------------------------------------------------------------- |
| `main.cpp`                            | Entry point, single-instance mutex, config validation                |
| `vaultkey-admin.cpp`                  | Console tool: master password setup and vault registration           |
| `App.h`                               | Hidden window, message loop, lock, suspend and idle handling         |
| `StateMachine.h`                      | Hotkey dispatch and master password capture state                    |
| `KeyboardHook.h`                      | `WH_KEYBOARD_LL` hook that swallows keystrokes during password entry |
| `RawHotkeyWatcher.h`                  | Raw Input (`RIDEV_INPUTSINK`) hotkey detection while idle            |
| `KeyClassifier.h`                     | Modifier key helpers                                                 |
| `Worker.h`                            | Background job queue for mount, dismount and unlock                  |
| `VeraCrypt.h`                         | Wrapper that launches `VeraCrypt.exe` and escapes arguments          |
| `VaultRegistry.h` / `VaultEntry.h`    | Loads vault entries, decrypts and wipes passwords                    |
| `CryptoProvider.h`                    | PBKDF2 and AES-256-GCM through Windows CNG (`bcrypt`)                |
| `SecureString.h` / `SecureBytes.h`    | Buffers that wipe themselves                                         |
| `Base64.h`                            | Base64 through `CryptBinaryToString`                                 |
| `Config.h` / `IniPath.h`              | INI parsing and location                                             |
| `BenchmarkCoordinator.h`, `BenchmarkCounter.h`, `RawInputCapture.h` | Optional hook vs. raw input benchmark   |

## Security model

VaultKey is a **convenience tool**. It is not a replacement for VeraCrypt's own security, so read
this section before you rely on it.

**What it protects against**
- Someone reading `vaultkey.ini` without your master password. The passwords are AES-256-GCM
  encrypted, and tampering is detected by the GCM tag.
- Shoulder-surfing through the screen: the master password is never displayed or typed into a window.
- Forgetting to dismount: vaults are dismounted on lock, sleep, idle and exit.

**What it does *not* protect against**
- **Malware or another user with admin rights on the same machine.** A compromised OS can read
  process memory or log keystrokes regardless of what this tool does.
- **Process command-line inspection.** VeraCrypt only accepts passwords on its command line, so a
  vault password is visible in `VeraCrypt.exe`'s command line while it mounts (a few seconds) to
  processes that can query it.
- **Weak master passwords.** PBKDF2 slows brute-force attacks but cannot make a weak password
  strong. Use a long passphrase.
- **Cold-boot attacks and swap.** Secrets are wiped when no longer needed, but they are not locked
  in RAM (`VirtualLock`), so they could be paged to disk while unlocked.

**Antivirus note:** VaultKey installs a low-level keyboard hook, which is the same technique
keyloggers use. Some antivirus products may flag it heuristically. The full source is here for
you to audit and build yourself.

Found a vulnerability? Please follow [SECURITY.md](SECURITY.md) instead of opening a public issue.

## Troubleshooting

| Symptom                                       | Fix                                                                                          |
| --------------------------------------------- | -------------------------------------------------------------------------------------------- |
| *"Check vaultkey.ini: VeraCrypt path is missing."* | Set `veracrypt=` to the correct path of `VeraCrypt.exe`.                                 |
| Nothing happens when I press a hotkey          | Use the **left** Ctrl and Alt keys. Check that `VaultKey.exe` is running in Task Manager.   |
| Beep after unlocking                           | Wrong master password, or no vaults are registered.                                         |
| Beep after mounting                            | Vault not unlocked yet, drive letter already in use, wrong path, or wrong vault password.   |
| Hotkeys don't work in an elevated (admin) window | Windows blocks hooks from non-elevated processes into elevated ones. Run VaultKey as admin as well. |
| Launching it a second time does nothing        | Expected: only one instance can run.                                                        |

## Roadmap

Ideas are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md).

- [ ] System tray icon showing locked/unlocked status
- [ ] Toast notifications instead of beeps
- [ ] Configurable hotkey combinations
- [ ] Remove or re-key vaults from `VaultKeyAdmin`
- [ ] `VirtualLock` for secret buffers
- [ ] Keyfile and PIM support
- [ ] Mount partitions and devices by volume GUID
- [ ] Unit tests for the crypto and INI round-trip

## Contributing

Contributions are welcome: bug reports, documentation, features and security reviews.
Please read [CONTRIBUTING.md](CONTRIBUTING.md) and the [Code of Conduct](CODE_OF_CONDUCT.md) first.

If VaultKey saves you time, please ⭐ **star the repository** so others can find it.

## License

Released under the [MIT License](LICENSE).

VaultKey is an independent project. It is not affiliated with or endorsed by the VeraCrypt
project or IDRIX. *VeraCrypt* is a trademark of its respective owners.
