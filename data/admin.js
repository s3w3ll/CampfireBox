// The grown-ups' console. Talks to /api/admin/*, with the session token in an
// X-Admin-Token header (src/admin.h says why that isn't a cookie). Names go in
// with textContent, never innerHTML, so a camp name can't inject markup here.

const $ = (id) => document.getElementById(id);
const POLL_MS = 3000;
const CONFIRM_MS = 4000;

let token = loadToken();
let lastState = null;
let pollTimer = 0;
let generation = 0;            // so an older refresh can't schedule over a newer one
let armedMac = '';             // a "send away" waiting for its second tap...
let armedUntil = 0;            // ...until this time
let unlockTimer = 0;

// sessionStorage: survives a reload, gone when the tab closes - a sensible
// default for a phone that gets passed round. Can throw in private browsing.
function loadToken() {
  try { return sessionStorage.getItem('adminToken') || ''; } catch (e) { return ''; }
}
function saveToken(t) {
  token = t;
  try {
    if (t) sessionStorage.setItem('adminToken', t);
    else sessionStorage.removeItem('adminToken');
  } catch (e) { /* the session just won't survive a reload */ }
}

const seconds = (ms) => {
  const s = Math.ceil(ms / 1000);
  return s >= 90 ? `${Math.ceil(s / 60)} min` : `${s} s`;
};

// Errors from the 3-second poll clear themselves once the box answers again.
// Errors from something the grown-up did must not: the next poll would wipe
// them before anyone had read them.
let errorFromPoll = false;

function say(text) {
  $('status').textContent = text;
  $('error').textContent = '';
  errorFromPoll = false;
}
function fail(err, fromPoll = false) {
  if (err.signedOut) return;
  $('error').textContent = err.message;
  errorFromPoll = fromPoll;
}

async function api(path, fields, method = 'POST') {
  const options = { method, headers: { 'X-Admin-Token': token } };
  if (fields) options.body = new URLSearchParams(fields);
  let res;
  try {
    res = await fetch(`/api/admin/${path}`, options);
  } catch (e) {
    throw new Error("Can't reach the box - are you on its Wi-Fi?");
  }
  const body = await res.json().catch(() => ({}));
  if (res.status === 401) {
    showSignIn(body.error || 'Signed out');
    throw Object.assign(new Error(body.error || 'Signed out'), { signedOut: true });
  }
  if (!res.ok) throw new Error(body.error || `The box said no (${res.status})`);
  return body;
}

// ---------- signing in ----------

function showSignIn(message) {
  saveToken('');
  clearTimeout(pollTimer);
  lastState = null;
  $('console').hidden = true;
  $('signin').hidden = false;
  $('signin-error').textContent = message || '';
}

function showConsole() {
  $('signin').hidden = true;
  $('console').hidden = false;
  say('');
  refresh();
}

// After too many wrong guesses the box won't listen for a while: count it down
// on the button rather than letting someone tap at a door that's shut.
function waitBeforeRetry(ms) {
  const button = $('signin-btn');
  const until = Date.now() + ms;
  clearInterval(unlockTimer);
  const tick = () => {
    const left = until - Date.now();
    if (left <= 0) {
      clearInterval(unlockTimer);
      button.disabled = false;
      button.textContent = 'Unlock';
      return;
    }
    button.disabled = true;
    button.textContent = `Wait ${seconds(left)}`;
  };
  tick();
  unlockTimer = setInterval(tick, 500);
}

$('signin-form').addEventListener('submit', async (event) => {
  event.preventDefault();
  const button = $('signin-btn');
  if (button.disabled) return;
  button.disabled = true;
  $('signin-error').textContent = '';
  let waitMs = 0;
  try {
    const res = await fetch('/api/admin/login', {
      method: 'POST',
      body: new URLSearchParams({ pin: $('pin').value }),
    });
    const body = await res.json().catch(() => ({}));
    if (res.ok && body.token) {
      saveToken(body.token);
      $('pin').value = '';
      showConsole();
      return;
    }
    waitMs = body.waitMs || 0;
    $('signin-error').textContent = waitMs
      ? `${body.error}. Try again in ${seconds(waitMs)}.`
      : body.error || 'Something went wrong';
    $('pin').select();
  } catch (e) {
    $('signin-error').textContent = "Can't reach the box - are you on its Wi-Fi?";
  } finally {
    if (waitMs) waitBeforeRetry(waitMs);
    else button.disabled = false;
  }
});

$('signout').addEventListener('click', async () => {
  try { await api('logout'); } catch (e) { /* signing out locally is what matters */ }
  showSignIn('');
});

// ---------- who's here ----------

function distance(rssi) {
  if (rssi >= -55) return 'right by the box';
  if (rssi >= -70) return 'nearby';
  return 'far off';
}

function tag(text, cls) {
  const span = document.createElement('span');
  span.className = `tag${cls ? ` ${cls}` : ''}`;
  span.textContent = text;
  return span;
}

