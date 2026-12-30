// Optional browser example for the timing site's own authenticated, read-only route.
// The backend performs the mTLS "list" request. No operator credentials go here.
const route = '/integration/chost/hosts';
const delays = [0, 1000, 2000, 4000, 8000];

function pause(ms, signal) {
  signal.throwIfAborted();
  return new Promise((resolve, reject) => {
    const timer = setTimeout(() => {
      signal.removeEventListener('abort', stop);
      resolve();
    }, ms);
    function stop() {
      clearTimeout(timer);
      reject(signal.reason);
    }
    signal.addEventListener('abort', stop, {once: true});
  });
}

function retryAfterMs(value) {
  if (!value) return 0;
  const ms = /^\d+$/.test(value) ? Number(value) * 1000 : Date.parse(value) - Date.now();
  return Number.isNaN(ms) ? 0 : Math.max(0, ms);
}

function validateHost(host) {
  if (typeof host?.hostId !== 'string' || !host.hostId) throw Error('Hostkennung fehlt');
  if (host.timingUrl === null) return {hostId: host.hostId, timingUrl: null};
  const url = new URL(host.timingUrl);
  if (url.protocol !== 'https:' || !/^[a-z0-9-]+\.chosts\.silentserver\.eu$/.test(url.hostname) ||
      url.port !== '8443' || url.username || url.password || url.pathname !== '/' ||
      url.search || url.hash) throw Error('Ungültige HTTPS-Adresse');
  return {hostId: host.hostId, timingUrl: url.href};
}

async function lookup(hostId, signal) {
  let minimum = 0;
  let failure;
  for (const delay of delays) {
    signal.throwIfAborted();
    if (delay) await pause(Math.max(delay, minimum), signal);
    minimum = 0;
    let data;
    try {
      const response = await fetch(route, {
        credentials: 'same-origin', cache: 'no-store', redirect: 'error',
        signal: AbortSignal.any([signal, AbortSignal.timeout(15000)])
      });
      if (response.status === 401) throw Error('Erneut mit SilentServer anmelden');
      if ([429, 502, 503, 504].includes(response.status)) {
        minimum = retryAfterMs(response.headers.get('Retry-After'));
        failure = Object.assign(Error('Hostliste vorübergehend nicht verfügbar'), {
          status: response.status, retryAfterMs: minimum
        });
        if (minimum > 30000) throw failure;
        continue;
      }
      if (!response.ok) throw Error('Hostliste nicht verfügbar (HTTP ' + response.status + ')');
      data = await response.json();
    } catch (error) {
      signal.throwIfAborted();
      if (!(error instanceof TypeError) && error.name !== 'TimeoutError') throw error;
      failure = error;
      continue;
    }
    signal.throwIfAborted();
    if (data?.schema !== 1 || !Array.isArray(data.hosts)) throw Error('Ungültige Hostliste');
    const hosts = data.hosts.map(validateHost);
    if (hostId === undefined) return hosts;
    const selected = hosts.find(host => host.hostId === hostId);
    if (!selected) throw Error('Hostauswahl aktualisieren und Konto prüfen');
    if (selected.timingUrl) return selected.timingUrl;
    failure = Error('HTTPS-Adresse noch nicht verfügbar. Hostliste erneut abrufen.');
  }
  throw failure;
}

export async function listHosts(signal = new AbortController().signal) {
  return lookup(undefined, signal);
}

export async function timingAddress(hostId, signal = new AbortController().signal) {
  if (typeof hostId !== 'string' || !hostId) throw Error('Bitte einen C-Host auswählen');
  return lookup(hostId, signal);
}
