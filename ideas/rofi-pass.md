# Ideas from rofi-pass

Checked against the source: rofi-pass master, commit 37c4c86
(2026-06-16 push was 2024-06-16; tree read 2026-12-19), read 2026-12-19.
The README's first line is "This script is unmaintained".

## What it is

- **Project:** rofi-pass, by Rasmus Steinke (carnager)
  (<https://github.com/carnager/rofi-pass>).
- **Language and licence (verified):** Bash, GPL-3.0-only in effect:
  top-level `LICENSE` is the GPLv3 text and the CSV records
  GPL-3.0-only; no "or later" grant was found in the script header,
  so the CSV flag stands unresolved in the strict sense — treat as
  GPL-3.0 and do not copy code without checking the header.
- **Scope:** one Bash script driving `rofi -dmenu` over a pass store:
  pick, copy or autotype fields, bookmarks mode, OTP via pass-otp.

## Ideas worth taking

- **Field-level autotype sequences in the entry itself.** consider.
  Entries can carry `autotype: user :tab pass` (and `:enter`,
  `:space`, `:otp`) inside the encrypted file (`default_autotype`,
  `AUTOTYPE_field` in `rofi-pass`). The fill recipe travels with the
  secret and needs no per-site database. Delivery/typing is Fred's
  open question; the in-entry recipe format is the transferable idea.
- **Bookmarks mode: pinned short list over the whole store.**
  consider (P07 picker). A separate frequently-used list plus the
  full tree behind one keypress (`rofi_exit` 19 = switch mode). A
  tam-pane picker should offer recents/pins without hiding the store.
- **Clipboard backend selected explicitly, Wayland-native option.**
  adopt (P04/P09 principle). `ROFI_PASS_CLIPBOARD_BACKEND` accepts
  `wl-copy` alongside `xclip` (`_clip_in_primary` etc.), and invalid
  values fall back loudly to stderr. Any tam-ring clipboard path must
  be `wl-copy`-first on Tamlinux, never xclip-assumed.
- **Timed clipboard clear that re-checks ownership.** consider (P06).
  After `$clip_clear` seconds it blanks the clipboard via a background
  `(sleep; printf '' | clip; notify-send)` — crude, but the intent
  (our text only, then gone, and say so) is right.
- **OTP read from the entry, via pass-otp conventions.** consider
  (P04 app-password accounts). `otp:`/`otpauth://` lines in the entry
  are parsed in place; no separate TOTP database.

## Things to avoid

- **`xdotool type` as the default typing backend.** The script's
  default `backend=xdotool` is X11-only; on Wayland it silently
  needs `wtype`, and both need the target window focused first.
  tam-ring must design Wayland typing/clipboard explicitly, not
  inherit an X11 default (research file, password managers).
- **A 400-line unmaintained Bash script as a product.** Dead upstream
  is a trust fact: export/interop outlives the picker.
- **Background subshells holding secrets** for the timed clear;
  the plaintext sits in a delayed pipeline. A C implementation
  should hold it in a wiped buffer (P06 wiping audit).

## Where to look

- `rofi-pass`: `_do_type_*` (120ff), `_clip_*` (103ff), autotype
  parsing, bookmarks mode (419ff), OTP handling (317ff).
- `README.md`: entry format, autotype grammar, unmaintained notice.