function personRow(name, details, tags) {
  const li = document.createElement('li');
  li.className = 'person';
  const who = document.createElement('div');
  who.className = 'who';
  const n = document.createElement('div');
  n.className = name ? 'name' : 'name none';
  n.textContent = name || 'No camp name yet';
  const meta = document.createElement('div');
  meta.className = 'meta';
  meta.textContent = details;
  if (tags.length) {
    meta.append(' ');
    for (const t of tags) meta.append(t, ' ');
  }
  who.append(n, meta);
  li.append(who);
  return li;
}

function render(state) {
  lastState = state;
  const now = Date.now();
  if (now >= armedUntil) armedMac = '';

  const phones = [...state.phones].sort((a, b) => {
    if (a.you !== b.you) return a.you ? -1 : 1;           // you first
    if (!a.nick !== !b.nick) return a.nick ? -1 : 1;      // then the named
    return (a.nick || a.mac).localeCompare(b.nick || b.mac);
  });
  $('count').textContent = `${phones.length} of ${state.maxPhones} on the Wi-Fi`;

  const people = phones.map((p) => {
    const details = [p.ip || 'getting an address', distance(p.rssi)];
    if (!p.here) details.push('no Campfire page open');
    const tags = [];
    if (p.you) tags.push(tag('this phone', 'you'));
    if (p.private) tags.push(tag('private address'));
    const li = personRow(p.nick, details.join(' · '), tags);
    if (!p.you) {
      const button = document.createElement('button');
      button.type = 'button';
      button.className = 'secondary';
      const armed = armedMac === p.mac;
      button.classList.toggle('armed', armed);
      button.textContent = armed ? 'Tap again' : 'Send away';
      button.setAttribute('aria-label', armed
        ? `Tap again to send ${p.nick || 'this phone'} away`
        : `Send ${p.nick || 'this phone'} away`);
      button.addEventListener('click', () => sendAway(p));
      li.append(button);
    }
    return li;
  });
  $('people').replaceChildren(...people);

  $('blocked-wrap').hidden = state.blocked.length === 0;
  $('blocked').replaceChildren(...state.blocked.map((b) => {
    const li = personRow(b.nick, b.mac, []);
    const button = document.createElement('button');
    button.type = 'button';
    button.className = 'secondary';
    button.textContent = 'Let back';
    button.addEventListener('click', () => letBack(b));
    li.append(button);
    return li;
  }));
}

async function refresh() {
  const mine = ++generation;
  clearTimeout(pollTimer);
  try {
    const state = await api('state', null, 'GET');
    if (mine === generation) {
      render(state);
      if (errorFromPoll) {  // the box is answering again
        $('error').textContent = '';
        errorFromPoll = false;
      }
    }
  } catch (e) {
    if (mine === generation) fail(e, true);
  }
  if (mine === generation && token && document.visibilityState === 'visible') {
    pollTimer = setTimeout(refresh, POLL_MS);
  }
}

// No point asking the box every 3 s while the phone is in a pocket.
document.addEventListener('visibilitychange', () => {
  if (document.visibilityState === 'visible' && token) refresh();
  else clearTimeout(pollTimer);
});

async function sendAway(p) {
  const now = Date.now();
  if (armedMac !== p.mac || now >= armedUntil) {
    armedMac = p.mac;            // first tap: arm it, and disarm again if no second
    armedUntil = now + CONFIRM_MS;
    render(lastState);
    setTimeout(() => { if (lastState && Date.now() >= armedUntil) render(lastState); }, CONFIRM_MS + 50);
    return;
  }
  armedMac = '';
  try {
    await api('kick', { mac: p.mac });
    say(`${p.nick || 'That phone'} was sent away.`);
  } catch (e) {
    fail(e);
  }
  refresh();
}

async function letBack(b) {
  try {
    await api('unblock', { mac: b.mac });
    say(`${b.nick || 'That phone'} can join again.`);
  } catch (e) {
    fail(e);
  }
  refresh();
}

// ---------- notices and tidying up ----------

$('notice-form').addEventListener('submit', async (event) => {
  event.preventDefault();
  const text = $('notice').value.trim();
  if (!text) return;
  try {
    await api('announce', { text });
    $('notice').value = '';
    say('Posted to the chat.');
  } catch (e) {
    fail(e);
  }
});

// Tap twice to do it: the first tap only arms the button for a few seconds.
function twoTaps(button, run) {
  const label = button.textContent;
  let disarm = 0;
  button.addEventListener('click', async () => {
    if (!button.classList.contains('armed')) {
      button.classList.add('armed');
      button.textContent = button.dataset.confirm;
      disarm = setTimeout(() => {
        button.classList.remove('armed');
        button.textContent = label;
      }, CONFIRM_MS);
      return;
    }
    clearTimeout(disarm);
    button.classList.remove('armed');
    button.textContent = label;
    try {
      await run();
    } catch (e) {
      fail(e);
    }
  });
}

twoTaps($('clear-chat'), async () => {
  await api('clear-chat');
  say('The chat is clear.');
});
twoTaps($('wipe-board'), async () => {
  await api('wipe-board');
  say('The pixel board is blank.');
});

if (token) showConsole();
else $('pin').focus();
