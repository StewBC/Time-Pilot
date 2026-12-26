// GitHub Pages cannot add response headers. This service worker adds the
// cross-origin isolation headers to the NeXTSTEP player's top-level navigation,
// which lets Infinite Mac's embedded iframe use SharedArrayBuffer and its
// bounded audio queue instead of the fallback audio path.

function isNextPlayerNavigation(url) {
  return url.pathname.endsWith("/next/")
    || url.pathname.endsWith("/next/index.html");
}

self.addEventListener("fetch", event => {
  if (event.request.mode !== "navigate") return;

  const url = new URL(event.request.url);
  if (!isNextPlayerNavigation(url)) return;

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
