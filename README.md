# Tenzo Bypass — Source Release

Complete source package for the Tenzo Bypass system, split into four components:

| Path | Component | Stack |
| --- | --- | --- |
| `auth_api/` | License / auth backend (primary service) | Python 3, FastAPI, SQLite |
| `web_frontend/` | Reseller + admin web dashboard | React 19, TypeScript, Vite |
| `console/` | Windows console launcher / MITM proxy | C++20, CMake, OpenSSL, VMProtect |
| `dll/` | Injected client DLL (`TenzoDLL.dll`) | C++20, Visual Studio, MinHook, VMProtect |

Every component is decoupled and talks to the others over HTTPS. Read `INSTRUCTIONS.md`
for build and run steps, and `SECURITY-ROTATION.md` for the credential inventory and the
steps you must take before going live.

## Before you start

- This is a **source** package. Nothing here is prebuilt — you must compile the DLL and
  the console yourself.
- All secrets that were shipped by the previous owner have been **rotated**. The new
  values are listed in `SECURITY-ROTATION.md` and are already wired into the source.
- `auth_api/licenses.db` is a **fresh, empty** database. It is created automatically on
  first start, so you can delete it and it will be rebuilt.
- Two things were deliberately **left unchanged** because they are protocol material,
  not personal credentials: the game-traffic AES constants and the embedded MITM CA.
  See `SECURITY-ROTATION.md` for what that means for you.

## Minimum viable setup

1. Run the backend on `http://127.0.0.1:8000` (see `INSTRUCTIONS.md`).
2. Point the dashboard at that backend and log in as the web admin.
3. Compile the DLL and console, and set the auth host in both (see `INSTRUCTIONS.md`).
4. Rebuild any client binaries that were built against the old RSA key — the pinned
   public key changed, so old builds will be rejected.

## Support surface

- Backend entry point: `auth_api/main.py`
- Dashboard API base: `/api/v1/web`
- Client (DLL/console) login path: `/api/v1/client/login`
