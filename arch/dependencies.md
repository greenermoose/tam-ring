# Dependencies

Every library and program tam-ring uses, why, and from which version.

## Linked

    libc      POSIX.1-2008 plus explicit_bzero (glibc 2.25 or musl);
              the only library linked dynamically
    libtam    0.15.0 or later, static (libtam.a), found by pkg-config:
              tam_ini (config), tam_xdg_path (paths),
              tam_install_guard (startup guard); later tam_fs_lock,
              tam_fs_write_atomic, tam_exec, tam_sha256, tam_b64,
              tam_str_cat_json

## Run as programs

    none in 0.1.0
    curl         from 0.2.0: token requests over HTTPS
    gpg, age     from 0.2.0: encrypting the token store
    secret-tool  from 0.5.0: the Secret Service backend

## Building

    a C17 compiler (gcc or clang), GNU Make, pkg-config
    readelf (binutils), optional: make test uses it to check linking
