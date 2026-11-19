// Shared by every Campfire Box page: the WebSocket to the box, the
// "have you picked a name?" check, and the alert pop-up.

// Opens /ws, says hello with the topics this page wants (and the phone's
// clock, which the box borrows), and reconnects with back-off if the
// connection drops - e.g. walking to the edge of the hotspot's range.
function connectHub({ subs, onMessage, onStatus = () => {} }) {
  let ws = null;
  let retries = 0;

  function open() {
    ws = new WebSocket(`ws://${location.host}/ws`);
    ws.onopen = () => {
      retries = 0;
      ws.send(JSON.stringify({ t: 'hello', subs, now: Date.now() }));
      onStatus(true);
    };
    ws.onmessage = (event) => {
      const msg = JSON.parse(event.data);
      if (msg.t === 'alert') showAlert(msg);  // shout-outs, rings, timers: on every page
      else onMessage(msg);
    };
    ws.onclose = () => {
      onStatus(false);
      setTimeout(open, Math.min(5000, 500 * 2 ** retries++));
    };
  }
  open();

  return {
    // Returns false if the message couldn't be sent (not connected).
    send(msg) {
      if (!ws || ws.readyState !== WebSocket.OPEN) return false;
      ws.send(JSON.stringify(msg));
      return true;
    },
  };
}

// Resolves to the player's nickname. Sends them to the join page if they
// haven't picked one. Resolves to '' if the box can't be reached right now.
async function requireNick() {
  try {
    const me = await (await fetch('/api/me', { cache: 'no-store' })).json();
    if (!me.nick) {
      location.href = '/';
      return null;
    }
    return me.nick;
  } catch {
    return '';
  }
}

// ---------- alerts: pop-up + beep + buzz ----------

// Browsers only allow sound after the person has touched the page, so the
// audio is unlocked on the first tap and reused after that.
let audio = null;
function unlockAudio() {
  const Ctx = window.AudioContext || window.webkitAudioContext;
  if (!Ctx) return;
  if (!audio) audio = new Ctx();
  if (audio.state === 'suspended') audio.resume();
}
addEventListener('pointerdown', unlockAudio);
addEventListener('keydown', unlockAudio);

function beep(times, freq = 880) {
  if (!audio || audio.state !== 'running') return;
  for (let i = 0; i < times; i++) {
    const t = audio.currentTime + i * 0.28;
    const osc = audio.createOscillator();
    const gain = audio.createGain();
    osc.type = 'square';
    osc.frequency.value = freq;
    gain.gain.setValueAtTime(0.0001, t);
    gain.gain.exponentialRampToValueAtTime(0.25, t + 0.02);
    gain.gain.exponentialRampToValueAtTime(0.0001, t + 0.2);
    osc.connect(gain).connect(audio.destination);
    osc.start(t);
    osc.stop(t + 0.22);
  }
}

const ALERT_LOOK = {
  ring: { icon: '📳', title: 'Found it!' },
  shout: { icon: '📣', title: 'Shout-out' },
  timer: { icon: '⏰', title: "Time's up" },
};
let alertLoop = 0;

function showAlert({ kind, from, text }) {
  const look = ALERT_LOOK[kind] || ALERT_LOOK.shout;
  let box = document.getElementById('camp-alert');
  if (!box) {
    box = document.createElement('div');
    box.id = 'camp-alert';
    box.className = 'camp-alert';
    box.setAttribute('role', 'alertdialog');
    box.setAttribute('aria-modal', 'true');
    box.innerHTML = '<div class="camp-alert-card"><div class="icon" aria-hidden="true"></div>' +
      '<h2></h2><p class="text"></p><p class="from"></p><button type="button">Got it</button></div>';
    box.querySelector('button').addEventListener('click', dismissAlert);
    document.body.append(box);
  }
  // User text only ever goes in via textContent.
  box.querySelector('.icon').textContent = look.icon;
  box.querySelector('h2').textContent = look.title;
  box.querySelector('.text').textContent = text;
  box.querySelector('.from').textContent = kind === 'ring' ? '' : `from ${from}`;
  box.classList.toggle('ringing', kind === 'ring');
  box.hidden = false;
  box.querySelector('button').focus();

  clearInterval(alertLoop);
  if (kind === 'ring') {
    // Keep ringing until someone finds it (or a minute passes).
    const until = Date.now() + 60000;
    const ringOnce = () => {
      if (Date.now() > until) return clearInterval(alertLoop);
      beep(3, 1320);
      if (navigator.vibrate) navigator.vibrate([400, 150, 400]);
    };
    ringOnce();
    alertLoop = setInterval(ringOnce, 1600);
  } else {
    beep(kind === 'timer' ? 4 : 2);
    if (navigator.vibrate) navigator.vibrate([200, 100, 200]);
  }
}

function dismissAlert() {
  clearInterval(alertLoop);
  if (navigator.vibrate) navigator.vibrate(0);
  const box = document.getElementById('camp-alert');
  if (box) box.hidden = true;
}
