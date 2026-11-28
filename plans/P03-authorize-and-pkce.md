# P03: Interactive authorization and PKCE

- **Phase:** PH03
- **Status:** not started (target version 0.3.0)
- **Versions:** 0.3.0

## Goal

Complete end-to-end browser-based OAuth2 login with PKCE and CSRF
protection.

## Versions

- **0.3.0:**
  - PKCE (`S256`) code verifier/challenge using `tam_sha256`,
    `/dev/urandom`, and URL-safe base64.
  - Cryptographic `state` parameter verification.
  - Single-shot POSIX loopback HTTP listener (`127.0.0.1` ephemeral port
    or fixed `http_listen` for `ssh -L`), clean callback page, and
    automatic socket shutdown.

## Acceptance

- Loopback callback, PKCE vector, and `state` mismatch rejection tests
  pass under ASan/UBSan.

## Dependencies

`libtam` (static) and POSIX sockets.

## Risks

- Slow or stalled browser callbacks; enforce a bounded listener timeout.

## Open points

- None.
