// Fading tic-tac-toe client. The ESP32 is the referee: this page only sends
// what the player wants to do and draws whatever state comes back.

const $ = (id) => document.getElementById(id);

// Static markup only - user text (nicknames) always goes in via textContent.
const ICON = {
  x: '<svg viewBox="0 0 100 100" aria-hidden="true"><path d="M26 26 74 74M74 26 26 74"/></svg>',
  o: '<svg viewBox="0 0 100 100" aria-hidden="true"><circle cx="50" cy="50" r="27"/></svg>',
};

let hub = null;

const cells = [];
for (let i = 0; i < 9; i++) {
  const b = document.createElement('button');
  b.type = 'button';
  b.className = 'cell';
  b.addEventListener('click', () => send({ t: 'ttt.move', cell: i }));
  $('board').append(b);
  cells.push(b);
}
document.querySelectorAll('.mark').forEach((el) => {
  el.innerHTML = ICON[el.classList.contains('x') ? 'x' : 'o'];
});

document.querySelectorAll('.sit').forEach((b) =>
  b.addEventListener('click', () => send({ t: 'ttt.sit', seat: b.dataset.seat })));
$('again').addEventListener('click', () => send({ t: 'ttt.again' }));
$('leave').addEventListener('click', () => send({ t: 'ttt.leave' }));

function send(msg) {
  if (hub) hub.send(msg);
}

function onMessage(msg) {
  if (msg.t === 'ttt.state') {
    $('error').textContent = '';
    render(msg);
  } else if (msg.t === 'error') {
    $('error').textContent = msg.msg;
  }
}

const nickOf = (s, mark) => (s.seats[mark] ? s.seats[mark].nick : mark.toUpperCase());

function statusText(s) {
  if (!s.ready) {
    return s.you ? 'Waiting for someone to sit opposite you…' : 'Take a seat to play, or watch.';
  }
  if (s.winner) return s.winner === s.you ? 'You win! 🔥' : `${nickOf(s, s.winner)} wins!`;
  if (s.turn === s.you) {
    const myFade = s.you === 'x' ? s.fadeX : s.fadeO;
    return myFade >= 0 ? 'Your turn - your faded token goes when you play.' : 'Your turn.';
  }
  return `${nickOf(s, s.turn)}'s turn.`;
}

function render(s) {
  const owner = (i) => (s.xs.includes(i) ? 'x' : s.os.includes(i) ? 'o' : null);
  const myTurn = s.ready && s.you && s.turn === s.you;

  cells.forEach((b, i) => {
    const mark = owner(i);
    const fading = i === s.fadeX || i === s.fadeO;
    b.innerHTML = mark ? ICON[mark] : '';
    b.className = 'cell' + (mark ? ` ${mark}` : '') + (fading ? ' fading' : '') +
                  (s.line.includes(i) ? ' win' : '');
    b.disabled = !myTurn || mark !== null;
    b.setAttribute('aria-label', `Square ${i + 1}: ` +
      (mark ? `${mark.toUpperCase()}${fading ? ', fading' : ''}` : 'empty'));
  });

  for (const mark of ['x', 'o']) {
    const seat = s.seats[mark];
    const el = $(`seat-${mark}`);
    let who = 'Empty seat';
    if (seat) who = seat.nick + (s.you === mark ? ' (you)' : '') + (seat.away ? ' · away' : '');
    el.querySelector('.who').textContent = who;
    el.querySelector('.sit').hidden = Boolean(s.you) || (seat !== null && !seat.away);
    el.classList.toggle('turn', s.ready && (s.turn === mark || s.winner === mark));
  }

  $('status').textContent = statusText(s);
  $('again').hidden = !(s.winner && s.you);
  $('leave').hidden = !s.you;
}

(async function start() {
  if ((await requireNick()) === null) return;
  hub = connectHub({
    subs: ['ttt'],
    onMessage,
    onStatus: (up) => { if (!up) $('status').textContent = 'Lost the campfire - reconnecting…'; },
  });
})();
