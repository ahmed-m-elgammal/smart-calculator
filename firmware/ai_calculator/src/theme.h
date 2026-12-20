// Colours, sampled from the reference photograph of the real device: a pale
// grey-green LCD with neutral dark ink, not a green-black.
#pragma once
#include <stdint.h>
#include "canvas.h"

namespace calc {
namespace theme {

constexpr uint16_t kPaper    = rgb565(198, 204, 190);  // LCD background
constexpr uint16_t kPaper2   = rgb565(184, 191, 176);  // inset field
constexpr uint16_t kInk      = rgb565(44, 48, 50);     // main ink
constexpr uint16_t kInkDim   = rgb565(104, 110, 108);  // secondary
constexpr uint16_t kRule     = rgb565(154, 161, 148);  // hairlines
constexpr uint16_t kAccent   = rgb565(58, 64, 66);     // selected row
constexpr uint16_t kError    = rgb565(126, 44, 36);
constexpr uint16_t kHighlight = rgb565(172, 180, 164);

}  // namespace theme
}  // namespace calc
