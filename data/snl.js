// Snakes & ladders. The box rolls the die and moves the tokens; this page
// draws the board and animates each move: dice tumble, step-by-step walk,
// then the ladder climb or snake slide. Timings match snl_table.cpp.

const $ = (id) => document.getElementById(id);
const SVG = 'http://www.w3.org/2000/svg';

const TOKEN_COLORS = ['#e5383b', '#3a86ff', '#ffd23f', '#2e8b57', '#9b5de5', '#ff7a1a'];
const SNAKE_COLORS = ['#2e8b57', '#9b5de5', '#d9480f', '#3a86ff', '#c9a227', '#e5383b', '#1d7874'];
const STEP_MS = 230;
const DICE_MS = 900;
const JUMP_MS = 900;

let hub = null;
let latest = null;       // newest state from the box
let animating = false;
const moves = [];        // snl.move messages waiting to be animated
let boardDrawn = '';     // layout we've drawn, so it's only drawn once
let busyTimer = 0;
let errorTimer = 0;

// ---------- geometry ----------

// Square 1 is bottom-left; rows go back and forth ("boustrophedon").
function centerOf(n) {
  const row = Math.floor((n - 1) / 10);
  const col = row % 2 === 0 ? (n - 1) % 10 : 9 - ((n - 1) % 10);
  return [col * 100 + 50, (9 - row) * 100 + 50];
}

// Several tokens on one square sit in a little cluster.
function slotOf(n, k, count) {
  if (n === 0) return [70 + k * 80, 1045];  // the start strip under the board
  const [x, y] = centerOf(n);
  if (count === 1) return [x, y];
  const cols = count <= 2 ? 2 : 3;
  const dx = ((k % cols) - (cols - 1) / 2) * 30;
  const dy = (Math.floor(k / cols) - (Math.ceil(count / cols) - 1) / 2) * 30;
  return [x + dx, y + dy];
}

function el(name, attrs = {}, parent = null) {
  const e = document.createElementNS(SVG, name);
  for (const [k, v] of Object.entries(attrs)) e.setAttribute(k, v);
  if (parent) parent.append(e);
  return e;
}

// ---------- board ----------

function drawBoard(jumps) {
  const key = JSON.stringify(jumps);
  if (key === boardDrawn) return;
  boardDrawn = key;
  const svg = $('board');
  svg.replaceChildren();

  const squares = el('g', {}, svg);
  for (let n = 1; n <= 100; n++) {
    const [x, y] = centerOf(n);
    const dark = (Math.floor((n - 1) / 10) + n) % 2 === 0;
    el('rect', { x: x - 50, y: y - 50, width: 100, height: 100, fill: dark ? '#ead8c4' : '#f6eadf' }, squares);
    const label = el('text', { x: x - 42, y: y - 30, class: 'sq-num' }, squares);
    label.textContent = n === 100 ? '🏁 100' : n;
  }
  el('rect', { x: 0, y: 1000, width: 1000, height: 90, fill: '#2a1f18' }, svg);
  const start = el('text', { x: 985, y: 1055, class: 'start-label' }, svg);
  start.textContent = 'START → square 1';

  const art = el('g', {}, svg);
  jumps.filter(([a, b]) => b > a).forEach(([a, b]) => drawLadder(art, centerOf(a), centerOf(b)));
  jumps.filter(([a, b]) => b < a).forEach(([a, b], i) => drawSnake(art, centerOf(a), centerOf(b), SNAKE_COLORS[i % SNAKE_COLORS.length]));
  el('g', { id: 'tokens' }, svg);
}

function drawLadder(g, [x1, y1], [x2, y2]) {
  const len = Math.hypot(x2 - x1, y2 - y1);
  const nx = (-(y2 - y1) / len) * 16;  // half the ladder's width, sideways
  const ny = ((x2 - x1) / len) * 16;
  const ladder = el('g', { class: 'ladder' }, g);
  for (const s of [-1, 1]) {
    el('line', { x1: x1 + nx * s, y1: y1 + ny * s, x2: x2 + nx * s, y2: y2 + ny * s, class: 'rail' }, ladder);
  }
  const rungs = Math.max(2, Math.round(len / 45));
  for (let i = 1; i < rungs; i++) {
    const t = i / rungs;
    const cx = x1 + (x2 - x1) * t;
    const cy = y1 + (y2 - y1) * t;
    el('line', { x1: cx - nx, y1: cy - ny, x2: cx + nx, y2: cy + ny, class: 'rung' }, ladder);
  }
}

