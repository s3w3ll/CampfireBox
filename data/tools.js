// Timers & polls. The box owns the truth; timers arrive as "ms left" and
// this page counts down by itself, so nothing needs to tick over Wi-Fi.

const $ = (id) => document.getElementById(id);
const MAX_OPTIONS = 6;

let hub = null;
let timers = [];  // from the box, plus endAt = this phone's clock when it goes off
let errorTimer = 0;

function send(msg) {
  return Boolean(hub && hub.send(msg));
}

function showError(text) {
  $('error').textContent = text;
  clearTimeout(errorTimer);
  errorTimer = setTimeout(() => { $('error').textContent = ''; }, 5000);
}

function el(tag, className, text) {
  const e = document.createElement(tag);
  if (className) e.className = className;
  if (text !== undefined) e.textContent = text;  // user text only via textContent
  return e;
}

function button(label, onClick, className = 'secondary') {
  const b = el('button', className, label);
  b.type = 'button';
  b.addEventListener('click', onClick);
  return b;
}

// ---------- timers ----------

function startTimer(secs) {
  const label = $('timer-label').value.trim();
  if (!label) {
    $('timer-label').focus();
    return showError('Give the timer a name first');
  }
  if (send({ t: 'tools.timer.add', label, secs: Math.round(secs) })) {
    $('timer-label').value = '';
    $('timer-mins').value = '';
  }
}

document.querySelectorAll('.durations button').forEach((b) =>
  b.addEventListener('click', () => startTimer(Number(b.dataset.secs))));

$('timer-form').addEventListener('submit', (event) => {
  event.preventDefault();
  const mins = Number($('timer-mins').value);
  if (!(mins > 0)) return showError('Pick a time, or type the minutes');
  startTimer(mins * 60);
});

function clock(ms) {
  const s = Math.ceil(ms / 1000);
  const h = Math.floor(s / 3600);
  const m = Math.floor((s % 3600) / 60);
  const sec = String(s % 60).padStart(2, '0');
  return h ? `${h}:${String(m).padStart(2, '0')}:${sec}` : `${m}:${sec}`;
}

function renderTimers() {
  const list = $('timers');
  list.replaceChildren();
  if (!timers.length) {
    list.append(el('li', 'empty muted', 'No timers running.'));
    return;
  }
  for (const t of timers) {
    const li = el('li', 'timer');
    li.dataset.id = t.id;
    const top = el('div', 'timer-top');
    top.append(el('span', 'timer-label', t.label), el('span', 'timer-left'));
    const bar = el('div', 'timer-bar');
    bar.append(el('div', 'fill'));
    const actions = el('div', 'timer-actions');
    actions.append(el('small', 'muted', `set by ${t.by}`),
      button('+1 min', () => send({ t: 'tools.timer.extend', id: t.id, secs: 60 })),
      button('Cancel', () => send({ t: 'tools.timer.cancel', id: t.id })));
    li.append(top, bar, actions);
    list.append(li);
  }
  tick();
}

// Updates only the countdown text and bars, ~4 times a second.
function tick() {
  const now = Date.now();
  for (const t of timers) {
    const li = $('timers').querySelector(`[data-id="${t.id}"]`);
    if (!li) continue;
    const left = Math.max(0, t.endAt - now);
    li.querySelector('.timer-left').textContent = left > 0 ? clock(left) : 'done!';
    li.querySelector('.fill').style.width = `${(left / t.total) * 100}%`;
  }
}
setInterval(tick, 250);

// ---------- polls ----------

function addOptionInput(value = '') {
  const box = $('poll-options');
  if (box.children.length >= MAX_OPTIONS) return;
  const input = el('input');
  input.maxLength = 40;
  input.placeholder = `Answer ${box.children.length + 1}`;
  input.autocomplete = 'off';
  input.value = value;
  input.setAttribute('aria-label', input.placeholder);
  box.append(input);
  $('add-option').hidden = box.children.length >= MAX_OPTIONS;
}

function resetPollForm() {
  $('poll-q').value = '';
  $('poll-options').replaceChildren();
  addOptionInput();
  addOptionInput();
}
resetPollForm();
$('add-option').addEventListener('click', () => addOptionInput());

$('poll-form').addEventListener('submit', (event) => {
  event.preventDefault();
  const q = $('poll-q').value.trim();
  const options = [...$('poll-options').children].map((i) => i.value.trim()).filter(Boolean);
  if (options.length < 2) return showError('A poll needs at least 2 answers');
  if (send({ t: 'tools.poll.add', q, options })) {
    resetPollForm();
    $('poll-maker').open = false;
  }
});

function renderPolls(polls) {
  const list = $('polls');
  list.replaceChildren();
  if (!polls.length) {
    list.append(el('li', 'empty muted', 'No polls yet.'));
    return;
  }
  // Open polls first, newest first within each group.
  const sorted = [...polls].sort((a, b) => (b.open - a.open) || (b.id - a.id));
  for (const p of sorted) {
    const li = el('li', `poll${p.open ? '' : ' closed'}`);
    li.append(el('p', 'poll-q', p.q));
    const best = Math.max(...p.options.map((o) => o.votes));
    p.options.forEach((o, i) => {
      const pct = p.total ? Math.round((o.votes / p.total) * 100) : 0;
      const b = el('button', 'poll-option');
      b.type = 'button';
      b.disabled = !p.open;
      b.setAttribute('aria-pressed', String(p.mine === i));
      if (!p.open && o.votes === best && best > 0) b.classList.add('winner');
      b.style.setProperty('--pct', `${pct}%`);
      b.append(el('span', 'text', o.text), el('span', 'count', `${o.votes}`));
      b.setAttribute('aria-label', `${o.text}: ${o.votes} vote${o.votes === 1 ? '' : 's'}`);
      b.addEventListener('click', () => send({ t: 'tools.poll.vote', id: p.id, choice: i }));
      li.append(b);
    });
    const foot = el('div', 'poll-foot');
    const votes = `${p.total} vote${p.total === 1 ? '' : 's'}`;
    foot.append(el('small', 'muted', `${p.open ? 'Open' : 'Closed'} · ${votes} · asked by ${p.by}`));
    if (p.yours && p.open) foot.append(button('Close poll', () => send({ t: 'tools.poll.close', id: p.id })));
    if (p.yours && !p.open) foot.append(button('Remove', () => send({ t: 'tools.poll.remove', id: p.id })));
    li.append(foot);
    list.append(li);
  }
}

// ---------- messages from the box ----------

function onMessage(msg) {
  if (msg.t === 'tools.state') {
    const now = Date.now();
    timers = msg.timers.map((t) => ({ ...t, endAt: now + t.left }));
    renderTimers();
    renderPolls(msg.polls);
  } else if (msg.t === 'error') {
    showError(msg.msg);
  }
}

renderTimers();
renderPolls([]);

(async function start() {
  if ((await requireNick()) === null) return;
  hub = connectHub({
    subs: ['tools'],
    onMessage,
    onStatus: (up) => { $('offline').hidden = up; },
  });
})();
