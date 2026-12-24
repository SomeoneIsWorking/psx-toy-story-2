#include "render/hud_sides.h"

#include "core.h"
#include "execution_exit.h"
#include "facts/guest_facts.h"
#include "native_dispatch.h"
#include "runtime/session.h"

namespace ts2 {
namespace {

constexpr std::uint32_t kHud = 0x80074F80u;
constexpr std::uint32_t kSlide = 0x80074DECu; // (element)

enum class Side : std::uint8_t { Centre, Left, Right };

constexpr std::array<Side, 10> kSides{
    Side::Left,   // lives
    Side::Right,  // battery
    Side::Left,   // coins
    Side::Right,  // the gauge at the bottom
    Side::Right,  // the gadget beside it, with its time or its charge
    Side::Right,  // the power-ups beside the battery
    Side::Centre, // the race's lap and countdown
    Side::Centre, // the opponent's energy
    Side::Right,
    Side::Right,
};

} // namespace

void HudSides::begin(bool kept) {
  if (!kept) {
    return;
  }
  if (!drawn_) {
    elements_ = {};
  }
  drawn_ = false;
}

void HudSides::end(std::uint32_t cursor) {
  if (current_ != kElements) {
    elements_[current_].end = cursor;
    current_ = kElements;
  }
}

void HudSides::slide(Core *core) {
  HudSides &self = session(*core).hudSides;
  const std::uint32_t cursor = core->mem_r32(facts::kPacketCursor);
  self.end(cursor);
  if (core->r[4] < kElements) {
    self.current_ = core->r[4];
    self.elements_[self.current_].first = cursor;
  }
  psx::cpu::callOriginalToReturn(*core, kSlide, psx::cpu::ExecutionBudget::currentTurn(*core), "hud element slide");
}

void HudSides::draw(Core *core) {
  HudSides &self = session(*core).hudSides;
  self.elements_ = {};
  self.current_ = kElements;
  psx::cpu::callOriginalToReturn(*core, kHud, psx::cpu::ExecutionBudget::currentTurn(*core), "hud");
  self.end(core->mem_r32(facts::kPacketCursor));
  self.drawn_ = true;
}

void HudSides::place(Core &core, std::uint32_t root) const {
  // The lives stand at the top left, the one corner without a touch control.
  const psx::present::HorizontalMargins top = psx::present::hudMargins(core, psx::present::HudRow::Top);
  const psx::present::HorizontalMargins other = psx::present::hudMargins(core);
  for (std::size_t element = 0; element != kElements; ++element) {
    if (kSides[element] != Side::Centre) {
      const psx::present::HorizontalMargins &edges = element == 0 ? top : other;
      psx::present::moveHudElement(
          core, root, elements_[element], kSides[element] == Side::Left ? -edges.left : edges.right);
    }
  }
}

void HudSides::install(Core &core) {
  psx::cpu::installNativeOverride(core, kHud, "hud-sides", &draw);
  psx::cpu::installNativeOverride(core, kSlide, "hud-element-slide", &slide);
}

} // namespace ts2