function drawSnake(g, [hx, hy], [tx, ty], color) {
  // A wiggly path from head to tail: a sine wave along the straight line.
  const len = Math.hypot(tx - hx, ty - hy);
  const px = -(ty - hy) / len;
  const py = (tx - hx) / len;
  const waves = Math.max(1.5, len / 220);
  const pts = [];
  for (let i = 0; i <= 40; i++) {
    const t = i / 40;
    const amp = 28 * Math.sin(Math.PI * t) ** 0.6;  // flatter at both ends
    const w = Math.sin(t * Math.PI * 2 * waves) * amp;
    pts.push(`${(hx + (tx - hx) * t + px * w).toFixed(1)},${(hy + (ty - hy) * t + py * w).toFixed(1)}`);
  }
  const d = `M${pts.join(' L')}`;
  const snake = el('g', { class: 'snake' }, g);
  el('path', { d, class: 'snake-edge' }, snake);
  el('path', { d, class: 'snake-body', stroke: color }, snake);
  el('path', { d, class: 'snake-stripe' }, snake);
  el('circle', { cx: hx, cy: hy, r: 22, fill: color, class: 'snake-head' }, snake);
  for (const s of [-1, 1]) {
    el('circle', { cx: hx + px * 9 * s, cy: hy + py * 9 * s, r: 5, fill: '#fff' }, snake);
    el('circle', { cx: hx + px * 9 * s, cy: hy + py * 9 * s, r: 2.5, fill: '#1b1512' }, snake);
  }
}

// ---------- tokens ----------

function tokenEl(p) {
  const layer = $('tokens');
  let t = layer.querySelector(`[data-pid="${p.pid}"]`);
  if (!t) {
    t = el('g', { class: 'token', 'data-pid': p.pid }, layer);
    el('circle', { r: 24, class: 'token-shadow', cy: 4 }, t);
    el('circle', { r: 24, fill: TOKEN_COLORS[p.color], class: 'token-body' }, t);
    const initial = el('text', { class: 'token-letter', y: 9 }, t);
    initial.textContent = [...p.name][0].toUpperCase();
  }
  return t;
}

function place(t, [x, y], small = false) {
  t.setAttribute('transform', `translate(${x} ${y}) scale(${small ? 0.75 : 1})`);
}

// Puts every token where the state says, clustering shared squares.
function layoutTokens(players) {
  const layer = $('tokens');
  if (!layer) return;
  const keep = new Set(players.map((p) => String(p.pid)));
  [...layer.children].forEach((t) => { if (!keep.has(t.dataset.pid)) t.remove(); });
  const bySquare = {};
  players.forEach((p) => { (bySquare[p.pos] = bySquare[p.pos] || []).push(p); });
  for (const group of Object.values(bySquare)) {
    group.forEach((p, k) => {
      const t = tokenEl(p);
      t.classList.remove('jumping');
      place(t, slotOf(p.pos, k, p.pos === 0 ? 1 : group.length), p.pos !== 0 && group.length > 1);
    });
  }
}

// ---------- the die ----------

const PIPS = { 1: [4], 2: [0, 8], 3: [0, 4, 8], 4: [0, 2, 6, 8], 5: [0, 2, 4, 6, 8], 6: [0, 2, 3, 5, 6, 8] };
for (let i = 0; i < 9; i++) $('die').append(document.createElement('span'));

function showDie(value) {
  [...$('die').children].forEach((pip, i) => pip.classList.toggle('on', (PIPS[value] || []).includes(i)));
}

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

// ---------- animating one move ----------

const nameOf = (pid) => (latest && latest.players.find((p) => p.pid === pid) || { name: '?' }).name;

function narrate(m) {
  const who = nameOf(m.pid);
  let text = `${who} rolled a ${m.roll}`;
  if (m.overshot) text += m.landed === m.from ? ' - too far, stays put' : ` - too far! Bounced back to ${m.landed}`;
  if (m.kind === 'ladder') text += ` - up the ladder to ${m.to}! 🪜`;
  else if (m.kind === 'snake') text += ` - SNAKE! Down to ${m.to} 🐍`;
  else if (!m.overshot) text += ` → ${m.to}`;
  if (m.won) text += ' and WINS! 🏆';
  else if (m.again) text += ' - rolled a 6, go again!';
  const li = document.createElement('li');
  li.className = m.won ? 'won' : m.kind;
  li.textContent = text;
  $('log').prepend(li);
  while ($('log').children.length > 8) $('log').lastChild.remove();
}

async function animate(m) {
  // Tumble the die, then land on the real number.
  $('die').classList.add('rolling');
  const tumbleEnd = Date.now() + DICE_MS - 150;
  while (Date.now() < tumbleEnd) {
    showDie(1 + Math.floor(Math.random() * 6));
    await sleep(90);
  }
  $('die').classList.remove('rolling');
  showDie(m.roll);
  await sleep(150);

  const player = latest && latest.players.find((p) => p.pid === m.pid);
  const t = player ? tokenEl(player) : null;
  if (t) {
    t.parentNode.append(t);  // draw on top of the others while moving
    // Walk square by square (up to 100 and back, if the roll bounced).
    const path = [];
    if (m.overshot) {
      for (let n = m.from + 1; n <= 100; n++) path.push(n);
      for (let n = 99; n >= m.landed; n--) path.push(n);
    } else {
      for (let n = m.from + 1; n <= m.landed; n++) path.push(n);
    }
    for (const n of path) {
      place(t, centerOf(n));
      await sleep(STEP_MS);
    }
    if (m.to !== m.landed) {
      t.classList.add('jumping');  // slower glide up the ladder / down the snake
      place(t, centerOf(m.to));
      await sleep(JUMP_MS);
    }
  }
  narrate(m);
}

