<p align="center"><img src="assets/icon-256.png" width="128" alt="WhatsAppWeb-Blood logo"></p>

<h1 align="center">WhatsAppWeb-Blood</h1>

<p align="center"><b>WhatsApp Web as its own Windows app.<br>One private profile per account, privacy blur, a call window that behaves like picture-in-picture.<br>Written in <a href="https://github.com/anomalyco/blood">Blood</a>.</b></p>

<p align="center">
  <a href="https://github.com/Ada9digit/WhatsAppWeb-Blood/actions/workflows/blood.yml"><img src="https://github.com/Ada9digit/WhatsAppWeb-Blood/actions/workflows/blood.yml/badge.svg" alt="Build"></a>
  <img src="https://img.shields.io/badge/platform-Windows%2010%2F11-0078d4" alt="Windows 10/11">
  <img src="https://img.shields.io/badge/engine-WebView2-5e5ce6" alt="WebView2">
  <img src="https://img.shields.io/badge/license-MIT-green" alt="License MIT">
</p>

<p align="center"><img src="docs/app-window.png" width="860" alt="WhatsAppWeb-Blood with the settings menu open and chats blurred"></p>

## Why

- **A real app, not a browser tab.** Its own window, its own taskbar icon, no browser started or needed. It hosts Microsoft WebView2, the engine already in Windows.
- **Privacy at a glance.** Blur contact names and photos, images and videos, message previews, the open chat and your camera background. Hover over a blurred item to reveal it.
- **Several accounts.** Each account has its own sign-in in its own folder; open another from the menu.
- **A call window you can put anywhere.** Frameless, always on top, not snapped by Windows: drag it to any edge, even partly off the screen.
- **Follows Windows.** The title bar is dark or light like your system.
- **Small and checkable.** One program plus `WebView2Loader.dll`. Updates are checked against a SHA-256 file.

## Install (Windows 10/11)

Open **Command Prompt** (Win+R, type `cmd`) and paste this one line. It makes a `WhatsAppWeb-Blood` folder in your user folder, downloads the program and `WebView2Loader.dll` (they must stay together), and starts it:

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

## The menu

The gear at the top left of the page opens it.

| Section | What it does |
|---|---|
| **Blur** | Contact names, photos, images and videos, message previews, the open chat, camera background (applies when a call starts) |
| **Window** | Reload |
| **Calls** | The call opens in its own window. "Always on top" and "Frameless" (drag the top strip) are on by default and apply live. Camera, microphone and notifications are allowed without asking each time |
| **Accounts** | Open another account, add one, open the folder |
| **Help** | Version, check and update now |

The menu links use a `whatsappweb-blood:` link type registered for the current user (no admin needed).

## Honest notes

- **An unofficial wrapper.** Not made by, affiliated with or endorsed by WhatsApp or Meta. "WhatsApp" is their trademark.
- **It reads nothing.** A small page script (`extension/war.js`) adds the menu and the blur; it stores settings only on your computer and sends nothing anywhere.
- **No ban guarantee.** It loads the official web client and automates nothing, which keeps the risk low, but nobody can promise an account will never be restricted. Do not use it with bots or bulk-messaging tools.
- **Memory.** WhatsApp Web itself is heavy: expect roughly 0.7 to 1 GB while the window is open, most of it the page's own process. The program asks WebView2 to use less while the window is minimized.
- **Downloads** go to the default Windows Downloads folder; there is no option to change it. The updater replaces only the program, not `WebView2Loader.dll` (re-run the install line if it ever changes).
- **Pre-alpha toolchain.** Blood 0.0.23 is pre-alpha; the program works around its gaps with a small C file (`wv2.c`) for the window.

## Coming from an older version

Older builds started a browser and wrote a browser extension and helper scripts. They are not needed now. Close the program, then delete `extension`, `extension-*`, `*.ps1`, `helper.ver` and `top-error.txt` in `%LOCALAPPDATA%\WhatsAppWeb-Blood`, and any old test folders with the program. Keep the `edge-*` folders: they hold your WhatsApp sign-in. If you once set `WA_BROWSER`, it is no longer used (remove it with `reg delete HKCU\Environment /v WA_BROWSER /f`). Starting the new program once re-registers the menu link type to its own folder.

## Build

`blood build` (Blood 0.0.23), tests with `blood test`. CI (Windows) downloads the WebView2 header and loader from the Microsoft.Web.WebView2 NuGet package, builds, puts the logo into the program, and commits the program, `WebView2Loader.dll` and an `.info` checksum file into `app/bin/`; the `update` command reads those. The earlier Rust version is in the history, last at commit `13c3e70`.

## License

MIT. See [LICENSE](LICENSE).
