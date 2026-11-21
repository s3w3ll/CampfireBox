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

function addMessages(msgs, replace) {
  // Only follow new messages if you were already at the bottom - don't yank
  // someone back down while they're scrolling up through history.
  const stick = replace || following;
  if (replace) {
    log.replaceChildren();
    lastSender = null;
  }
  for (const m of msgs) log.append(renderMessage(m));
  if (!log.children.length) {
    const li = document.createElement('li');
    li.className = 'sys';
    li.textContent = 'No messages yet. Say hi!';
    log.append(li);
  }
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
  else if (msg.t === 'chat.msg') {
    if (log.querySelector('.sys:only-child')) log.replaceChildren();  // drop "No messages yet"
    addMessages([msg.m], false);
  } else if (msg.t === 'chat.presence') showPresence(msg.names);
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
