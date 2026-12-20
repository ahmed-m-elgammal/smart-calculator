// Joining, ligatures and right-to-left layout.
//
// Each case states the Arabic in logical order and the exact presentation
// forms the shaper must produce, so a broken joining table fails here rather
// than showing up as disconnected letters on the panel.
#include <stdio.h>
#include <string.h>

#include <initializer_list>

#include "../firmware/ai_calculator/src/arabic.h"

using namespace calc;

static int g_pass = 0;
static int g_fail = 0;

static void expect(const char* label, const uint32_t* got, int n, const uint32_t* want, int wn) {
  bool ok = (n == wn);
  for (int i = 0; ok && i < n; ++i) ok = got[i] == want[i];
  if (!ok) {
    printf("FAIL %-34s got [", label);
    for (int i = 0; i < n; ++i) printf("%04X ", (unsigned)got[i]);
    printf("] want [");
    for (int i = 0; i < wn; ++i) printf("%04X ", (unsigned)want[i]);
    printf("]\n");
    ++g_fail;
    return;
  }
  ++g_pass;
}

static void shapeIs(const char* label, const char* utf8, const uint32_t* want, int wn) {
  uint32_t logical[64];
  int n = 0;
  const char* p = utf8;
  while (*p && n < 64) {
    uint32_t cp;
    int used = utf8Decode(p, &cp);
    if (used <= 0) break;
    p += used;
    logical[n++] = cp;
  }
  uint32_t out[64];
  int on = shapeArabic(logical, n, out, 64);
  expect(label, out, on, want, wn);
}

