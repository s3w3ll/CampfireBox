// Campfire chat. Everything people type goes in with textContent, never
// innerHTML, so nobody can inject markup into other people's phones.

const $ = (id) => document.getElementById(id);
const log = $('log');

let myNick = null;
let hub = null;
let lastSender = null;  // to group consecutive messages from one person
let errorTimer = 0;

function formatTime(ts) {
  if (!ts) return '';
  return new Date(ts * 1000).toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' });
}

function renderMessage(m) {
  const li = document.createElement('li');
  if (m.sys) {
    li.className = 'sys';
    li.textContent = m.text;
    lastSender = null;
  } else {
    const mine = m.nick === myNick;
    const grouped = m.nick === lastSender;
    li.className = 'msg' + (mine ? ' mine' : '') + (grouped ? ' grouped' : '');
    if (!mine && !grouped) {
      const nick = document.createElement('span');
      nick.className = 'nick';
      nick.textContent = m.nick;
      li.append(nick);
    }
    const text = document.createElement('span');
    text.className = 'text';
    text.textContent = m.text;
    li.append(text);
    li.dataset.nick = m.nick;  // relabelFirst() needs this when trimming orphans a bubble
    lastSender = m.nick;
  }
  if (m.ts) {
    const time = document.createElement('time');
    time.dateTime = new Date(m.ts * 1000).toISOString();
    time.textContent = formatTime(m.ts);
    li.append(time);
  }
  return li;
}

const nearBottom = () => log.scrollHeight - log.scrollTop - log.clientHeight < 80;

// Are we following the newest message? Remembered as you scroll, so the answer
// survives the log being resized out from under us.
let following = true;
log.addEventListener('scroll', () => { following = nearBottom(); });

function stickToBottom() {
  log.scrollTop = log.scrollHeight;
  following = true;
}

// The log is the stretchy row, so anything else changing height shrinks it:
// the presence line wrapping to a second row, the "reconnecting" banner
// appearing, an error popping up, or the phone's keyboard opening. The browser
// keeps scrollTop through all of that, which silently leaves the newest
// message below the fold - so re-pin whenever the log's own box resizes.
if (window.ResizeObserver) {
  new ResizeObserver(() => { if (following) stickToBottom(); }).observe(log);
}

// The box only ever replays its last 100 messages, so 200 rows is well past
// anything a fresh page load would show. Without a cap, a phone left open all
// evening keeps every message it has ever seen: a few thousand bubbles is how
// a chat page gets sluggish and eventually runs an old phone out of memory.
const MAX_ROWS = 200;

// "No messages yet" is scaffolding, not a message, so it carries a marker.
// Spotting it by "the only .sys row in the log" doesn't work: a real
// announcement ("Ava joined the campfire") is a .sys row too, and the log
// really does hold exactly one of those just after the first person joins.
function addPlaceholder() {
  const li = document.createElement('li');
  li.className = 'sys placeholder';
  li.textContent = 'No messages yet. Say hi!';
  log.append(li);
}

// A grouped bubble carries no name - it leans on the bubble above it. When
// trimming takes that one away, give the name back, so the oldest message
// still in the log isn't anonymous.
function relabelFirst() {
  const first = log.firstElementChild;
  if (!first || !first.classList.contains('grouped')) return;
  first.classList.remove('grouped');
  if (first.classList.contains('mine')) return;  // your own bubbles never show a name
  const nick = document.createElement('span');
  nick.className = 'nick';
  nick.textContent = first.dataset.nick || '';
  first.prepend(nick);
}

function trimLog() {
  let extra = log.children.length - MAX_ROWS;
  if (extra <= 0) return;
  const tallBefore = log.scrollHeight;
  while (extra-- > 0) log.firstElementChild.remove();
  relabelFirst();
  // Rows coming off the top shorten everything above the viewport, and the
  // browser keeps scrollTop where it was - so without this, the message you
  // were reading jumps up the screen. (At the bottom, stickToBottom() wins.)
  if (!following) log.scrollTop -= tallBefore - log.scrollHeight;
}

function addMessages(msgs, replace) {
  // Only follow new messages if you were already at the bottom - don't yank
  // someone back down while they're scrolling up through history.
  const stick = replace || following;
  if (replace) {
    log.replaceChildren();
    lastSender = null;
  }
  const placeholder = log.querySelector('.placeholder');
  if (placeholder && msgs.length) placeholder.remove();
  for (const m of msgs) log.append(renderMessage(m));
  if (!log.children.length) addPlaceholder();
  trimLog();
  if (stick) stickToBottom();
}

function showPresence(names) {
  $('presence').textContent = names.length
    ? `🔥 ${names.length} around the fire: ${names.join(', ')}`
    : '';
}

function showError(text) {
  $('error').textContent = text;
  clearTimeout(errorTimer);
  errorTimer = setTimeout(() => { $('error').textContent = ''; }, 4000);
}

function onMessage(msg) {
  if (msg.t === 'chat.history') addMessages(msg.msgs, true);
  else if (msg.t === 'chat.msg') addMessages([msg.m], false);
  else if (msg.t === 'chat.presence') showPresence(msg.names);
  else if (msg.t === 'error') showError(msg.msg);
}

$('send-form').addEventListener('submit', (event) => {
  event.preventDefault();
  const input = $('text');
  const text = input.value.trim();
  if (!text) return;
  if (hub && hub.send({ t: 'chat.send', text })) {
    input.value = '';
  } else {
    showError("Not connected - your message wasn't sent.");
  }
  input.focus();
});

(async function start() {
  myNick = await requireNick();
  if (myNick === null) return;
  hub = connectHub({
    subs: ['chat'],
    onMessage,
    onStatus: (up) => { $('offline').hidden = up; },
  });
})();
