// Campfire Box front end - join flow + hub.
// Names are always inserted with textContent, never innerHTML.

const $ = (id) => document.getElementById(id);
let hubSocket = null;

// Already opened from the home screen icon? (Android/desktop, then iPhone.)
const standalone = matchMedia('(display-mode: standalone)').matches || navigator.standalone === true;

// How many times this browser has opened the hub (0 the very first time).
function countVisit() {
  try {
    const n = Number(localStorage.getItem('visits')) || 0;
    localStorage.setItem('visits', String(n + 1));
    return n;
  } catch {
    return 0;  // storage blocked (private mode, some pop-ups): treat as first visit
  }
}

// Should the hub show the "Put Campfire on your home screen" tip?
//   standalone  - already opened from the home screen icon
//   justJoined  - just picked a name, so probably still inside the OS's
//                 sign-in pop-up, which has no Share / menu button at all
//   visits      - earlier visits to the hub from this browser
function shouldShowHomeTip({ standalone, justJoined, visits }) {
  // TODO(you): when is the tip worth the space? (about 3-6 lines)
  // Placeholder: whenever it could work.
  void visits;
  return !standalone && !justJoined;
}

function show(view) {
  $('loading').hidden = true;
  $('join').hidden = view !== 'join';
  $('hub').hidden = view !== 'hub';
}

function enterHub(me, justJoined) {
  $('me').textContent = me.nick;
  const n = me.guests;
  $('guests').textContent = n === 1 ? "You're the only one here so far."
                                     : `${n} phones around the fire.`;
  const link = $('portal-link');
  link.textContent = location.host;
  // Only worth saying right after joining - that's when the OS pop-up is open.
  $('popup-hint').hidden = !justJoined;
  $('home-tip').hidden = !shouldShowHomeTip({ standalone, justJoined, visits: countVisit() });
  show('hub');
  // Stay connected while on the hub too, so shout-outs and rings reach you here.
  if (!hubSocket) hubSocket = connectHub({ subs: [], onMessage: () => {} });
}

async function getMe() {
  const res = await fetch('/api/me', { cache: 'no-store' });
  return res.json();
}

async function init() {
  try {
    const me = await getMe();
    if (me.nick) enterHub(me, false);
    else show('join');
  } catch {
    show('join');
  }
}

$('join-form').addEventListener('submit', async (event) => {
  event.preventDefault();
  const error = $('join-error');
  const button = event.target.querySelector('button');
  error.textContent = '';
  button.disabled = true;
  try {
    const res = await fetch('/api/join', {
      method: 'POST',
      body: new URLSearchParams({ nick: $('nick').value }),
    });
    const data = await res.json();
    if (!res.ok) {
      error.textContent = data.error || 'Something went wrong - try again.';
      return;
    }
    enterHub(await getMe(), true);
  } catch {
    error.textContent = "Can't reach the Campfire Box - are you still on its Wi-Fi?";
  } finally {
    button.disabled = false;
  }
});

init();
