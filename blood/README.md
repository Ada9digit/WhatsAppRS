# WhatsAppRS portable logic in Blood (experimental)

A port of the pure functions of `app/src/main.rs` and `app/src/updater.rs` to [Blood](https://github.com/anomalyco/blood) 0.0.23 (pre-alpha, not for production). The Rust app is unchanged and remains the real program.

Ported (the updater info parser also accepts 64-hex commits, as the Rust one does): `http_host`, `stays_in_app`, `clean_profile`, `parse_profiles`, `next_profile_name`, `profile_from_args`, `parse_notify`, `unique_path` (name-only), `dock_positions`, `slide_step`, `parse_info`, `decide`. Tests in `core_tests.blood` mirror the Rust unit tests.

Not ported: the window and menus (`wry`, `tao`, `muda`, WebView2), notifications, call helpers, settings storage, the updater's download and file replace, and the injected JavaScript. These need native window and WebView bindings that Blood does not provide.

```
cd blood && blood test    # 7 tests
```
