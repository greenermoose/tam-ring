# Dependencies

Every library and program tam-ring uses, why, and from which version.

## Linked

    libc      POSIX.1-2008 plus explicit_bzero (glibc 2.25 or musl);
              the only library linked dynamically
    libtam    0.15.0 or later, static (libtam.a), found by pkg-config:
              tam_ini (config), tam_xdg_path (paths),
              tam_install_guard (startup guard), tam_fs_lock and
              tam_fs_write_atomic (store), tam_fs_read, tam_exec_opts
              (gpg and curl), tam_fs_mkdir_p; later tam_sha256,
              tam_b64, tam_str_cat_json

## Run as programs

    curl         from 0.2.0: token requests over HTTPS; any curl with
                 --config, --disable, --proto and --write-out
    gpg          from 0.2.0: encrypting the token store (GnuPG 2, with
                 gpg-agent for unattended decryption)
    secret-tool  from 0.5.0: the Secret Service backend

  age was considered and left out (plans/P02-token-store-mvp.md).

## Building and testing

    a C17 compiler (gcc or clang), GNU Make, pkg-config
    readelf (binutils), optional: make test uses it to check linking
    gpg and gpgconf, optional: test_gpg is skipped without them