async function runMoves() {
  if (animating) return;
  animating = true;
  render();
  while (moves.length) await animate(moves.shift());
  animating = false;
  render();
}

// ---------- the panel ----------

function showError(text) {
  $('error').textContent = text;
  clearTimeout(errorTimer);
  errorTimer = setTimeout(() => { $('error').textContent = ''; }, 4000);
}

function statusText(s, up) {
  if (s.phase === 'lobby') return s.players.length < 2 ? 'Add 2 to 6 players to start.' : 'Ready? Tap Start game.';
  if (s.phase === 'won') {
    const w = s.players.find((p) => p.pid === s.winner);
    return w ? `🏆 ${w.name} wins!` : 'Game over!';
  }
  if (!up) return '';
  return up.away && !up.mine ? `${up.name}'s turn (away - anyone can roll)` : `${up.name}'s turn`;
}

function render() {
  const s = latest;
  if (!s) return;
  drawBoard(s.jumps);
  if (!animating) layoutTokens(s.players);

  const up = s.players.find((p) => p.pid === s.turn);
  $('status').textContent = statusText(s, up);
  $('status').style.setProperty('--who', up ? TOKEN_COLORS[up.color] : 'transparent');

  const playing = s.phase === 'playing' || animating;
  $('roll-row').hidden = !playing && !s.roll;
  const roll = $('roll');
  roll.hidden = s.phase !== 'playing';
  roll.disabled = !s.mayRoll || animating || s.busy > 0;
  roll.textContent = up ? `🎲 Roll for ${up.name}` : '🎲 Roll';
  roll.style.setProperty('--who', up ? TOKEN_COLORS[up.color] : '');
  if (!animating && s.roll) showDie(s.roll);

  // Player list: colour, name, square, and a remove button for your own.
  const list = $('players');
  list.replaceChildren();
  for (const p of s.players) {
    const li = document.createElement('li');
    li.classList.toggle('up', p.pid === s.turn && s.phase === 'playing');
    const dot = document.createElement('span');
    dot.className = 'dot';
    dot.style.background = TOKEN_COLORS[p.color];
    const name = document.createElement('span');
    name.className = 'name';
    name.textContent = p.name + (p.away ? ' (away)' : '');
    const sq = document.createElement('span');
    sq.className = 'sq';
    sq.textContent = s.phase === 'lobby' ? '' : p.pos === 0 ? 'start' : `square ${p.pos}`;
    li.append(dot, name, sq);
    if (p.mine || p.away) {
      const x = document.createElement('button');
      x.type = 'button';
      x.className = 'secondary remove';
      x.textContent = '✕';
      x.setAttribute('aria-label', `Remove ${p.name}`);
      x.addEventListener('click', () => send({ t: 'snl.remove', pid: p.pid }));
      li.append(x);
    }
    list.append(li);
  }
  if (!s.players.length) {
    const li = document.createElement('li');
    li.className = 'muted';
    li.textContent = 'Nobody yet.';
    list.append(li);
  }

  $('add-form').hidden = s.phase === 'playing' || s.full;
  $('start').hidden = s.phase !== 'lobby';
  $('start').disabled = s.players.length < 2;
  $('again').hidden = s.phase !== 'won';
  $('reset').hidden = s.phase === 'playing' || !s.players.length;

  // Re-enable Roll by itself once everyone's animation has had time to finish.
  clearTimeout(busyTimer);
  if (s.busy > 0) {
    busyTimer = setTimeout(() => { latest.busy = 0; render(); }, s.busy);
  }
}

// ---------- controls ----------

function send(msg) {
  return Boolean(hub && hub.send(msg));
}

$('roll').addEventListener('click', () => {
  $('roll').disabled = true;  // no double taps; the next state re-enables it
  send({ t: 'snl.roll' });
});
$('start').addEventListener('click', () => send({ t: 'snl.start' }));
$('again').addEventListener('click', () => { $('log').replaceChildren(); send({ t: 'snl.again' }); });
$('reset').addEventListener('click', () => send({ t: 'snl.reset' }));
$('add-form').addEventListener('submit', (event) => {
  event.preventDefault();
  if (send({ t: 'snl.add', name: $('add-name').value.trim() })) $('add-name').value = '';
});

function onMessage(msg) {
  if (msg.t === 'snl.state') {
    latest = msg;
    render();
  } else if (msg.t === 'snl.move') {
    moves.push(msg);
    runMoves();
  } else if (msg.t === 'error') {
    showError(msg.msg);
    if (latest) render();
  }
}

showDie(1);

(async function start() {
  if ((await requireNick()) === null) return;
  hub = connectHub({
    subs: ['snl'],
    onMessage,
    onStatus: (up) => { $('offline').hidden = up; },
  });
})();
