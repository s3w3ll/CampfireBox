// Draw & guess. The box runs the game; this page draws, sends strokes when
// it's your turn, and shows guesses.
//
// Coordinates on the wire are 0..1000 on both axes, whatever the screen
// size, so every phone's canvas shows the same picture.

const $ = (id) => document.getElementById(id);

const COLORS = ['#1b1512', '#f6eadf', '#e5383b', '#ff7a1a', '#ffd23f', '#2e8b57', '#3a86ff', '#7a4a2a'];
const COLOR_NAMES = ['Black', 'Eraser', 'Red', 'Orange', 'Yellow', 'Green', 'Blue', 'Brown'];
const WIDTHS = [6, 16, 40];  // in 0..1000 units
const PAPER = COLORS[1];
const SEND_EVERY_MS = 50;
const MIN_STEP = 4;          // ignore wiggles smaller than this (0..1000 units)

let hub = null;
let state = null;
let strokes = [];            // [{c, w, p:[x,y,...]}] - everything on the canvas
let color = 0;
let width = 1;
let pending = null;          // points not sent yet; starts with the last point sent
let flushTimer = 0;
let clockEndsAt = 0;
let errorTimer = 0;

const canvas = $('canvas');
const ctx = canvas.getContext('2d');

// ---------- drawing ----------

function fitCanvas() {
  const size = Math.round(canvas.clientWidth * (window.devicePixelRatio || 1));
  if (canvas.width !== size) {
    canvas.width = canvas.height = size;
    redraw();
  }
}

function drawStroke({ c, w, p }) {
  const k = canvas.width / 1000;
  ctx.strokeStyle = COLORS[c];
  ctx.fillStyle = COLORS[c];
  ctx.lineWidth = WIDTHS[w] * k;
  ctx.lineCap = 'round';
  ctx.lineJoin = 'round';
  if (p.length === 4 && p[0] === p[2] && p[1] === p[3]) {  // a tap: a dot
    ctx.beginPath();
    ctx.arc(p[0] * k, p[1] * k, (WIDTHS[w] * k) / 2, 0, Math.PI * 2);
    ctx.fill();
    return;
  }
  ctx.beginPath();
  ctx.moveTo(p[0] * k, p[1] * k);
  for (let i = 2; i < p.length; i += 2) ctx.lineTo(p[i] * k, p[i + 1] * k);
  ctx.stroke();
}

function redraw() {
  ctx.fillStyle = PAPER;
  ctx.fillRect(0, 0, canvas.width, canvas.height);
  strokes.forEach(drawStroke);
}

function clearCanvas() {
  strokes = [];
  redraw();
}

new ResizeObserver(fitCanvas).observe(canvas);

const myTurnToDraw = () => state && state.youDraw && state.phase === 'drawing';

function toUnits(event) {
  const r = canvas.getBoundingClientRect();
  const clamp = (v) => Math.max(0, Math.min(1000, Math.round(v)));
  return [clamp(((event.clientX - r.left) / r.width) * 1000),
          clamp(((event.clientY - r.top) / r.height) * 1000)];
}

function flush() {
  if (!pending || pending.length < 4) return;
  const chunk = { c: color, w: width, p: pending };
  if (hub) hub.send({ t: 'dg.line', ...chunk });
  // The next chunk starts where this one ended, so the line stays joined up.
  pending = pending.slice(-2);
}

canvas.addEventListener('pointerdown', (event) => {
  if (!myTurnToDraw()) return;
  canvas.setPointerCapture(event.pointerId);
  const [x, y] = toUnits(event);
  pending = [x, y];
  strokes.push({ c: color, w: width, p: [x, y, x, y] });
  drawStroke(strokes[strokes.length - 1]);
  flushTimer = setInterval(flush, SEND_EVERY_MS);
});

canvas.addEventListener('pointermove', (event) => {
  if (!pending) return;
  const [x, y] = toUnits(event);
  const lx = pending[pending.length - 2];
  const ly = pending[pending.length - 1];
  if (Math.hypot(x - lx, y - ly) < MIN_STEP) return;
  pending.push(x, y);
  const seg = { c: color, w: width, p: [lx, ly, x, y] };
  strokes.push(seg);
  drawStroke(seg);
  if (pending.length >= 120) flush();  // keep chunks under the box's limit
});

function endStroke() {
  if (!pending) return;
  clearInterval(flushTimer);
  if (pending.length === 2) pending.push(pending[0], pending[1]);  // a tap: send a dot
  flush();
  pending = null;
}
canvas.addEventListener('pointerup', endStroke);
canvas.addEventListener('pointercancel', endStroke);

// ---------- tools ----------

function radioButtons(container, items, onPick) {
  items.forEach((item, i) => {
    const b = document.createElement('button');
    b.type = 'button';
    b.setAttribute('role', 'radio');
    item(b, i);
    b.addEventListener('click', () => {
      onPick(i);
      [...container.children].forEach((x, j) => x.setAttribute('aria-checked', String(i === j)));
    });
    container.append(b);
  });
  container.children[0].click();
}

radioButtons($('colors'), COLORS.map((hex, i) => (b) => {
  b.className = 'swatch';
  b.style.background = hex;
  b.setAttribute('aria-label', COLOR_NAMES[i]);
}), (i) => { color = i; });

radioButtons($('widths'), WIDTHS.map((w, i) => (b) => {
  b.className = 'secondary dg-width';
  b.setAttribute('aria-label', ['Thin', 'Medium', 'Thick'][i]);
  const dot = document.createElement('span');
  dot.style.width = dot.style.height = `${[6, 12, 22][i]}px`;
  b.append(dot);
}), (i) => { width = i; });
$('widths').children[1].click();