int main() {
  // ---- joining classes ----------------------------------------------------
  if (joinType(0x0628) != Join::kDual) { printf("FAIL beh is dual\n"); ++g_fail; } else ++g_pass;
  if (joinType(0x0627) != Join::kRight) { printf("FAIL alef is right\n"); ++g_fail; } else ++g_pass;
  if (joinType(0x0621) != Join::kNone) { printf("FAIL hamza is non-joining\n"); ++g_fail; } else ++g_pass;
  if (joinType('A') != Join::kNone) { printf("FAIL latin is non-joining\n"); ++g_fail; } else ++g_pass;

  // ---- single letters, isolated ------------------------------------------
  { uint32_t w[] = {0xFE8F}; shapeIs("beh alone", "\xD8\xA8", w, 1); }
  { uint32_t w[] = {0xFE8D}; shapeIs("alef alone", "\xD8\xA7", w, 1); }

  // ---- two letters --------------------------------------------------------
  // به: beh initial, heh final
  { uint32_t w[] = {0xFE91, 0xFEEA}; shapeIs("beh+heh", "\xD8\xA8\xD9\x87", w, 2); }
  // اب: alef isolated (does not join forward), beh final is not possible after
  // alef, so beh stands alone in initial? No: alef does not join forward, so
  // beh has no previous join and no next, hence isolated.
  { uint32_t w[] = {0xFE8D, 0xFE8F}; shapeIs("alef+beh", "\xD8\xA7\xD8\xA8", w, 2); }

  // ---- three letters: medial ---------------------------------------------
  // ببب: initial, medial, final
  { uint32_t w[] = {0xFE91, 0xFE92, 0xFE90};
    shapeIs("beh x3", "\xD8\xA8\xD8\xA8\xD8\xA8", w, 3); }

  // ---- lam-alef ligature --------------------------------------------------
  // لا on its own: isolated ligature
  { uint32_t w[] = {0xFEFB}; shapeIs("lam+alef", "\xD9\x84\xD8\xA7", w, 1); }
  // بلا: beh initial, then the final form of the ligature
  { uint32_t w[] = {0xFE91, 0xFEFC}; shapeIs("beh+lam+alef", "\xD8\xA8\xD9\x84\xD8\xA7", w, 2); }
  // لأ
  { uint32_t w[] = {0xFEF7}; shapeIs("lam+alef hamza", "\xD9\x84\xD8\xA3", w, 1); }

  // ---- salaam: س ل ا م -----------------------------------------------
  // seen initial, lam-alef final ligature, meem final
  // The alef inside the ligature does not join forward, so the meem is
  // isolated, exactly as it prints on the real device.
  { uint32_t w[] = {0xFEB3, 0xFEFC, 0xFEE1};
    shapeIs("salaam", "\xD8\xB3\xD9\x84\xD8\xA7\xD9\x85", w, 3); }

  // ---- Latin and digits pass through unshaped ---------------------------
  { uint32_t w[] = {'A', 'B', 'C'}; shapeIs("latin", "ABC", w, 3); }
  { uint32_t w[] = {'4', '2'}; shapeIs("digits", "42", w, 2); }

  // ---- layout: Arabic runs reverse, digits keep their order -------------
  {
    uint32_t vis[64];
    int n = arabicVisual("\xD8\xA8\xD9\x84\xD8\xA7", vis, 64);  // بلا
    // shaped: FE91 FEFC, reversed for display: FEFC FE91
    uint32_t w[] = {0xFEFC, 0xFE91};
    expect("layout reverses arabic", vis, n, w, 2);
  }
  {
    uint32_t vis[64];
    // "سعر 42" : seen-sad-ra? use س ع ر then space then 42
    int n = arabicVisual("\xD8\xB3\xD8\xB9\xD8\xB1 42", vis, 64);
    // The Arabic run is reversed, then the digits follow in their own order.
    // The number sits to the left of the Arabic, and inside it 4 still comes
    // before 2.
    bool digitsInOrder = false;
    for (int k = 0; k + 1 < n; ++k) {
      if (vis[k] == '4' && vis[k + 1] == '2') digitsInOrder = true;
    }
    if (!digitsInOrder) { printf("FAIL digits keep their order\n"); ++g_fail; } else ++g_pass;
  }
  {
    // Brackets mirror inside an Arabic run. The logical order is "(" letter
    // ")", so the opening bracket sits at the right end of the visual line,
    // and it is drawn flipped so that it opens toward the letter: the glyph at
    // the right end is ")", and the closing bracket at the left end is "(".
    uint32_t vis[64];
    int n = arabicVisual("(\xD8\xA8)", vis, 64);
    bool placed = n == 3 && vis[0] == '(' && vis[2] == ')';
    if (!placed) { printf("FAIL bracket placement\n"); ++g_fail; } else ++g_pass;
  }

  {
    // Brackets around a Latin run inside an Arabic sentence. The digits keep
    // their order, and the pair still encloses them: the bracket to the left
    // of the 2 opens leftward, the one to the right of the 3 opens rightward.
    uint32_t vis[128];
    int n = arabicVisual("\xD8\xA7\xD9\x84\xD9\x85\xD8\xAC\xD9\x85\xD9\x88\xD8\xB9 (2+3) \xD9\x8A\xD8\xB3\xD8\xA7\xD9\x88\xD9\x8A",
                         vis, 128);
    int k = -1;
    for (int i = 0; i + 2 < n; ++i) {
      if (vis[i] == '2' && vis[i + 1] == '+' && vis[i + 2] == '3') k = i;
    }
    bool ok = k > 0 && k + 3 < n && vis[k - 1] == '(' && vis[k + 3] == ')';
    if (!ok) { printf("FAIL bracket pair around a Latin run\n"); ++g_fail; } else ++g_pass;
  }

  // ---- every letter in every form maps into the presentation block ------
  {
    int bad = 0;
    for (uint32_t cp = 0x0621; cp <= 0x064A; ++cp) {
      if (!isArabicLetter(cp)) continue;
      for (Form f : {Form::kIsolated, Form::kFinal, Form::kInitial, Form::kMedial}) {
        uint32_t p = presentationForm(cp, f);
        if (p < 0xFE70 || p > 0xFEFC) ++bad;
      }
    }
    if (bad) { printf("FAIL %d forms outside the presentation block\n", bad); ++g_fail; } else ++g_pass;
  }

  // ---- UTF-8 round trip --------------------------------------------------
  {
    const char* s = "\xD8\xB3\xD9\x84\xD8\xA7\xD9\x85";
    uint32_t cp;
    int used = utf8Decode(s, &cp);
    char back[8];
    int n = utf8Encode(cp, back);
    back[n] = '\0';
    if (used != 2 || cp != 0x0633 || strcmp(back, "\xD8\xB3") != 0) {
      printf("FAIL utf8 round trip\n");
      ++g_fail;
    } else {
      ++g_pass;
    }
  }

  printf("\n%d passed, %d failed\n", g_pass, g_fail);
  return g_fail == 0 ? 0 : 1;
}
