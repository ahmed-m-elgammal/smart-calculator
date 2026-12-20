// Everything the portable code needs from the board. Two implementations:
// hal_esp32.cpp for the device and sim/hal_host.cpp for the desktop build.
#pragma once
#include <stdint.h>

namespace calc {

class Canvas;

uint32_t plat_millis();
void plat_delay(uint32_t ms);

// GPIO, used only by the keypad scanner.
void plat_pin_mode_input_pullup(int pin);
void plat_pin_mode_output(int pin);
void plat_pin_write(int pin, int value);
int plat_pin_read(int pin);

// WiFi state machine. plat_wifi_begin() is non-blocking and idempotent;
// plat_wifi_tick() drives reconnect backoff and is called from loop().
void plat_wifi_configure(const char* ssid, const char* pass);
void plat_wifi_begin();
void plat_wifi_tick(uint32_t nowMs);
bool plat_wifi_up();
int plat_wifi_rssi();          // dBm, 0 when down
const char* plat_wifi_status(); // "connected", "connecting", "no ssid", ...
void plat_wifi_off();

int plat_battery_percent();
bool plat_battery_charging();

bool plat_clock_hm(int* hh, int* mm);  // false until NTP has synced

// Display: the canvas is flushed as changed bands only.
bool plat_display_begin();
void plat_display_flush(Canvas& c);
uint32_t plat_display_bytes_pushed();
uint32_t plat_display_band_count();

void plat_log(const char* msg);

// Blocking HTTPS POST. Returns true on a completed exchange (any status);
// status/bodyLen are filled in. This is the only network call in the build.
// Simulator hook: when true the model client stays "busy" so the thinking
// screen can be photographed. Always false on the device.
bool plat_sim_hold_model();

bool plat_http_post(const char* host, uint16_t port, const char* path,
                    const char* headerName, const char* headerValue,
                    const char* body, char* respBuf, int respSize, int* respLen,
                    int* statusOut, int timeoutMs);

}  // namespace calc
