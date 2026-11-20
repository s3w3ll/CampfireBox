// Shared pixel board. The box stores colour NUMBERS (0-15); this palette
// decides what they look like. 0 is the blank "night sky" background.

const $ = (id) => document.getElementById(id);

const PALETTE = [
  ['#1b1512', 'Night (blank)'], ['#f6eadf', 'Cream'],   ['#8a7a6d', 'Ash'],
  ['#3b2f2a', 'Charcoal'],      ['#ff3b30', 'Red'],     ['#ff7a1a', 'Ember'],
  ['#ffd23f', 'Yellow'],        ['#7bd389', 'Leaf'],    ['#2e8b57', 'Forest'],
  ['#4fd1c5', 'Teal'],          ['#3a86ff', 'Blue'],    ['#1d3557', 'Navy'],
  ['#9b5de5', 'Purple'],        ['#f15bb5', 'Pink'],    ['#c68b59', 'Sand'],
  ['#7a4a2a', 'Bark'],
];
const W = 32;
const H = 32;

const canvas = $('board');
const ctx = canvas.getContext('2d');
const image = ctx.createImageData(W, H);
const RGB = PALETTE.map(([hex]) => [1, 3, 5].map((i) => parseInt(hex.slice(i, i + 2), 16)));

let hub = null;
let live = new Uint8Array(W * H);  // what the box says the board is now
let color = 5;
let cooldownMs = 2000;
let readyAt = 0;
let undoIndex = -1;  // the pixel the box says we can take back, or -1
let replay = null;  // running time-lapse, or null
let errorTimer = 0;

// ---------- drawing ----------

function draw(pixels) {
  for (let i = 0; i < pixels.length; i++) {
    const [r, g, b] = RGB[pixels[i]];
    image.data.set([r, g, b, 255], i * 4);
  }
  ctx.putImageData(image, 0, 0);
}

function drawPixel(i, c) {
  ctx.fillStyle = PALETTE[c][0];
  ctx.fillRect(i % W, Math.floor(i / W), 1, 1);
}

const fromHex = (hex) => Uint8Array.from(hex, (ch) => parseInt(ch, 16));

// ---------- palette ----------

PALETTE.forEach(([hex, name], i) => {
  const b = document.createElement('button');
  b.type = 'button';
  b.className = 'swatch';
  b.style.background = hex;
  b.setAttribute('role', 'radio');
  b.setAttribute('aria-label', name);
  b.addEventListener('click', () => pickColor(i));
  $('palette').append(b);
});

function pickColor(i) {
  color = i;
  [...$('palette').children].forEach((b, j) => b.setAttribute('aria-checked', String(i === j)));
}
pickColor(color);

// ---------- painting & cooldown ----------

canvas.addEventListener('click', (event) => {
  if (replay) return;
  const rect = canvas.getBoundingClientRect();
  const x = Math.floor(((event.clientX - rect.left) / rect.width) * W);
  const y = Math.floor(((event.clientY - rect.top) / rect.height) * H);
  if (x < 0 || x >= W || y < 0 || y >= H) return;
  if (Date.now() < readyAt) {
    showError('Still recharging - the bar shows when you can paint again.');
    return;
  }
  const i = y * W + x;
  if (live[i] === color) return;  // already that colour: don't waste your turn
  if (hub) hub.send({ t: 'px.set', i, c: color });
});

function setUndo(index) {
  undoIndex = index ?? -1;
  $('undo').disabled = undoIndex < 0;
}

$('undo').addEventListener('click', () => {
  if (!hub || undoIndex < 0) return;
  $('undo').disabled = true;  // no double taps; the box's reply sets it again
  hub.send({ t: 'px.undo' });
});

function tickCooldown() {
  const left = Math.max(0, readyAt - Date.now());
  $('cooldown-fill').style.width = `${(1 - left / cooldownMs) * 100}%`;
  $('cooldown-text').textContent = left > 0
    ? `Next pixel in ${Math.ceil(left / 1000)}s`
    : 'Ready - pick a colour and tap the board';
  if (left > 0) requestAnimationFrame(tickCooldown);
}