$('clear').addEventListener('click', () => {
  clearCanvas();
  if (hub) hub.send({ t: 'dg.clear' });
});

// ---------- guessing, starting, choosing ----------

$('guess-form').addEventListener('submit', (event) => {
  event.preventDefault();
  const text = $('guess').value.trim();
  if (text && hub && hub.send({ t: 'dg.guess', text })) $('guess').value = '';
});

$('start').addEventListener('click', () => hub && hub.send({ t: 'dg.start' }));

function showError(text) {
  $('error').textContent = text;
  clearTimeout(errorTimer);
  errorTimer = setTimeout(() => { $('error').textContent = ''; }, 4000);
}

function addFeed(msg) {
  const li = document.createElement('li');
  li.className = `feed-${msg.kind}`;
  if (msg.kind === 'guess') {
    const who = document.createElement('strong');
    who.textContent = `${msg.nick}: `;
    li.append(who, msg.text);
  } else if (msg.kind === 'correct') {
    li.textContent = `✅ ${msg.nick} got it!${msg.pts ? ` +${msg.pts}` : ''}`;
  } else if (msg.kind === 'close') {
    li.textContent = `🔥 "${msg.text}" is so close!`;
  } else {
    li.textContent = msg.text;
  }
  const feed = $('feed');
  feed.prepend(li);  // newest on top, right under the canvas
  while (feed.children.length > 30) feed.lastChild.remove();
}

// ---------- rendering the state ----------

function statusText(s) {
  switch (s.phase) {
    case 'lobby':
      return s.here < 2 ? 'Waiting for at least 2 players on this page…' : 'Ready when you are!';
    case 'results': return 'Game over!';
    case 'choosing': return s.youDraw ? 'Your turn to draw - pick a word:' : `${s.drawer} is picking a word…`;
    case 'drawing':
      if (s.youDraw) return 'Draw it! No letters or numbers.';
      return s.youGuessed ? `You got it! Waiting for the others…` : `${s.drawer} is drawing - guess!`;
    case 'reveal': return 'The word was:';
    default: return '';
  }
}

// "h__ d__" -> "h _ _   d _ _" so each blank is visible.
const spaced = (hint) => hint.split(' ').map((w) => w.split('').join(' ')).join('     ');

function render(s) {
  const prevPhase = state && state.phase;
  state = s;
  if (s.phase === 'choosing' && prevPhase !== 'choosing') clearCanvas();

  $('status').textContent = statusText(s);
  const letters = s.hint ? s.hint.replace(/ /g, '').length : 0;
  $('word').textContent = s.word ? s.word.toUpperCase()
    : s.hint ? `${spaced(s.hint)}  (${letters})` : '';
  $('word').classList.toggle('reveal', s.phase === 'reveal');

  const timed = s.phase === 'choosing' || s.phase === 'drawing' || s.phase === 'reveal';
  $('clock').hidden = !timed;
  clockEndsAt = Date.now() + s.left;
  state.totalMs = s.total;

  const idle = s.phase === 'lobby' || s.phase === 'results';
  $('lobby').hidden = !idle;
  $('start').disabled = !s.canStart;
  $('start').textContent = s.phase === 'results' ? 'Play again' : 'Start game';
  $('lobby-note').textContent = s.here < 2 ? 'Get someone else to open Draw & Guess.'
    : `${s.here} players here. Everyone on this page will play.`;

  const choose = $('choose');
  choose.hidden = !(s.phase === 'choosing' && s.youDraw);
  choose.replaceChildren();
  (s.choices || []).forEach((w, i) => {
    const b = document.createElement('button');
    b.type = 'button';
    b.textContent = w;
    b.addEventListener('click', () => hub && hub.send({ t: 'dg.pick', i }));
    choose.append(b);
  });

  $('tools').hidden = !myTurnToDraw();
  canvas.classList.toggle('drawable', myTurnToDraw());
  $('guess-form').hidden = !(s.phase === 'drawing' && !s.youDraw && !s.youGuessed);

  const list = $('players');
  list.replaceChildren();
  const rows = [...s.players].sort((a, b) => b.score - a.score);
  for (const p of rows) {
    const li = document.createElement('li');
    li.className = (p.you ? 'you ' : '') + (p.here ? '' : 'away');
    const name = document.createElement('span');
    name.className = 'name';
    name.textContent = (p.drawing ? '✏️ ' : p.guessed ? '✅ ' : '') + p.nick + (p.here ? '' : ' (away)');
    const score = document.createElement('span');
    score.className = 'score';
    score.textContent = String(p.score) + (s.phase === 'reveal' && p.pts ? ` (+${p.pts})` : '');
    li.append(name, score);
    list.append(li);
  }
}

function tickClock() {
  if (state && !$('clock').hidden) {
    const left = Math.max(0, clockEndsAt - Date.now());
    $('clock-fill').style.width = `${state.totalMs ? (left / state.totalMs) * 100 : 0}%`;
  }
  requestAnimationFrame(tickClock);
}
requestAnimationFrame(tickClock);

// ---------- messages from the box ----------

function onMessage(msg) {
  switch (msg.t) {
    case 'dg.state': render(msg); break;
    case 'dg.line': strokes.push(msg); drawStroke(msg); break;
    case 'dg.clear': clearCanvas(); break;
    case 'dg.strokes': strokes = msg.s; redraw(); break;
    case 'dg.feed': addFeed(msg); break;
    case 'error': showError(msg.msg); break;
  }
}

fitCanvas();

(async function start() {
  if ((await requireNick()) === null) return;
  hub = connectHub({
    subs: ['dg'],
    onMessage,
    onStatus: (up) => { $('offline').hidden = up; },
  });
})();
