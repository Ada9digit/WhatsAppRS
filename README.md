<p align="center"><img src="assets/icon-256.png" width="128" alt="WhatsAppWeb-Blood logo"></p>

# WhatsAppWeb-Blood

**WhatsApp Web in its own window, one private profile per account. Written in [Blood](https://github.com/anomalyco/blood).**

[![Build](https://github.com/Ada9digit/WhatsAppWeb-Blood/actions/workflows/blood.yml/badge.svg)](https://github.com/Ada9digit/WhatsAppWeb-Blood/actions/workflows/blood.yml)
![License MIT](https://img.shields.io/badge/license-MIT-green)

## What this is (honestly)

- **An unofficial wrapper.** Not made by, affiliated with or endorsed by WhatsApp or Meta. "WhatsApp" is their trademark.
- **A native Windows program.** It is its own window hosting Microsoft WebView2 (the engine already in Windows 10/11); no browser is started and none is needed. A private data folder per account keeps sign-ins apart.
- **A small page script** (source in `extension/war.js`) adds the settings gear and privacy blur. It reads nothing and stores nothing outside your own computer.
- **No ban guarantee.** It loads the official web client and automates nothing, which keeps the risk low, but nobody can promise an account will never be restricted. Do not use it with bots or bulk-messaging tools.

## Install (Windows 10/11 only)

Open **Command Prompt** (Win+R, type `cmd`) and paste this one line. It makes a `WhatsAppWeb-Blood` folder in your user folder, downloads the program and `WebView2Loader.dll` (both must stay together), and starts it:

```cmd
mkdir %USERPROFILE%\WhatsAppWeb-Blood & cd /d %USERPROFILE%\WhatsAppWeb-Blood & curl.exe -L -O https://raw.githubusercontent.com/Ada9digit/WhatsAppWeb-Blood/main/app/bin/WhatsAppWeb-Blood.exe & curl.exe -L -O https://raw.githubusercontent.com/Ada9digit/WhatsAppWeb-Blood/main/app/bin/WebView2Loader.dll & WhatsAppWeb-Blood.exe
```

Needs the WebView2 Runtime (part of Windows 11 and of current Windows 10). `WhatsAppWeb-Blood.exe doctor` says what is missing. Linux and macOS are not supported.

## Use

```
WhatsAppWeb-Blood                        start (default account)
WhatsAppWeb-Blood --profile "Account 2"  start another account, with its own sign-in
WhatsAppWeb-Blood update                 check for a newer build and install it (SHA-256 checked)
WhatsAppWeb-Blood version                commit this build comes from
WhatsAppWeb-Blood doctor                 what is installed, where the data is
```

Account data lives in `%LOCALAPPDATA%\WhatsAppWeb-Blood`. To remove everything, delete that folder and the program.

## The menu (gear at the top left of the page)

- **Privacy blur:** contact names, photos, images and videos, message previews, the open chat, and the camera background (applies when a call starts). Hover over a blurred item to reveal it.
- **Calls:** the call opens in its own window: always on top (on by default), frameless with a drag strip (on by default), and optionally "Slide call window to the side" (it tucks against the nearest screen edge when the mouse leaves and slides out on hover). The switches apply live. Camera, microphone and notifications are allowed without asking each time.
- **Accounts:** open another account, add one, open the folder. **Help:** version, check and update now.
- The menu links use a `whatsappweb-blood:` link type registered for the current user (no admin needed).

## Memory and the logo

WhatsApp Web itself is heavy: expect roughly 0.7 to 1 GB in total while the window is open, most of it the page's own process. The program asks WebView2 to use less memory while the window is minimized and turns off a few Edge extras it does not need. The logo is built into the program (window, taskbar, Task Manager).

## Coming from an older version

Older builds started a browser and wrote a browser extension and helper scripts. They are not needed now. Close the program, then delete `extension`, `extension-*`, `*.ps1`, `helper.ver` and `top-error.txt` in `%LOCALAPPDATA%\WhatsAppWeb-Blood`, and any old test folders with the program. Keep the `edge-*` folders: they hold your WhatsApp sign-in. If you once set `WA_BROWSER`, it is ignored now (remove it with `reg delete HKCU\\Environment /v WA_BROWSER /f`). Starting the new program once re-registers the menu link type to its own folder.

## Not done yet

A download-folder option, and the updater does not replace `WebView2Loader.dll` (re-run the install line if it ever changes).

## Build

`blood build` (Blood 0.0.23, pre-alpha), tests with `blood test`. CI (Windows) downloads the WebView2 header and loader from the Microsoft.Web.WebView2 NuGet package, builds, and commits the program, `WebView2Loader.dll` and an `.info` checksum file into `app/bin/`; the `update` command reads those. The earlier Rust version is in the history, last at commit `13c3e70`.

## License

MIT. See [LICENSE](LICENSE).