function showError(text) {
  $('error').textContent = text;
  clearTimeout(errorTimer);
  errorTimer = setTimeout(() => { $('error').textContent = ''; }, 4000);
}

// ---------- time-lapse ----------

function startReplay(baseHex, logHex) {
  const frame = fromHex(baseHex);
  const changes = [];
  for (let k = 0; k + 4 <= logHex.length; k += 4) changes.push(parseInt(logHex.slice(k, k + 4), 16));
  // Aim for 3-15 seconds whatever the length, at ~60 frames per second.
  const seconds = Math.min(15, Math.max(3, changes.length / 60));
  const perFrame = Math.max(1, Math.ceil(changes.length / (seconds * 60)));

  replay = { frame, changes, next: 0, perFrame };
  $('replay').textContent = '■ Stop';
  $('activity').textContent = changes.length
    ? `Replaying ${changes.length} pixels…`
    : 'Nothing painted yet - nothing to replay.';
  draw(frame);
  requestAnimationFrame(stepReplay);
}

function stepReplay() {
  if (!replay) return;
  const { frame, changes, perFrame } = replay;
  const end = Math.min(changes.length, replay.next + perFrame);
  for (; replay.next < end; replay.next++) {
    const c = changes[replay.next];
    frame[c & 0x3ff] = c >> 10;
  }
  draw(frame);
  if (replay.next < changes.length) requestAnimationFrame(stepReplay);
  else setTimeout(stopReplay, 1200);  // linger on the finished picture
}

function stopReplay() {
  if (!replay) return;
  replay = null;
  $('replay').textContent = '▶ Time-lapse';
  draw(live);  // anything painted during the replay is already in `live`
}

$('replay').addEventListener('click', () => {
  if (replay) stopReplay();
  else if (hub) hub.send({ t: 'px.replay' });
});

// ---------- zoom & wipe vote ----------

$('zoom').addEventListener('click', () => {
  const zoomed = $('wrap').classList.toggle('zoomed');
  $('zoom').setAttribute('aria-pressed', String(zoomed));
  $('zoom').textContent = zoomed ? '🔍 Zoom out' : '🔍 Zoom';
});

let votedToWipe = false;
$('wipe').addEventListener('click', () => {
  if (hub) hub.send({ t: 'px.vote', on: !votedToWipe });
});

function showVotes({ votes, viewers, mine }) {
  votedToWipe = mine;
  $('wipe').setAttribute('aria-pressed', String(mine));
  const tally = votes ? ` (${votes}/${viewers})` : '';
  $('wipe').textContent = (mine ? '🧹 Cancel wipe vote' : '🧹 Vote to wipe') + tally;
}

// ---------- messages from the box ----------

function onMessage(msg) {
  switch (msg.t) {
    case 'px.board':
      live = fromHex(msg.pixels);
      cooldownMs = msg.cooldown;
      readyAt = Date.now() + msg.wait;
      setUndo(msg.undo);
      if (!replay) draw(live);
      tickCooldown();
      break;
    case 'px.set':
      live[msg.i] = msg.c;
      if (!replay) drawPixel(msg.i, msg.c);
      // Painted over by anyone: it's not ours to take back any more. (Our own
      // fresh pixel arrives here first; the px.wait right after re-arms Undo.)
      if (msg.i === undoIndex) setUndo(-1);
      $('activity').textContent = msg.undo ? `${msg.by} took back a pixel` : `${msg.by} painted a pixel`;
      break;
    case 'px.wait':
      readyAt = Date.now() + msg.ms;
      setUndo(msg.undo);
      tickCooldown();
      break;
    case 'px.replay':
      startReplay(msg.base, msg.log);
      break;
    case 'px.votes':
      showVotes(msg);
      break;
    case 'error':
      showError(msg.msg);
      break;
  }
}

draw(live);

(async function start() {
  if ((await requireNick()) === null) return;
  hub = connectHub({
    subs: ['px'],
    onMessage,
    onStatus: (up) => { $('offline').hidden = up; },
  });
})();
