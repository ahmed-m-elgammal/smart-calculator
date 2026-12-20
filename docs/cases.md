# Every case, and what the device does about it

The rule for this table: a row is only "verified" if something in the repo
produces it — a frame in `docs/images`, a unit test, or a fuzz target. Rows
marked **GAP** are known and not yet exercised; they are listed on purpose.

Keys: `AC` clears to home, `=` retries or sends, `↑`/`↓` page, `MODE` settings.

## Network and provider

| Case | Screen shows | Keys do | Verified by |
|---|---|---|---|
| No WiFi | `ERROR  no wifi`, "No WiFi (…). Check the network, then press =." | `=` retries, `AC` home | frame `error.png` (`gallery: wifi down`) |
| Slow WiFi / provider slow | splash, dots cycling | `AC` cancels the request | frame `thinking.png` (`modelhold on`) |
| WiFi drops mid-request | `ERROR  network error`, "Could not reach the provider. Check WiFi, then press =." | `=` retries from the same prompt | same code path as no-wifi (`plat_http_post` false); not photographed separately — **GAP: frame** |
| Request over 25 s | `ERROR  timeout` | `=` retries | code path only — **GAP: frame** |
| No API key | `ERROR  no api key`, "Set one over serial: key=YOUR_KEY (saved, no reflash)." | `AC` home | code path; the message names the fix |
| Wrong or expired key (401/403) | `ERROR  key rejected`, "The provider rejected the key (HTTP 401). Set a new one over serial." | `=` retries, `AC` home | sim mode `http 401` |
| Rate limited (429) | `ERROR  rate limited`, "Rate limited (HTTP 429). Wait a minute, then press =." — one automatic retry after 1.2 s first | `=` retries | frame `error.png` (`gallery: http 429`) |
| Server error (500/502/503/504) | retried once, then `ERROR  http error` with the provider's own message | `=` retries | sim mode `http 503` |
| Empty body / no text | `ERROR  empty answer`, "The provider returned no text." | `=` retries | sim mode `http empty` |
| Prompt blocked by the provider | `ERROR`, "blocked: \<reason\>" from `promptFeedback/blockReason` | `=` retries, `AC` home | code path only — **GAP: frame** |
| Answer longer than the buffer | answer pages, `1/4` in the hint bar | `↑`/`↓` page | frame `answer.png`, `tests/test_core` wrapping cases |
| Answer stopped at max_tokens | last page carries `[stopped at max_tokens]`, hint bar says `stopped` | `↑`/`↓` page | frame from `gallery: fixture trunc` (`13-truncated`) |
| User cancels mid-request | splash → home, prompt kept in the ask buffer | `AC` during thinking | frame `06-thinking` then `AC` in `gallery.txt` |
| Unicode in the answer | Latin accents and smart punctuation mapped; Arabic/CJK render as `?` | — | frame `14-unicode`, documented limitation in README |

## Power and flash

| Case | Screen shows | Keys do | Verified by |
|---|---|---|---|
| Power loss mid-OTA write | nothing — the device is off. On power-up it boots the slot it was running | normal | **GAP: needs hardware.** Protected by design: the running slot is never written |
| OTA download fails (404, short read, no room) | splash, then back to home; reason on serial (`ota: download HTTP 404`) | normal | code path only — **GAP: needs hardware** |
| OTA image installs but never boots healthy | next power-up shows the splash of the *previous* image | normal | `bootGuardDecide` unit tests; the 4-start rule in `docs/ota.md` |
| Both slots bad | nothing | — | recovery by USB, `docs/ota.md` |
| Brown-out / battery dies during a render | nothing; frame is redrawn on next boot | — | by construction: the framebuffer is rebuilt from state, not restored |

## Keys and UI

| Case | Screen shows | Keys do | Verified by |
|---|---|---|---|
| Any screen, `AC` | home, expression cleared | — | `tests/test_app_fuzz.cpp` (20k random presses, ASan/UBSan) |
| Ask screen, empty prompt, `=` | stays on Ask | nothing is sent | `test_app_fuzz` |
| Ask screen, 200-character prompt | prompt scrolls, last 39 columns visible | typing continues | `test_app_fuzz`, `tests/test_core` wrap cases |
| Settings, `←`/`→` on a row | value cycles in place, `=` saves | — | frame `settings.png` |
| PIN typed on the calculator face | digits, exactly as ordinary input | `=` opens the hidden mode, display cleared | `test_corpus` + fuzz; frame `home-calc.png` |
| Wrong PIN | the number, then its value | ordinary evaluation | `test_corpus` |
| `AC` inside the hidden mode | calculator face, everything cleared | — | `test_app_fuzz` |
| Settings | only reachable with a long `MODE` press inside the hidden mode | — | frame `settings.png` |
| Key matrix unreadable (bad wiring) | `KEY TEST` screen prints row/col per press | `AC` exits | frame from `gallery: screen wiring`; `docs/hardware.md` |

## How to reproduce a row

Every frame named above comes from `./build/sim sim/scripts/gallery.txt`
followed by `./tools/frames.sh`. The `http`, `wifi` and `fixture` commands in
that script drive the simulator's failure modes; adding a row to the script is
how a GAP becomes a frame.
