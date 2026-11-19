// Shout-out page: send an alert to everyone, or ring one person's phone.

const $ = (id) => document.getElementById(id);

const PRESETS = [
  "🍽️ Dinner's ready!",
  '🔥 Gather round the fire!',
  "🌧️ Rain's coming - cover your stuff!",
  '🥾 Leaving in 10 minutes',
  '🌙 Quiet time soon',
  '🆘 Need a hand over here',
];

let hub = null;
let myNick = '';
let messageTimer = 0;

PRESETS.forEach((text) => {
  const b = document.createElement('button');
  b.type = 'button';
  b.className = 'secondary';
  b.textContent = text;
  b.addEventListener('click', () => shout(text));
  $('presets').append(b);
});

$('shout-form').addEventListener('submit', (event) => {
  event.preventDefault();
  const text = $('shout-text').value.trim();
  if (text && shout(text)) $('shout-text').value = '';
});

function shout(text) {
  return Boolean(hub && hub.send({ t: 'alert.shout', text }));
}

function showLine(id, text) {
  $('error').textContent = '';
  $('sent').textContent = '';
  $(id).textContent = text;
  clearTimeout(messageTimer);
  messageTimer = setTimeout(() => { $(id).textContent = ''; }, 5000);
}

function showPeople(names) {
  const list = $('people');
  list.replaceChildren();
  const others = names.filter((n) => n !== myNick);
  if (!others.length) {
    const li = document.createElement('li');
    li.className = 'muted';
    li.textContent = 'Nobody else has a Campfire page open right now.';
    list.append(li);
    return;
  }
  others.sort((a, b) => a.localeCompare(b)).forEach((name) => {
    const li = document.createElement('li');
    const who = document.createElement('span');
    who.textContent = name;
    const b = document.createElement('button');
    b.type = 'button';
    b.textContent = 'Ring';
    b.setAttribute('aria-label', `Ring ${name}'s phone`);
    b.addEventListener('click', () => hub && hub.send({ t: 'alert.ring', nick: name }));
    li.append(who, b);
    list.append(li);
  });
}

function onMessage(msg) {
  if (msg.t === 'alert.people') showPeople(msg.names);
  else if (msg.t === 'alert.sent') {
    showLine('sent', msg.n === 1 ? 'Sent to 1 open page ✓' : `Sent to ${msg.n} open pages ✓`);
  } else if (msg.t === 'error') showLine('error', msg.msg);
}

(async function start() {
  myNick = await requireNick();
  if (myNick === null) return;
  hub = connectHub({
    subs: ['alert'],
    onMessage,
    onStatus: (up) => { $('offline').hidden = up; },
  });
})();
