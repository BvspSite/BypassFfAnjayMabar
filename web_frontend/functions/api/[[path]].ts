const DEFAULT_ORIGIN = 'http://127.0.0.1:8000'

export const onRequest: PagesFunction = async (context) => {
  const env = context.env as Record<string, string | undefined>
  const origin = (env.API_ORIGIN || DEFAULT_ORIGIN).replace(/\/+$/, '')
  const url = new URL(context.request.url)
  const target = new URL(origin)
  const targetUrl = origin + url.pathname + url.search

  const modifiedHeaders = new Headers(context.request.headers)
  modifiedHeaders.set('Host', target.host)

  const init: RequestInit = {
    method: context.request.method,
    headers: modifiedHeaders,
    redirect: 'manual',
  }

  if (context.request.method !== 'GET' && context.request.method !== 'HEAD') {
    init.body = context.request.body
  }

  return fetch(targetUrl, init)
}
