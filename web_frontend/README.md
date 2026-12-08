# Tenzo Bypass — Reseller Dashboard

React 19 + TypeScript + Vite front end for the license backend. It provides the admin
and reseller views: license management, HWID resets, bans, reseller accounts, version
control and dashboard statistics.

## Setup

```
npm install
npm run dev
```

The dev server proxies `/api` to `VITE_API_TARGET` (default `http://127.0.0.1:8000`,
which matches the backend in `../auth_api`). Override it with a `.env` file:

```
VITE_API_TARGET=http://127.0.0.1:8000
```

## Build

```
npm run build
```

Produces a static site in `dist/`.

## Deploy

- **Cloudflare Pages** — deploys `dist/` and the `functions/` directory. The function in
  `functions/api/[[path]].ts` proxies `/api/*` to `API_ORIGIN` (Pages environment
  variable), default `http://127.0.0.1:8000`.
- **Vercel** — `vercel.json` rewrites `/api/:path*` to the backend origin; update the
  `destination` to your URL.

Authentication uses the backend's web admin email and password. See
`../SECURITY-ROTATION.md` for the current values.

## Layout

- `src/api.ts` — typed API client.
- `src/tabs/` — dashboard, licenses, resellers, banned, version control.
- `src/components/` — shared inputs, modal, checkbox, select, Turnstile widget.
- `functions/api/[[path]].ts` — Cloudflare Pages API proxy.
