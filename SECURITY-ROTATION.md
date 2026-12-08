# Security & Credential Rotation

The previous owner's credentials have been removed from the source and replaced with the
fresh values below. No old secret, hostname, webhook or private path from the earlier
build remains in this package.

## Rotated

| Item | New value | Where it lives |
| --- | --- | --- |
| Admin master secret | `8072d82bac763a364f6afc68115a2867` | `auth_api/core/security.py` (`ADMIN_MASTER_SEKRET`), mirrored as `kAdminMasterSecret` in `dll/TenzoDLL/include/rsa_aes.hpp` and `console/include/tenzobypass/crypto/rsa_aes.hpp` |
| Payload AES key | `R![P54#VY#eG*S@_SMk4b=i(]2VI]DgC` | `auth_api/core/security.py` (`PAYLOAD_AES_KEY`) |
| Legacy admin token | `1bad94bd1931bfcb107a770a15758660a7cdd2900e61f6ef` | `auth_api/server.py` (`ADMIN_SEKRET`) |
| Web admin email | `owner@example.com` | `auth_api/routers/web.py` (`WEB_ADMIN_EMAIL`) |
| Web admin password | `UW+QmKIDSiNQSUau?1u9` | `auth_api/routers/web.py` (`WEB_ADMIN_PASS`) |
| RSA-2048 key pair | regenerated | `auth_api/keys/api_private.pem`, `auth_api/keys/api_public.pem`; public key pinned in both `rsa_aes.hpp` files |

The three copies of the master secret (backend plus the two client headers) were updated
together, so they already match. The web admin credentials default to the values above
when the `WEB_ADMIN_EMAIL` / `WEB_ADMIN_PASS` environment variables are not set.

## Intentionally left unchanged

These are protocol or certificate material, not personal credentials. Changing them
without a coordinated client/device rollout would break every existing install.

| Item | Where | Why it stayed |
| --- | --- | --- |
| Game-traffic AES key and IV | `console/include/tenzobypass/config/config.hpp` (`AES_KEY`, `AES_IV`) | Part of the game protocol; every client and the proxy must agree on these |
| Embedded MITM CA (cert + private key) | `console/src/net/tls.cpp` (`kEmbeddedCaCert`, `kEmbeddedCaKey`) | The proxy's CA. Devices that already trust it keep working |
| Cert pinning hashes | `auth_api/routers/client.py` (`LOADER_CERT_HASH`), `auth_api/server.py` (`VALID_CERT_HASHES`) | Derived from the embedded CA, so they move together with it |

> The embedded CA private key is inside the source. It is only a problem if the same CA
> is still trusted on live devices you do not control. If in doubt, generate your own CA
> (see below) before shipping to end users.

## Before you go live

1. **Change the web admin password.** Set `WEB_ADMIN_EMAIL` and `WEB_ADMIN_PASS` in the
   backend environment to your own values.
2. **Set the auth host.** Edit `AUTH_HOST` (and `AUTH_LOGIN_PATH`) in
   `dll/TenzoDLL/src/auth.cpp` and `console/src/auth/auth.cpp`, then rebuild both.
3. **Rebuild the clients.** Any DLL or console binary built against the old pinned RSA
   key will be rejected by the backend. Compile fresh ones from this source.
4. **Protect the private key.** Keep `auth_api/keys/api_private.pem` off any public host;
   only the public half belongs on the clients.
5. **Rotate your own live infrastructure.** Anything that was deployed outside this
   package — the CA installed on devices, DNS records, Discord webhooks, hosting
   accounts, TLS certificates — must be rotated separately. This package cannot do that
   for you.
6. **Optional: use your own MITM CA.** Replace `kEmbeddedCaCert` and `kEmbeddedCaKey` in
   `console/src/net/tls.cpp`, rebuild the console, then recompute the CA hashes and update
   `LOADER_CERT_HASH` and `VALID_CERT_HASHES` so client validation keeps passing.
7. **Optional: rebrand.** The default Discord invite and banner art are the product's
   stock values; see `INSTRUCTIONS.md` §6 to replace them.
