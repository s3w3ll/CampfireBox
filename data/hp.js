// Hot potato. The box holds the fuse; this page shows who has the potato,
// lets the holder pass it, and makes the noise.

const $ = (id) => document.getElementById(id);

const HEAT_TEXT = ['', 'Warm…', 'Hot!', 'SCORCHING!'];
const TICK_MS = [0, 650, 380, 180];  // the holder's ticking speeds up with the heat

let hub = null;
let state = null;
let tickTimer = 0;
let errorTimer = 0;
let targetsKey = '';  // which buttons are showing, so a re-render doesn't eat a tap

// ---------- sound & buzz (audio unlocks on the first tap, see camp.js) ----------

function soundOn() {
  return typeof audio !== 'undefined' && audio && audio.state === 'running';
}

function blip(freq, ms, type = 'square', volume = 0.18) {
  if (!soundOn()) return;
  const t = audio.currentTime;
  const osc = audio.createOscillator();
  const gain = audio.createGain();
  osc.type = type;
  osc.frequency.value = freq;
  gain.gain.setValueAtTime(volume, t);
  gain.gain.exponentialRampToValueAtTime(0.0001, t + ms / 1000);
  osc.connect(gain).connect(audio.destination);
  osc.start(t);
  osc.stop(t + ms / 1000 + 0.02);
}

function boomSound() {
  if (!soundOn()) return;
  const len = Math.floor(audio.sampleRate * 0.8);
  const buffer = audio.createBuffer(1, len, audio.sampleRate);
  const data = buffer.getChannelData(0);
  for (let i = 0; i < len; i++) data[i] = (Math.random() * 2 - 1) * (1 - i / len) ** 3;
  const src = audio.createBufferSource();
  const filter = audio.createBiquadFilter();
  filter.type = 'lowpass';
  filter.frequency.value = 900;
  src.buffer = buffer;
  src.connect(filter).connect(audio.destination);
  src.start();
}

function buzz(pattern) {
  if (navigator.vibrate) navigator.vibrate(pattern);  // Android only; iPhones ignore it
}

// Tick while you hold it, faster as it heats up. The loop reads the current
// state each time, so heat changes take effect on the next tick.
function tick() {
  tickTimer = 0;
  const s = state;
  if (!s || s.phase !== 'live' || s.you < 0 || s.holder !== s.you) return;
  blip(s.heat >= 3 ? 1400 : 1000, 45);
  tickTimer = setTimeout(tick, TICK_MS[s.heat] || 650);
}

// ---------- rendering ----------

function showError(text) {
  $('error').textContent = text;
  clearTimeout(errorTimer);
  errorTimer = setTimeout(() => { $('error').textContent = ''; }, 4000);
}

function statusText(s, nick, me) {
  const meRow = s.players.find((p) => p.you);
  const watching = s.phase !== 'lobby' && s.phase !== 'over' && (!meRow || meRow.id < 0);
  const out = meRow && meRow.id >= 0 && !meRow.alive;
  switch (s.phase) {
    case 'lobby':
      return s.players.length < 2 ? 'Waiting for at least 2 people on this page…'
                                  : 'Everyone on this page plays. Ready?';
    case 'live':
      if (me >= 0 && s.holder === me) return "🔥 You've got the potato - pass it!";
      if (watching) return `${nick(s.holder)} has the potato. You're watching - join the next game.`;
      if (out) return `${nick(s.holder)} has the potato. You're out - cheer them on!`;
      return `${nick(s.holder)} has the potato`;
    case 'boom':
      return s.burned === me ? '💥 You got burned! Next round starting…' : `${s.note} Next round starting…`;
    case 'over':
      return s.winner === me ? '🏆 You win! Last one standing!' : s.note;
    default:
      return '';
  }
}

