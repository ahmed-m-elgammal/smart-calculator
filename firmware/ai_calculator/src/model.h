// The model client. One blocking execute() that works the same for every
// provider, wrapped by a start/poll pair so the UI never stalls on a socket.
#pragma once
#include "device_config.h"

namespace calc {

enum class ModelState { kIdle, kBusy, kDone, kFailed };

enum class ModelError {
  kNone,
  kNoWifi,
  kNoKey,
  kAuth,        // 401 / 403: key rejected
  kRateLimited, // 429
  kHttp,        // other 4xx / 5xx
  kNetwork,     // DNS, TLS, connection
  kTimeout,
  kParse,       // response was not the shape we expect
  kEmpty,       // provider answered with no text
  kCanceled,
};

struct ModelOutcome {
  ModelState state;
  ModelError error;
  int httpStatus;
  int attempts;
  char detail[96];          // short, user-facing reason
  char text[kMaxAnswer + 1];
  int textLen;
  bool truncated;           // provider hit the token cap
  unsigned long elapsedMs;
};

void modelReset();
bool modelStart(const DeviceConfig& cfg, const char* prompt);
ModelState modelState();
const ModelOutcome& modelOutcome();
void modelCancel();

// Blocking; used directly by the host tests and by the worker task.
bool modelExecute(const DeviceConfig& cfg, const char* prompt, ModelOutcome* out);

const char* modelErrorText(ModelError e);

}  // namespace calc
