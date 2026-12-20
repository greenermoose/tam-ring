# Dependencies

Every library and program tam-ring uses, why, and from which version.

## Linked

    tam-ring (CLI):
      libc          POSIX.1-2008 plus explicit_bzero (glibc 2.25 or musl);
                    the only library linked dynamically
      libtam        0.31.1 or later, static (libtam.a):
                    tam_ini, tam_xdg_path, tam_install_guard, tam_fs_lock,
                    tam_fs_write_atomic, tam_fs_read, tam_exec_opts,
                    tam_fs_mkdir_p, tam_sha256, tam_b64, tam_str_cat_json

    tam-ring-polkit (graphical PolicyKit agent):
      libc, libm    dynamic
      libdbus-1     dynamic (used by libtam-dbus for system D-Bus)
      libtam        0.31.1 or later, static (libtam.a, libtam-dbus.a, libtam-keymap.a)
      tam-atom      static (libatom.a) for native Wayland overlay UI
                    (zero GTK, zero GLib, zero GIO, zero GNOME)

## Run as programs / system services

    curl                  from 0.2.0: token requests over HTTPS; any curl
                          with --config, --disable, --proto and --write-out
    gpg                   from 0.2.0: encrypting the token store (GnuPG 2,
                          with gpg-agent for unattended decryption)
    secret-tool           from 0.5.0: the Secret Service backend
    polkit-agent-helper-1 from 0.7.0: privileged PAM verification via
                          /run/polkit/agent-helper.socket (polkit 125+
                          socket activation) or direct setuid fallback

  age was considered and left out (plans/P02-token-store-mvp.md).

## Building and testing

    a C17 compiler (gcc or clang), GNU Make, pkg-config
    readelf (binutils), optional: make test uses it to check linking
    gpg and gpgconf, optional: test_gpg is skipped without them
