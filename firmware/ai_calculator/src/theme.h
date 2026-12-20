// Colours. The panel sits behind a green-tinted window, so the palette is
// already the colour you want to see, not a colour that needs filtering.
#pragma once
#include <stdint.h>
#include "canvas.h"

namespace calc {
namespace theme {

constexpr uint16_t kPaper   = rgb565(200, 214, 180);  // LCD background
constexpr uint16_t kPaper2  = rgb565(186, 201, 166);  // inset / pressed key
constexpr uint16_t kInk     = rgb565(22, 34, 18);     // main text
constexpr uint16_t kInkDim  = rgb565(74, 90, 64);     // secondary text
constexpr uint16_t kRule    = rgb565(140, 156, 120);  // hairlines
constexpr uint16_t kAccent  = rgb565(24, 82, 46);     // selection, logo
constexpr uint16_t kError   = rgb565(138, 34, 16);
constexpr uint16_t kHighlight = rgb565(168, 188, 142);

}  // namespace theme
}  // namespace calc
