#include "keys.h"

namespace calc {
const char* keyName(Key k) {
  switch (k) {
    case Key::k0: return "0";
    case Key::k1: return "1";
    case Key::k2: return "2";
    case Key::k3: return "3";
    case Key::k4: return "4";
    case Key::k5: return "5";
    case Key::k6: return "6";
    case Key::k7: return "7";
    case Key::k8: return "8";
    case Key::k9: return "9";
    case Key::kDot: return ".";
    case Key::kAdd: return "+";
    case Key::kSub: return "-";
    case Key::kMul: return "*";
    case Key::kDiv: return "/";
    case Key::kPow: return "^";
    case Key::kPercent: return "%";
    case Key::kEq: return "=";
    case Key::kAC: return "AC";
    case Key::kDel: return "DEL";
    case Key::kLeft: return "LEFT";
    case Key::kRight: return "RIGHT";
    case Key::kUp: return "UP";
    case Key::kDown: return "DOWN";
    case Key::kSinh: return "SINH";
    case Key::kCosh: return "COSH";
    case Key::kTanh: return "TANH";
    case Key::kPi: return "PI";
    case Key::kE: return "E";
    case Key::kFact: return "!";
    case Key::kSto: return "STO";
    case Key::kRcl: return "RCL";
    case Key::kMPlus: return "M+";
    case Key::kMMinus: return "M-";
    case Key::kSD: return "S-D";
    case Key::kAI: return "AI";
    case Key::kMode: return "MODE";
    case Key::kSin: return "sin";
    case Key::kCos: return "cos";
    case Key::kTan: return "tan";
    case Key::kLog: return "log";
    case Key::kLn: return "ln";
    case Key::kSqrt: return "sqrt";
    case Key::kParenOpen: return "(";
    case Key::kParenClose: return ")";
    default: return "?";
  }
}
}  // namespace calc
