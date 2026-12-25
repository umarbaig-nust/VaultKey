# Security Policy

VaultKey handles encryption passwords, so security reports are taken seriously.

## Supported versions

| Version         | Supported |
| --------------- | --------- |
| latest `main`   | ✅        |
| older releases  | ❌        |

## Reporting a vulnerability

**Please do not open a public issue for security problems.**

Report them privately through GitHub's
[**Report a vulnerability**](../../security/advisories/new) button on the *Security* tab of this repository.

Please include:

- A description of the issue and its impact
- Steps or a proof of concept to reproduce it
- The affected file or function, if known
- Any suggested fix

You can expect an acknowledgement within **7 days**. Once a fix is available, you will be credited
in the release notes unless you ask not to be.

## Scope

In scope:

- Weaknesses in key derivation, encryption or the `vaultkey.ini` format
- Secrets left in memory longer than necessary, or leaked to logs, debug output or other windows
- Keystrokes typed during password capture reaching other applications
- Vaults that stay mounted after lock, suspend, idle or exit

Out of scope (see the [Security model](README.md#security-model)):

- Attacks that need administrator rights or existing malware on the same machine
- A vault password visible in VeraCrypt's process command line during a mount, which is a known
  limitation of VeraCrypt's CLI
- Brute-forcing weak master passwords
