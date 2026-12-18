# 🔥 Campfire Box

A pocket-sized Wi-Fi hotspot that turns a campsite into a little offline playground.
Kids join its Wi-Fi with their phones and get group chat, a shared pixel-art board
and party games: no internet, no app store, no accounts and no mobile data.

It runs on a small, cheap computer board called an **ESP32**, powered by an ordinary phone
power bank. This guide takes you from "box of parts" to "kids playing round the fire".
You don't need to know how to program. If you can install an app and plug in a USB
cable, you can build one.

---

## What the kids get

| | Activity | What it is |
|---|---|---|
| 💬 | **Chat** | Group chat for everyone at camp. Type `/roll` to roll dice. |
| 🎨 | **Pixel board** | One shared picture everyone paints on, one pixel at a time. |
| 🖍️ | **Draw & Guess** | One person draws, everyone else races to guess the word. |
| 🥔 | **Hot Potato** | Pass the potato before it blows up. Nobody knows when! |
| ⭕ | **Tic-Tac-Toe** | With a twist: old pieces fade away. |
| 🐍 | **Snakes & Ladders** | Play on your own phones, or pass one tablet around the table. |
| 🔴 | **Connect-4** | Four in a row. |
| 📣 | **Shout-out** | Send a message that pops up on every phone. "Dinner's ready!" also finds a lost phone. |
| ⏰ | **Timers & Polls** | Shared countdowns and quick votes ("Pancakes or waffles?"). |

Up to **8 phones** can join at once.

---

## Shopping list

