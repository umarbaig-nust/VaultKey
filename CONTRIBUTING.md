# Contributing to VaultKey

Thanks for taking the time to contribute! 🎉 Bug reports, fixes, documentation, features and
security reviews are all welcome.

## Ways to contribute

- 🐛 **Report a bug**: open an issue using the *Bug report* template.
- 💡 **Suggest a feature**: open an issue using the *Feature request* template. Check the
  [Roadmap](README.md#roadmap) first.
- 📖 **Improve the docs**: typos, clearer instructions and screenshots all help.
- 🔍 **Review the security**: a second pair of eyes on the crypto and memory handling is very
  valuable. Report vulnerabilities **privately**, as described in [SECURITY.md](SECURITY.md).
- 🧑‍💻 **Send code**: pick an issue labelled `good first issue` or `help wanted`.

## Development setup

1. Install **Visual Studio 2019+** (or the Build Tools) with the *Desktop development with C++* workload.
2. Install [VeraCrypt](https://www.veracrypt.fr/) and create a **throwaway test container**.
   Never test with your real vaults.
3. Fork and clone the repository:
   ```bat
   git clone https://github.com/<your-username>/VaultKey.git
   cd VaultKey
   ```
4. Open a *Developer Command Prompt for VS* and build:
   ```bat
   build_debug.bat
   build_admin.bat
   ```
5. Use [DebugView](https://learn.microsoft.com/sysinternals/downloads/debugview) or the Visual
   Studio Output window to see `OutputDebugString` diagnostics from debug builds.

## Workflow

1. Create a branch from `main`: `git checkout -b fix/short-description` or `feat/short-description`.
2. Make focused commits. One logical change per pull request is easiest to review.
3. Make sure **both** `build.bat` and `build_admin.bat` compile with **no warnings** at `/W4`.
4. Test by hand on a throwaway container (see the checklist below).
5. Push and open a pull request that describes **what** changed and **why**.

### Commit messages

Use short, imperative subject lines, optionally with a [Conventional Commits](https://www.conventionalcommits.org/) prefix:

```
feat: add tray icon with lock status
fix: dismount vaults on WM_ENDSESSION
docs: clarify idle_minutes behaviour
```

## Coding guidelines

- **C++17** and the **Win32 API** only. Do not add third-party dependencies without discussing it
  in an issue first.
- Keep the **header-only** layout: one class per header, named after the class.
- Follow the existing style: 4-space indentation, `camelCase` methods, `trailing_` underscores
  for members, `PascalCase` types.
- Use the wide-character (`W`) Win32 APIs and `std::wstring`.
- Return `bool` for success or failure instead of throwing across Win32 callbacks.

### Rules for handling secrets (mandatory)

Any change that touches passwords or keys must follow these rules:

- Store secrets in `SecureString` or `SecureBytes`, never in a plain `std::wstring` or `std::string`.
- Wipe temporary buffers with `SecureZeroMemory` as soon as they are no longer needed.
- Never log, print, `OutputDebugString` or beep-encode secret material, even in debug builds.
- Use **Windows CNG** (`bcrypt.h`) for cryptography. Do not write your own crypto primitives.
- Generate IVs, nonces and salts with `BCryptGenRandom`. Never reuse an IV.
- Do not lower the default PBKDF2 iteration count.

## Manual test checklist

Before you submit, check what applies to your change:

- [ ] `VaultKeyAdmin.exe` creates the master salt and adds a vault
- [ ] `LCtrl+LAlt+U` → password → `Enter` unlocks (no beep)
- [ ] A wrong master password beeps
- [ ] `LCtrl+LAlt+1` mounts; `LCtrl+LAlt+Shift+1` dismounts
- [ ] `LCtrl+LAlt+D` dismounts everything
- [ ] Win + L dismounts and re-locks
- [ ] The idle timeout dismounts (set `idle_minutes=1` to test)
- [ ] Typed password characters do **not** appear in the focused window
- [ ] `LCtrl+LAlt+Q` exits cleanly with every vault dismounted

## Reporting bugs

Please include:

- Windows version and build (`winver`)
- VeraCrypt version
- Keyboard layout (especially for AltGr or non-US layouts)
- Steps to reproduce, what you expected and what happened
- **Never** include passwords or your configured `vaultkey.ini`

## Code of Conduct

By taking part you agree to follow the [Code of Conduct](CODE_OF_CONDUCT.md).

## License

By contributing, you agree that your contributions will be licensed under the [MIT License](LICENSE).
