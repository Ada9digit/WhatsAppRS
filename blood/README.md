# WhatsAppRS in Blood

`WhatsAppRS-Blood` opens WhatsApp Web in its own window, with a separate profile per account. It is a plain wrapper: it starts Microsoft Edge (or Chrome/Chromium) in app mode (`--app=https://web.whatsapp.com/`) with a private data folder. No extension, no injected script, no messages read or stored.

```
WhatsAppRS-Blood                       start (default account)
WhatsAppRS-Blood --profile "Account 2" start another account (own sign-in)
WhatsAppRS-Blood update                check for a newer build and install it (SHA-256 checked)
WhatsAppRS-Blood version               commit this build comes from
```

**Install (Windows), Command Prompt:**

```cmd
mkdir %USERPROFILE%\WhatsAppRS & cd /d %USERPROFILE%\WhatsAppRS & curl.exe -L -O https://raw.githubusercontent.com/Ada9digit/WhatsAppRS/main/blood/bin/WhatsAppRS-Blood.exe & WhatsAppRS-Blood.exe
```

Linux and macOS: take `WhatsAppRS-Blood-linux-x86_64` or `WhatsAppRS-Blood-macos-arm64` from `blood/bin/`, `chmod +x`, run.

Data lives in `%LOCALAPPDATA%\WhatsAppRS\edge-<account>` (Linux `~/.local/share/WhatsAppRS`, macOS `~/Library/Application Support/WhatsAppRS`), separate from the Rust version.

Not in this version (the Rust app in `app/` still has them): privacy blur, call helpers, always on top and slide to the side, native menu. Those need script injection and window control that a plain wrapper does not have.

Also here: the portable logic (navigation policy, profiles, download names, dock geometry, update info) with tests: `cd blood && blood test`. Build: `blood build` (Blood 0.0.23).
