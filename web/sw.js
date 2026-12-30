// GitHub Pages cannot add response headers. This service worker adds the
// cross-origin isolation headers to the Infinite Mac player pages (Macintosh
// 68K, NeXTSTEP and BeOS), which lets their embedded iframes use
// SharedArrayBuffer, the bounded audio queue and the shared-memory input path
// instead of fallback mode.

function isIsolatedPlayerNavigation(url) {
  return url.pathname.endsWith("/mac/")
    || url.pathname.endsWith("/mac/index.html")
    || url.pathname.endsWith("/next/")
    || url.pathname.endsWith("/next/index.html")
    || url.pathname.endsWith("/beos/")
    || url.pathname.endsWith("/beos/index.html");
}

self.addEventListener("fetch", event => {
  if (event.request.mode !== "navigate") return;

  const url = new URL(event.request.url);
  if (!isIsolatedPlayerNavigation(url)) return;

  event.respondWith((async () => {
    const response = await fetch(event.request);
    if (!response.ok) return response;

    const headers = new Headers(response.headers);
    headers.set("Cross-Origin-Opener-Policy", "same-origin");
    headers.set("Cross-Origin-Embedder-Policy", "require-corp");

    // The fetched body has already been decoded by the browser; do not ask it
    // to decode the body a second time.
    headers.delete("Content-Encoding");
    headers.delete("Content-Length");

    return new Response(response.body, {
      status: response.status,
      statusText: response.statusText,
      headers,
    });
  })());
});
