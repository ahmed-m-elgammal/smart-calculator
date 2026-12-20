// A serial console for the settings that must not need a reflash: provider,
// model, key, base URL. Typing is easier than flashing, and it means the same
// firmware works whichever provider is cheap this month.
#pragma once

namespace calc {
class App;
void cli_poll(App& app);
}  // namespace calc
