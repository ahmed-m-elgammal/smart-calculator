# Firmware: stack, providers, cost

## Stack

| Layer | Choice | Why |
|---|---|---|
| Board support | arduino-esp32 4.0.0, `esp32:esp32:esp32` | matches the Wokwi board's own FQBN |
| Display | hand-written ILI9341 SPI driver (~120 lines) | no library needed for a window-addressed strip; keeps the SPI path on the plain `SPI` API that the simulator models |
| Font | 8x8 bitmap, public domain | dot-matrix look at 1.44 mm cap height, no font engine |
| JSON | `jsoncap` path scanner | no document tree, no 4 KB of parser state |
| TLS | `WiFiClientSecure` + `HTTPClient` | one POST, chunked-safe |
| Storage | `Preferences` (NVS) | provider/key/model survive a reboot without a reflash |

No external Arduino libraries are required. `arduino-cli compile` needs only the
ESP32 core.

## Providers

| Preset | Host | Path | Wire shape | Default model |
|---|---|---|---|---|
| `gemini` | generativelanguage.googleapis.com | `/v1beta/models/<model>:generateContent` | Gemini | `gemini-3.5-flash-lite` |
| `openrouter` | openrouter.ai | `/api/v1/chat/completions` | OpenAI | `~openai/gpt-sol-latest` |
| `nvidia` | integrate.api.nvidia.com | `/v1/chat/completions` | OpenAI | `meta/llama-3.3-70b-instruct` |
| `xai` | api.x.ai | `/v1/chat/completions` | OpenAI | `grok-4.7` |
| `openai` | api.openai.com | `/v1/chat/completions` | OpenAI | `gpt-6-luna` |
| `custom` | your `base=` | `/v1/chat/completions` | OpenAI | you set it |

Base URLs and model slugs were checked against each provider's own docs on
20 December 2026. Model slugs are defaults, not promises: they are in NVS
precisely because providers retire names.

Any other OpenAI-compatible host works through `custom`:

```
provider=custom
base=https://my-host.example/v1/chat/completions
model=my-model
key=...
```

`base=` also accepts a bare prefix (`https://my-host.example/v1`), in which case
`/chat/completions` is appended. For a Gemini-shaped custom host the model path
is built for you.

## What a question costs

Gemini `gemini-3.5-flash-lite` is on the free tier (input and output free of
charge, rate limited); paid it is $0.30 per 1M input and $2.50 per 1M output
tokens. A calculator question is roughly 200 input tokens (system prompt plus
question) and 100 output tokens (60 words):

- input: 200 x $0.30 / 1M = $0.00006
- output: 100 x $2.50 / 1M = $0.00025
- **about $0.0003 per question, so roughly 3,000 questions per dollar**

The cap that keeps that true is `maxTokens` (default 512) plus a system prompt
that asks for 60 words. When the provider stops at the cap, the page says
`[stopped at max_tokens]` rather than pretending the answer ended.

## Failure handling

| Situation | Behaviour |
|---|---|
| No WiFi | `Error` / `no wifi`, `=` retries; WiFi reconnects with 2 s → 30 s backoff |
| No key | `Error` / `no api key`, tells you to set one over serial |
| 401 / 403 | `Error` / `key rejected`, says the key was refused |
| 429 | retried once after 1.2 s, then `Error` / `rate limited` |
| 5xx | retried once, then the status and the provider's own message |
| Timeout | 25 s overall, 8 s connect; `Error` / `timeout` |
| Body with no text | `Error` / `empty answer`, including a `blockReason` when one is present |
| Cancel | `AC` on the thinking screen returns immediately; the socket finishes in the background and its result is dropped |