function renderTargets(s, holding) {
  const targets = holding ? s.players.filter((p) => p.id >= 0 && p.alive && p.here && !p.you) : [];
  const key = targets.map((p) => `${p.id}:${p.nick}`).join('|');
  $('pass').hidden = !holding;
  if (key === targetsKey) return;  // same people: keep the buttons under the finger
  targetsKey = key;
  $('targets').replaceChildren(...targets.map((p) => {
    const b = document.createElement('button');
    b.type = 'button';
    b.textContent = `🥔 → ${p.nick}`;
    b.addEventListener('click', () => {
      if (!hub) return;
      [...$('targets').children].forEach((x) => { x.disabled = true; });  // one pass per catch
      hub.send({ t: 'hp.pass', to: p.id });
    });
    return b;
  }));
}

function renderPlayers(s) {
  $('players').replaceChildren(...s.players.map((p) => {
    const li = document.createElement('li');
    li.classList.toggle('you', p.you);
    li.classList.toggle('away', !p.here);
    li.classList.toggle('out', p.id >= 0 && !p.alive && s.phase !== 'lobby');
    const name = document.createElement('span');
    name.className = 'name';
    name.textContent = p.nick + (p.you ? ' (you)' : '') + (p.here ? '' : ' · away');
    const badge = document.createElement('span');
    badge.className = 'score';
    if (p.id < 0) badge.textContent = s.phase === 'lobby' ? '' : 'watching';
    else if (s.phase === 'over' && p.id === s.winner) badge.textContent = '🏆';
    else if (s.phase === 'live' && p.id === s.holder) badge.textContent = '🥔';
    else if (!p.alive && s.phase !== 'lobby') badge.textContent = '💥 out';
    li.append(name, badge);
    return li;
  }));
}

function render(s) {
  const prev = state;
  state = s;
  const me = s.you;
  const nick = (id) => (s.players.find((p) => p.id === id) || { nick: '?' }).nick;
  const holding = s.phase === 'live' && me >= 0 && s.holder === me;
  const wasHolding = prev && prev.phase === 'live' && prev.you >= 0 && prev.holder === prev.you;

  $('status').textContent = statusText(s, nick, me);
  // Live: who passed to whom. Lobby: why the last game ended, if it ended
  // early (e.g. people walked off). Boom/over put the note in the status line.
  $('note').textContent = s.phase === 'live' || s.phase === 'lobby' ? s.note : '';

  const stage = $('stage');
  stage.dataset.heat = s.phase === 'live' ? String(s.heat) : '0';
  stage.classList.toggle('holding', holding);
  stage.classList.toggle('boom', s.phase === 'boom' || s.phase === 'over');
  $('potato').textContent = s.phase === 'over' ? '🏆' : s.phase === 'boom' ? '💥' : '🥔';
  $('heat').textContent = s.phase === 'live' ? HEAT_TEXT[s.heat] : '';

  renderTargets(s, holding);

  const between = s.phase === 'lobby' || s.phase === 'over';
  $('lobby').hidden = !between;
  $('start').textContent = s.phase === 'over' ? 'Play again' : 'Start game';
  $('start').disabled = !s.canStart;
  $('lobby-note').textContent = s.canStart ? '' : 'Needs at least 2 people on this page.';

  renderPlayers(s);

  // Moments: catching it, and the boom.
  if (holding && !wasHolding) {
    blip(660, 90, 'triangle', 0.25);
    buzz(120);
  }
  if (prev && prev.phase === 'live' && (s.phase === 'boom' || s.phase === 'over')) {
    boomSound();
    buzz(s.burned === me ? [600, 100, 600] : 250);
  }
  if (holding && !tickTimer) tick();
}

// ---------- wiring ----------

$('start').addEventListener('click', () => {
  if (hub) hub.send({ t: 'hp.start' });
});

function onMessage(msg) {
  if (msg.t === 'hp.state') {
    render(msg);
  } else if (msg.t === 'error') {
    showError(msg.msg);
    if (state) {  // a refused pass: let them try again
      targetsKey = '';
      render(state);
    }
  }
}

(async function start() {
  if ((await requireNick()) === null) return;
  hub = connectHub({
    subs: ['hp'],
    onMessage,
    onStatus: (up) => { $('offline').hidden = up; },
  });
})();
