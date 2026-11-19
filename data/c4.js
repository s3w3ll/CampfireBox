// Connect-4 client. The ESP32 referees: this page sends which column the
// player wants and draws whatever state comes back.

const $ = (id) => document.getElementById(id);

const COLS = 7;
const ROWS = 6;
const NAME = { r: 'Red', y: 'Yellow' };
const DISC = ['', 'r', 'y'];  // cells string: '0' empty, '1' red, '2' yellow

let hub = null;
let lastShown = -2;  // last disc already shown; -2 = draw the next state without a drop

// One button per column; its slots are listed bottom row first and laid out
// with column-reverse, so slot k is row k counting up from the bottom.
const columns = [];
for (let c = 0; c < COLS; c++) {
  const col = document.createElement('button');
  col.type = 'button';
  col.className = 'c4-col';
  for (let r = 0; r < ROWS; r++) {
    const slot = document.createElement('span');
    slot.className = 'slot';
    slot.append(document.createElement('span'));  // the disc
    col.append(slot);
  }
  col.addEventListener('click', () => send({ t: 'c4.drop', col: c }));
  $('c4').append(col);
  columns.push(col);
}

document.querySelectorAll('.sit').forEach((b) =>
  b.addEventListener('click', () => send({ t: 'c4.sit', seat: b.dataset.seat })));
$('again').addEventListener('click', () => send({ t: 'c4.again' }));
$('leave').addEventListener('click', () => send({ t: 'c4.leave' }));

function send(msg) {
  if (hub) hub.send(msg);
}

function onMessage(msg) {
  if (msg.t === 'c4.state') {
    $('error').textContent = '';
    render(msg);
  } else if (msg.t === 'error') {
    $('error').textContent = msg.msg;
  }
}

const nickOf = (s, d) => (s.seats[d] ? s.seats[d].nick : NAME[d]);

function statusText(s) {
  if (!s.ready) {
    return s.you ? 'Waiting for someone to sit opposite you…' : 'Take a seat to play, or watch.';
  }
  if (s.winner) return s.winner === s.you ? 'You win! 🔥' : `${nickOf(s, s.winner)} wins!`;
  if (s.draw) return "Board's full - it's a draw.";
  if (s.turn === s.you) return 'Your turn - tap a column.';
  return `${nickOf(s, s.turn)}'s turn.`;
}

function render(s) {
  const myTurn = s.ready && s.you && s.turn === s.you;
  // Animate only a disc we haven't seen land yet (not on reconnect/refresh).
  const animate = s.last >= 0 && s.last !== lastShown && lastShown !== -2;
  lastShown = s.last;

  columns.forEach((col, c) => {
    let free = 0;
    [...col.children].forEach((slot, r) => {
      const i = r * COLS + c;
      const disc = DISC[Number(s.cells[i])];
      if (!disc) free++;
      const fall = animate && i === s.last;
      slot.className = 'slot' + (disc ? ` ${disc}` : '') + (s.win.includes(i) ? ' win' : '') +
                       (i === s.last && !s.win.length ? ' last' : '') + (fall ? ' drop' : '');
      // How many rows the disc falls through, so it starts above the column.
      if (fall) slot.style.setProperty('--fall', ROWS - r);
    });
    const open = free > 0;
    const blocked = open && !s.cols.includes(c) && Boolean(s.turn);
    col.disabled = !myTurn || !open || blocked;
    col.classList.toggle('blocked', blocked);
    col.setAttribute('aria-label', `Column ${c + 1}: ` +
      (!open ? 'full' : blocked ? 'blocked by the house rule' : `${free} free`));
  });

  for (const d of ['r', 'y']) {
    const seat = s.seats[d];
    const el = $(`seat-${d}`);
    let who = 'Empty seat';
    if (seat) who = seat.nick + (s.you === d ? ' (you)' : '') + (seat.away ? ' · away' : '');
    el.querySelector('.who').textContent = who;
    el.querySelector('.sit').hidden = Boolean(s.you) || (seat !== null && !seat.away);
    const score = el.querySelector('.score');
    score.hidden = !s.ready || s.score.r + s.score.y === 0;
    score.textContent = `${s.score[d]} ${s.score[d] === 1 ? 'win' : 'wins'}`;
    el.classList.toggle('turn', s.ready && (s.turn === d || s.winner === d));
  }

  $('status').textContent = statusText(s);
  $('again').hidden = !((s.winner || s.draw) && s.you);
  $('leave').hidden = !s.you;
}

(async function start() {
  if ((await requireNick()) === null) return;
  hub = connectHub({
    subs: ['c4'],
    onMessage,
    onStatus: (up) => {
      if (up) return;
      $('status').textContent = 'Lost the campfire - reconnecting…';
      lastShown = -2;  // first state after reconnecting is drawn without a drop
    },
  });
})();