| Item | Notes | Rough cost |
|---|---|---|
| **ESP32 development board** | Look for **"ESP32 DevKit"**, **"ESP32-WROOM-32"** or **"ESP32-DevKitC"** with **4 MB flash**. Get the *original* ESP32. Boards labelled **S3, C3, C6 or S2** need a settings change (see [Troubleshooting](#troubleshooting)). | $5–15 |
| **USB cable** that fits the board | Micro-USB or USB-C, whichever the board has. It must be a **data** cable: many cheap "charging only" cables won't work. | — |
| **USB phone power bank** | A 10,000 mAh bank runs the box for about two days. Get one with a **"low-current mode"**, or it may switch itself off. [Why, and what about batteries?](hardware/power.md) | — |
| **A box for it** | A food container works. For a proper one, there's a 3D-printable case, a shopping list and a build guide in **[`hardware/`](hardware/README.md)**. | ~$1 of filament |

You also need a **computer** (Windows, Mac or Linux) for the one-time setup.

---

## Step 1: Install the tools (one time)

1. Install **[Visual Studio Code](https://code.visualstudio.com/)**. It's free.
2. Open VS Code, click the **Extensions** icon on the left (four little squares), search
   for **PlatformIO IDE**, and click **Install**. Give it a few minutes; it downloads
   a lot the first time. Restart VS Code when it asks.
3. **Windows only:** if the computer doesn't recognise the board in Step 3, install the
   USB driver for your board's USB chip. It's printed on the small chip near the USB socket:
   - **CP2102 / CP210x:** the Silicon Labs "CP210x USB to UART" driver
   - **CH340 / CH341:** the WCH "CH340" driver

## Step 2: Get the project

Get a copy of the **CampfireBox** project folder from whoever shared this guide with you,
and unzip it somewhere easy to find, like your Documents folder.

In VS Code, choose **File → Open Folder…** and open the **`CampfireBox`** folder: the one
that contains `platformio.ini`. PlatformIO will notice it and set itself up.
Wait for the status bar at the bottom to settle.

## Step 3: Put the program on the board

The board needs two things: the **program** (firmware) and the **web pages** (the games
the phones see). They go on in two separate uploads.

1. Plug the board into the computer with the USB cable.
2. Click the **PlatformIO** icon on the left (an ant's head 🐜).
3. Under **esp32 → General**, click **Upload**.
4. Watch the terminal at the bottom. When it says **`Connecting...`**, **press and hold the
   `BOOT` button** on the board (sometimes labelled `IO0`). Keep holding it until you see
   **`Writing at 0x...`**, then you can let go.
5. Wait for **`SUCCESS`**.
6. Now, under **esp32 → Platform**, click **Upload Filesystem Image**, and do the same
   **BOOT-button dance**. Wait for **`SUCCESS`** again.

> 💡 **Why the BOOT button?** Holding it while the board starts up tells it "get ready
> to receive a new program" instead of "run the program you've got". Some boards do
> this automatically; many cheap ones need your thumb.

Prefer typing commands? From a PlatformIO terminal in the `CampfireBox` folder:

```bash
pio run -t upload
```

```bash
pio run -t uploadfs
```

## Step 4: Check it's alive

Under **esp32 → General**, click **Monitor**, then press the board's **`EN`** (reset)
button. You should see a line like:

```
Campfire Box up: Wi-Fi "CampfireBox", http://campfire.local or http://camp.fun (192.168.4.1)
```

That's it: the box is working. Close the monitor, unplug the board, and plug it into
your power bank instead. It starts by itself whenever it gets power.

## Step 5: Try it with your phone

1. On your phone, open Wi-Fi settings and join **CampfireBox**. The password is
   **`marshmallow`** — or just point the camera at the QR code on the card, which
   carries the password and joins for you.
2. A page pops up asking for a name. Type one and tap **Join the campfire**.
3. Tap **Done** (iPhone) or close the pop-up (Android).
4. Open **Safari** or **Chrome** and go to **`http://campfire.local`**.
   - Type the `http://` part. Without it, some browsers try a secure connection
     the box doesn't offer.
   - If that page won't load (some older Android phones can't use `.local` names),
     use **`http://192.168.4.1`** instead.
5. You're in! You'll still be signed in with the name you picked.

If the phone asks whether to stay connected to a Wi-Fi network "without internet", choose **yes / stay connected**.

---

## Print the join card

Open **`card/join-card.html`** in any web browser and print it. You get:

- a **big sign** to stand next to the box, with a QR code that joins the Wi-Fi
  (kids just point their phone camera at it), and
- **four wallet-sized cards** to hand out.

There's also an **"Invite a friend"** QR code on the home page of the box itself.

If you printed the enclosure from [`hardware/`](hardware/README.md), open
**`card/tent-card.html`** too: it prints a little strip you fold in half and
stand in the grooves on top of the box, with a campfire on one side and the QR
code on the other.

---

## A word for parents: privacy and safety

- **Nothing goes to the internet.** The box isn't connected to anything. Every
  message, drawing and game lives on the little board and nowhere else.
- **No accounts, no personal details.** Kids only pick a display name. The box
  remembers names by which phone they're on, and forgets them when it's switched off.
- **What's saved:** the last 100 chat messages and the pixel board are kept on the
  board, so they survive a power-off. Kids can vote to wipe the pixel board from its page.
  It takes a majority of the phones looking at the board, so one person can't erase
  everyone's work (unless they're the only one there). To wipe
  everything, redo the *Upload Filesystem Image* step. That replaces everything stored
  on the box with a fresh copy.
- **Only people you give the card to can join.** The Wi-Fi has a password
  (`marshmallow` until you change it), so a stranger at a busy campground can see the
  name but can't get in. The QR code carries the password, so the kids don't type it.
  Change it in `src/config.h` — and if you do, re-run the card tool (below) so the
  printed card matches, or the QR will quietly join nobody.
- **Changing the password caught someone out?** A phone that joined the old network
  remembers a Wi-Fi of the same name with the old password, and will keep failing
  without saying why. On that phone, tap the network and choose **Forget**, then
  scan the card again.
- **Names and chat aren't filtered.** Like any group chat, it works best with a
  grown-up nearby who knows the rules, and the grown-ups get a console for when it
  doesn't go to plan (below).

### The grown-ups' console

The console is switched off until you give it a PIN. Your PIN is a real secret, so it
lives in its own file that is never shared with the project:

1. In the `src` folder, make a copy of **`config_local.example.h`** and name the copy
   **`config_local.h`**.
2. Open `config_local.h` and change `123456` to six digits of your own. Keep them off
   the cards.
3. Redo the **Upload** step from Step 3.

Then open **`http://campfire.local/admin.html`** and enter your PIN. It isn't
linked from the kids' pages, so bookmark it or add it to your home screen. From there
you can:

- **See who's on the Wi-Fi**: each phone's camp name, how far from the box it is, and
  whether it has a Campfire page open.
- **Send a phone away.** It's thrown off the Wi-Fi, its pages close and its camp name
  is forgotten; if it reconnects, it's thrown off again. Tap once, then again to
  confirm.
- **Post a notice** into the chat ("Lights out in 10 minutes!").
- **Clear the chat** or **wipe the pixel board**, also with a tap to confirm.

What it can't do: "send away" goes by the phone's Wi-Fi address, and most phones use a
*private* address they can change, so it sees off a mistake or a pest who gives up,
not someone set on getting back in. For that, change the Wi-Fi password and reprint
the cards. The list of phones sent away is forgotten when the box restarts, which is
also how to undo a slip. A phone that gets the PIN wrong three times has to wait a
minute before it can try again.

---

## Make it yours

All the main settings are in **`src/config.h`**. Open it in VS Code:

| Setting | What it does |
|---|---|
| `SSID` | The Wi-Fi name kids see, e.g. `"Smith Family Camp"`. |
| `PASSWORD` | The Wi-Fi password, **at least 8 characters**. `""` makes it an open network anyone can join. Re-run the card tool after changing it. |
| `ADMIN_PIN` | Not set here: the grown-ups' console PIN goes in `src/config_local.h` (see [The grown-ups' console](#the-grown-ups-console)). Without that file the console is off. |
| `MAX_GUESTS` | How many phones can join (8 is the box's limit; the comment in the file says why). |
| `MDNS_NAME` and `LOCAL_HOST` | The web address. Change both together: `"smiths"` and `"smiths.local"`. |

After changing any of these:

1. Re-make the join card so its QR code matches. In a PlatformIO terminal, in the
   `CampfireBox` folder:
   ```bash
   python tools/make_join_card.py
   python tools/test_qr.py
   ```
   The second line checks the new QR codes read back correctly. It takes a second,
   and it's cheaper than finding out at the campfire.
2. Redo **both** uploads from Step 3, and reprint the card.

---

## Learning together (optional)

The box is also a gentle way into real programming with your kids. A handful of small
"house rule" decisions are left as **`TODO(you)`** spots. Each one already has a
working default, so the box works fine if you never touch them. Changing one is a
5–10 line job:

| File | The question it answers |
|---|---|
| `src/nickname.cpp` | What counts as a valid name? How long? Emoji? Two people called "Sam"? |
| `src/hp_fuse.cpp` | How long does the Hot Potato fuse burn? Should it get shorter each round? |
| `src/chat_flood.cpp` | How fast can one person send messages before it's spam? |
| `src/ttt_starter.cpp` | Who goes first in Tic-Tac-Toe? |
| `src/c4_house_rule.cpp` | A Connect-4 house rule, e.g. "no first move in the middle column" (the strongest opening). |
| `src/snl_overshoot.cpp` | Snakes & Ladders: what happens if you roll past 100? |
| `src/dg_scoring.cpp` | Draw & Guess: how many points for a fast guess? |
| `src/poll_close.cpp` | When does a poll end? |
| `src/canvas_wipe.cpp` | How many votes does it take to wipe the pixel board? (Default: a majority of the phones looking at it.) |
| `src/admin_lockout.cpp` | After wrong PIN guesses, how long must a phone wait before trying again? Kind to a grown-up's cold fingers, hopeless for a kid who's guessing. |

Each file has comments that explain the choices. Change it, then redo the **Upload**
step (the web pages don't need re-uploading for these).

---

## Troubleshooting

| Problem | Fix |
|---|---|
| **Upload says `Failed to connect` or `Timed out waiting for packet header`** | Hold **BOOT** when it says `Connecting...` (Step 3). Still failing? Try another USB cable: charging-only cables are the most common culprit. |
| **No COM port / board not detected** | Install the USB driver (Step 1), and try a different cable or USB socket. |
| **Upload says `This chip is ESP32, not ESP32-S3`** (or similar) | The board type in `platformio.ini` doesn't match your board. For an original ESP32, keep `board = esp32dev`. For an S3, C3 and so on, change `board =` to match (e.g. `esp32-s3-devkitc-1`). |
| **Phone shows a page saying "Web files are missing"** | The second upload was skipped. Do **Upload Filesystem Image** (Step 3, part 6). |
| **`campfire.local` won't load** | Use **`http://192.168.4.1`**. It always works. Some older Android phones can't use `.local` names. |
| **No pop-up appeared after joining the Wi-Fi** | Open the browser and go to `http://campfire.local` yourself. |
| **The `CampfireBox` Wi-Fi doesn't show up** | Check the power bank is on. Some banks switch off when a device uses very little power. Try another bank, or plug into a phone charger to test. |
| **A 9th phone can't join** | That's the limit. Ask someone to "forget" the network when they're done. |
| **A page stopped updating** | Pull down to refresh. Your name is remembered. |

The home page has a small **📈 Box health** link at the bottom that shows how busy and
healthy the box is, which is handy if things feel slow with lots of phones.

---

## For the technically curious

- **How the pop-up works:** the box answers *every* web address with its own IP. When a
  phone joins, it checks for internet by visiting a known address (Apple's
  `captive.apple.com`, Google's `generate_204`). The box's reply makes the phone think
  "this network has a sign-in page", so it shows the join screen. Once you've picked a
  name, the box gives the "all good, you're online" answer, and the pop-up closes.
- **Why `campfire.local` and not just any name:** a phone that decides the Wi-Fi has no
  real internet may send its normal name lookups over mobile data, where the box can't
  answer. `.local` names are looked up *on the Wi-Fi itself* (mDNS), so they always
  reach the box.
- **Live games** use WebSockets: one connection per phone at `/ws`, carrying small
  JSON messages.
- **Code layout:**
  - `src/`: the program that runs on the board
  - `data/`: the web pages
  - `lib/`: the game rules, and the grown-ups' PIN check
  - `test/`: tests for those, which run on the computer with `pio test -e native`
  - `tools/`: the join-card maker and its QR code writer. `python tools/test_qr.py`
    reads the codes back the way a phone would and checks the printed cards still
    match `src/config.h`.
- Built with PlatformIO and the Arduino framework for ESP32, ESPAsyncWebServer,
  AsyncTCP, ArduinoJson and LittleFS.
