<p align="center"><img src="assets/icon-256.png" width="128" alt="WhatsAppWeb-Blood logo"></p>

# WhatsAppWeb-Blood

**WhatsApp Web in its own window, one private profile per account. Written in [Blood](https://github.com/anomalyco/blood).**

[![Build](https://github.com/Ada9digit/WhatsAppWeb-Blood/actions/workflows/blood.yml/badge.svg)](https://github.com/Ada9digit/WhatsAppWeb-Blood/actions/workflows/blood.yml)
![License MIT](https://img.shields.io/badge/license-MIT-green)

## What this is (honestly)

- **An unofficial wrapper.** Not made by, affiliated with or endorsed by WhatsApp or Meta. "WhatsApp" is their trademark.
- **A plain wrapper, nothing more.** The program starts Microsoft Edge (or Chrome/Chromium) in app mode (`--app=https://web.whatsapp.com/`) with a private data folder for each account. No extension, no injected script, no messages read or stored: you sign in to WhatsApp Web as usual.
- **No ban guarantee.** It loads the official web client and automates nothing, which keeps the risk low, but nobody can promise an account will never be restricted. Do not use it with bots or bulk-messaging tools.
- **Pre-alpha stack.** Blood is pre-alpha. The earlier Rust version (WebView2, privacy blur, call helpers, always on top) is in this repository's history, last at commit `13c3e70`.

## Install

### Windows

Open **Command Prompt** (Win+R, type `cmd`) and paste this one line. It makes a `WhatsAppWeb-Blood` folder in your user folder, downloads the program and starts it:

```cmd
mkdir %USERPROFILE%\WhatsAppWeb-Blood & cd /d %USERPROFILE%\WhatsAppWeb-Blood & curl.exe -L -O https://raw.githubusercontent.com/Ada9digit/WhatsAppWeb-Blood/main/app/bin/WhatsAppWeb-Blood.exe & WhatsAppWeb-Blood.exe
```

Needs Windows 10/11 and Microsoft Edge (already part of Windows).

### Linux / macOS

```sh
mkdir -p ~/WhatsAppWeb-Blood && cd ~/WhatsAppWeb-Blood
curl -L -o WhatsAppWeb-Blood https://raw.githubusercontent.com/Ada9digit/WhatsAppWeb-Blood/main/app/bin/WhatsAppWeb-Blood-linux-x86_64   # macOS (Apple Silicon): WhatsAppWeb-Blood-macos-arm64
chmod +x WhatsAppWeb-Blood && ./WhatsAppWeb-Blood
```

Needs Edge, Chrome or Chromium installed.

## Use

```
WhatsAppWeb-Blood                        start (default account)
WhatsAppWeb-Blood --profile "Account 2"  start another account, with its own sign-in
WhatsAppWeb-Blood update                 check for a newer build and install it (SHA-256 checked)
WhatsAppWeb-Blood version                commit this build comes from
```

Account data lives in `%LOCALAPPDATA%\WhatsAppWeb-Blood\edge-<account>` (Linux `~/.local/share/WhatsAppWeb-Blood`, macOS `~/Library/Application Support/WhatsAppWeb-Blood`). To remove everything, delete that folder and the program.

## Privacy features (extension for this window only)

The program writes a small Chromium extension (`extension/`, source of `ext_data.blood`) and loads it with `--load-extension` into this program's own browser profile only, so your normal browser is untouched. A gear at the bottom left of the chat list in WhatsApp Web opens the settings: blur contact names, photos, images and videos, message previews, the open chat, and the camera background for new calls. Hover over a blurred item to reveal it. Settings are remembered per account.

Needs a Chromium-based browser that still accepts `--load-extension`. If your browser build ignores it, the gear does not appear; `WhatsAppWeb-Blood.exe doctor` prints the extension folder so you can load it by hand from the browser's extensions page (developer mode, "Load unpacked").

## Supported browsers

Found automatically, in this order: Chromium family (Edge, Chrome incl. Beta/Dev/Canary, Brave, Vivaldi, Opera and Opera GX, Chromium, Yandex, Thorium), then Firefox family (Firefox, Developer Edition, Nightly, LibreWolf, Waterfox, Zen, Floorp). Anything else: set `WA_BROWSER` to the full path of its program file.

- **Chromium family:** its own app window (`--app`) with the privacy and menu extension loaded.
- **Firefox family:** a normal window with its own private profile, plus the same extension side-loaded. Release Firefox accepts only signed add-ons, so there the window opens but the gear menu and blur are missing; Developer Edition, Nightly, ESR and forks that allow unsigned add-ons load it.

## The menu (gear at the top left of the page)

On Windows the gear also lists: Calls, "Call window always on top" and "Frameless call window" (both on by default; frameless removes the title bar and you drag the top strip to move it; a small hidden PowerShell helper keeps the "WhatsApp call" window above everything); Reload; Accounts (open another account, add one, open the accounts folder); Help (version, "Check version and update now"). The program registers a `whatsappweb-blood:` link type for the current user (no admin needed) so these items can start it. The first click may ask the browser to allow opening WhatsAppWeb-Blood: tick "always allow".

## Not in this version

Always on top, slide to the side, the native menu and the call-window helpers from the Rust version. They need window control that a browser app window does not give.

## Build

`blood build` (Blood 0.0.23), tests with `blood test`. CI builds Windows, Linux and macOS on every push and commits the programs and their `.info` checksum files into `app/bin/`; the `update` command reads those.

## License

MIT. See [LICENSE](LICENSE).
