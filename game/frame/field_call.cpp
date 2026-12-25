#include "frame/field_call.h"

#include "blob_codec.h"
#include "core.h"

#include <cstdlib>
#include <lucent/log.h>
#include <utility>
#include <vector>

namespace ts2 {

void FieldCall::begin(Core &core, const GuestCall &call) {
  owner_ = std::string{call.owner};
  fields_ = 0;
  publishCallArguments(core, call);
  call_.begin(
      core, call.owner, psx::cpu::GuestCallSite{call.address, call.returnAddress}, psx::cpu::kUnboundedCallTurns);
}

FieldCall::Step FieldCall::advance(Core &core) {
  (void)core;
  for (;;) {
    const psx::cpu::CallStep step = call_.advance();
    switch (step.outcome) {
    case psx::cpu::CallOutcome::Returned:
      lucent::info("ts2-execution",
                   "guest call {} returned after {} display field(s) in {} turn(s)",
                   owner_,
                   fields_,
                   step.turns);
      return Step::returned;
    case psx::cpu::CallOutcome::Suspended:
      if (step.reason == psx::cpu::ExecutionExitReason::BudgetExhausted) {
        continue;
      }
      if (step.reason == psx::cpu::ExecutionExitReason::FrameBoundary) {
        ++fields_;
        return Step::fieldBoundary;
      }
      return Step::hostSlice;
    case psx::cpu::CallOutcome::Refused:
      lucent::error("ts2-execution",
                    "guest call {} at 0x{:08X} refused after {} host turn(s) and {} cycles at 0x{:08X}: {}",
                    owner_,
                    call_.entry(),
                    step.turns,
                    step.cycles,
                    step.guestPc,
                    step.detail);
      std::abort();
    }
  }
}

void FieldCall::giveUp() {
  call_ = psx::cpu::ResumableGuestCall{};
}

void FieldCall::save(psx::platform::BlobWriter &out) const {
  call_.save(out);
  out.array(owner_.data(), owner_.size());
  out.u32(fields_);
}

bool FieldCall::load(Core &core, psx::platform::BlobReader &in, std::string &error) {
  FieldCall call;
  if (!call.call_.load(core, in, error)) {
    return false;
  }
  std::vector<std::uint8_t> owner;
  in.blob(owner);
  call.owner_.assign(owner.begin(), owner.end());
  call.fields_ = in.u32();
  if (!in.decoded("field call", error)) {
    return false;
  }
  *this = std::move(call);
  return true;
}

} // namespace ts2