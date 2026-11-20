// Box health: polls /api/health and fills in the gauges.

const $ = (id) => document.getElementById(id);
const POLL_MS = 3000;

const kb = (n) => (n >= 10240 ? `${Math.round(n / 1024)} KB` : `${(n / 1024).toFixed(1)} KB`);

function bar(id, fraction, warnAbove = 0.75, badAbove = 0.9) {
  const el = $(id);
  const f = Math.max(0, Math.min(1, fraction));
  el.style.width = `${Math.round(f * 100)}%`;
  el.dataset.level = f >= badAbove ? 'bad' : f >= warnAbove ? 'warn' : '';
}

function uptime(ms) {
  const m = Math.floor(ms / 60000);
  return m >= 60 ? `${Math.floor(m / 60)} h ${m % 60} min` : `${m} min`;
}

const BANNER = {
  OK: 'All good - plenty of room.',
  TIGHT: 'Getting tight - keep an eye on it.',
  DANGER: 'Struggling - close some pages, or expect hiccups.',
};

function show(h) {
  $('banner').dataset.level = h.level;
  $('banner').textContent = BANNER[h.level] || h.level;

  $('largest').textContent = kb(h.largestBlock);
  const room = h.biggestMessage ? ` · fits the biggest message ${(h.largestBlock / h.biggestMessage).toFixed(1)}×` : '';
  $('largest-note').textContent = `lowest ${kb(h.lowestLargest)}${room}`;

  const used = 1 - h.freeBytes / Math.max(h.totalBytes, 1);
  $('free').textContent = kb(h.freeBytes);
  bar('free-bar', used);
  $('free-note').textContent = `${Math.round(used * 100)}% in use · lowest free ${kb(h.lowestFree)}`;

  $('phones').textContent = `${h.phones} / ${h.maxPhones}`;
  bar('phones-bar', h.phones / h.maxPhones, 0.8, 1);
  $('phones-note').textContent = `peak ${h.peakPhones}`;

  $('pages').textContent = `${h.pages} / ${h.connectionLimit}`;
  bar('pages-bar', h.pages / h.connectionLimit, 0.6, 0.85);
  $('pages-note').textContent = `peak ${h.peakPages} · each holds a connection`;

  $('biggest').textContent = h.biggestMessage ? kb(h.biggestMessage) : '–';
  $('dropped').textContent = h.dropped;
  $('dropped').dataset.level = h.dropped > 0 ? 'bad' : '';

  $('uptime').textContent = `Up ${uptime(h.uptimeMs)}${h.psramBytes ? ` · PSRAM ${Math.round(h.psramBytes / 1048576)} MB` : ' · no PSRAM'}`;
}

async function poll() {
  try {
    const res = await fetch('/api/health', { cache: 'no-store' });
    if (!res.ok) throw new Error(res.status);
    show(await res.json());
  } catch {
    $('banner').dataset.level = 'offline';
    $('banner').textContent = "Can't reach the box - retrying…";
  }
  setTimeout(poll, document.hidden ? POLL_MS * 5 : POLL_MS);
}

poll();
