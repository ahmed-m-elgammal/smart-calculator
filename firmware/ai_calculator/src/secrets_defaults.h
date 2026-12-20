// WiFi and provider defaults, with the local secrets.h optional.
//
// A fresh clone has no secrets.h (it is git-ignored because it holds a WiFi
// password), so the firmware has to build without one. Everything it would
// have supplied can also be typed into the serial console, which is the
// supported way to set a key anyway.
#pragma once

#if __has_include("secrets.h")
#include "secrets.h"
#endif

#ifndef CALC_WIFI_SSID
#define CALC_WIFI_SSID ""
#endif
#ifndef CALC_WIFI_PASS
#define CALC_WIFI_PASS ""
#endif
#ifndef CALC_API_KEY
#define CALC_API_KEY ""
#endif
#ifndef CALC_PROVIDER
#define CALC_PROVIDER "gemini"
#endif
#ifndef CALC_MODEL
#define CALC_MODEL ""
#endif
