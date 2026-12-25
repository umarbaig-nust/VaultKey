# Changelog

All notable changes to this project are documented here.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the project uses
[Semantic Versioning](https://semver.org/).

## [Unreleased]

## [1.0.0] - 2026-12-25

### Added
- Global hotkeys (Left Ctrl + Left Alt) to unlock, mount, dismount, re-lock and quit.
- Master password capture that swallows keystrokes, with a 10-second timeout.
- Up to 9 vaults with passwords encrypted using AES-256-GCM under a PBKDF2-HMAC-SHA256 key.
- `VaultKeyAdmin.exe` console tool for setting the master password and adding vaults.
- Automatic dismount and re-lock on session lock, suspend, idle timeout and exit.
- Raw Input hotkey detection, with a low-level hook as fallback.
- Single-instance guard.
