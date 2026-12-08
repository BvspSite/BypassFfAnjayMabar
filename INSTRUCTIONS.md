# Build & Run Instructions

Order of operations: backend first, then the dashboard, then the console and DLL.

Environment: Windows 10/11 x64, Python 3.10+, Node.js 20+, Visual Studio 2022
(Desktop C++ workload), CMake 3.20+, OpenSSL (Win64) and the VMProtect SDK.

---

## 1. Backend — `auth_api`

Python 3 / FastAPI / SQLite. This is the primary service. It creates `licenses.db`
on first start and reads the RSA key pair from `keys/`.

Install and run:

```
cd auth_api
python -m venv .venv
.venv\Scripts\activate
pip install -r requirements.txt
set WEB_ADMIN_EMAIL=owner@example.com
set WEB_ADMIN_PASS=<password from SECURITY-ROTATION.md>
uvicorn main:app --host 0.0.0.0 --port 8000
```

Notes:

- `main.py` is the entry point. It mounts four routers: `client`, `reseller`,
  `admin` and `web`.
- Default bind is `0.0.0.0:8000`. Put a TLS reverse proxy (or Cloudflare) in front
  for production; the clients expect HTTPS.
- `WEB_ADMIN_EMAIL` / `WEB_ADMIN_PASS` are read from the environment. The values in
  `routers/web.py` are fallbacks only — change them before exposing the service.
- `licenses.db` is shipped empty and is safe to delete; it is recreated on startup.
- `keys/api_private.pem` and `keys/api_public.pem` are the rotated RSA pair. The
  public key is pinned inside the clients, so `api_private.pem` must stay secret.
- `server.py` is a separate, older single-file admin API that also listens on 8000
  and exposes `/api/v1/auth/*` and `/api/v1/admin/*` with an `x-admin-token` header.
  Run it only if you need that legacy surface; the current clients use `main.py`.

Useful routes on `main.py`:

| Route | Purpose |
| --- | --- |
| `POST /api/v1/client/init` | Hand out session parameters |
| `POST /api/v1/client/login` | Client (DLL/console) login |
| `GET  /api/v1/client/pubkey` | Public key for the clients |
| `POST /api/v1/client/sync` | Offsets / config push |
| `POST /api/v1/reseller/*` | Reseller operations |
| `POST /api/v1/admin/*` | Admin operations |
| `POST /api/v1/web/login` | Dashboard login |

---

## 2. Web dashboard — `web_frontend`

React 19 + TypeScript + Vite.

Install and run (dev):

```
cd web_frontend
npm install
npm run dev
```

Dev server proxies `/api` to `VITE_API_TARGET` (default `http://127.0.0.1:8000`).
Point it elsewhere with a `.env` file:

```
VITE_API_TARGET=http://127.0.0.1:8000
```

Production build:

```
npm run build
```

`dist/` holds the static site. Two supported hosting shapes:

- Cloudflare Pages — the `functions/api/[[path]].ts` function forwards `/api/*`
  to `API_ORIGIN` (set it as a Pages environment variable / secret). Default is
  `http://127.0.0.1:8000`.
- Vercel — `vercel.json` rewrites `/api/:path*` to the API origin. Edit the
  `destination` to your backend URL.

Log in with the web admin email and password from `SECURITY-ROTATION.md`.

---

## 3. Console — `console`

C++20 / CMake. The console injects the DLL, runs the local MITM proxy and handles
client-side authentication against the backend.

Prerequisites: OpenSSL (Win64) and the VMProtect SDK. The MITM CA is embedded in
`src/net/tls.cpp`, so no certificate files are needed at runtime.

Build:

```
cd console
set VMProtectDir=C:\Program Files\VMProtect Lite
set OPENSSL_ROOT_DIR=C:\Program Files\OpenSSL-Win64
cmake -S . -B build -A x64
cmake --build build --config Release
```

Output: `build\Release\tenzobypass.exe`.

Set the auth host before building — edit `src/auth/auth.cpp`:

```cpp
#define AUTH_HOST L"your-pages-project.pages.dev"
#define AUTH_LOGIN_PATH L"/api/v1/client/login"
```

`AUTH_HOST` is the HTTPS host that fronts the backend (your Cloudflare Pages project,
or any domain that proxies `/api/*` to the backend). Place `TenzoDLL.dll` next to
`tenzobypass.exe` (or one directory above); the injector resolves it relative to the
executable. `VMProtectSDK64.dll` must also be present at runtime.

---

## 4. DLL — `dll`

C++20 / Visual Studio 2022. Open `TenzoDLL.sln` and build configuration **Release**,
platform **x64**.

The project reads two MSBuild properties for its toolchain:

```
set VMProtectDir=C:\Program Files\VMProtect Lite
set OpenSSLDir=C:\Program Files\OpenSSL-Win64
```

(Environment variables with these names are picked up automatically. You can also set
them in a `Directory.Build.props`.) It links against `libcrypto_static.lib` (OpenSSL)
and `VMProtectSDK64.lib`.

Set the auth host in `src/auth/auth.cpp` (same defines as the console):

```cpp
#define AUTH_HOST L"your-pages-project.pages.dev"
#define AUTH_LOGIN_PATH L"/api/v1/client/login"
```

Output: `TenzoDLL.dll`. The pinned RSA public key and the shared master secret live in
`include/rsa_aes.hpp`:

- `kPinnedRsaPubKey` must equal `auth_api/keys/api_public.pem`.
- `kAdminMasterSecret` must equal `ADMIN_MASTER_SEKRET` in `auth_api/core/security.py`.

If either drifts, client login fails with a signature/decrypt error.

---

## 5. Configuration reference

| Setting | File | Notes |
| --- | --- | --- |
| `WEB_ADMIN_EMAIL`, `WEB_ADMIN_PASS` | env → `auth_api/routers/web.py` | Dashboard login |
| `ADMIN_MASTER_SEKRET` | `auth_api/core/security.py` | Must match `kAdminMasterSecret` in both `rsa_aes.hpp` files |
| `PAYLOAD_AES_KEY` | `auth_api/core/security.py` | Payload encryption |
| `ADMIN_SEKRET` | `auth_api/server.py` | Legacy admin token |
| RSA key pair | `auth_api/keys/` | Public key pinned in clients |
| `AUTH_HOST`, `AUTH_LOGIN_PATH` | `dll` + `console` `auth.cpp` | Backend host and login path |
| `VITE_API_TARGET` | `web_frontend/.env` | Dev proxy target |
| `API_ORIGIN` | Cloudflare Pages env | Production proxy target |
| `VMP_ROOT` / `VMProtectDir` | `console/CMakeLists.txt`, `dll` vcxproj | VMProtect install |
| `OPENSSL_ROOT_DIR` / `OpenSSLDir` | `console/CMakeLists.txt`, `dll` vcxproj | OpenSSL install |

---

## 6. Rebranding (optional)

The product ships with its existing name and default banner art. If you want to change
them, these are the usual spots:

- Dashboard title and logo: `web_frontend/index.html`, `web_frontend/src/App.tsx`,
  `web_frontend/src/assets/`.
- Splash banner defaults and redirect link: `console/src/proxy/interceptor.cpp`.
- Client banner message: `auth_api/server.py` (`banner_msg`).
- Console window branding: `console/src/main.cpp` and the `tenzobypass` strings.

Rebuild the DLL and console after any change that touches their sources, and redeploy
the dashboard after any frontend change.
