#include "render/prompt_icons.h"

#include "core.h"
#include "frame/frame_driver.h"
#include "game.h"
#include "gpu_device.h"
#include "host_input.h"

#include <algorithm>

namespace ts2 {
namespace {

using namespace psx::input;

// The sprite sets (the decomp's docs/notes/prompts.md): a pointer to each set's record.
constexpr std::uint32_t kSpriteSets = 0x800BB0C8u;
constexpr std::uint32_t kSetTexturePage = 4u;
constexpr std::uint32_t kSetClut = 6u;
constexpr std::uint32_t kSetFrames = 8u; // u and v of each frame

constexpr std::uint32_t kLevelButtons = 0x26u; // the pause menu and the signs: Triangle, Cross
constexpr std::uint32_t kLoadingLine = 0x80u;  // the level card's line: LOADING..., then PRESS and Cross
constexpr std::uint16_t kIconSize = 16u;

// Display columns a texel is stretched over on the screens 512 columns wide.
constexpr double kLevelColumns = 512.0 / 320.0;
constexpr double kMenuColumns = 22.0 / 16.0;
constexpr int kTitleMenuWidth = 320;

// Where Cross lies in the PRESS line, with the clear texels beside it.
constexpr std::uint16_t kPressCrossU = 156u;
constexpr std::uint16_t kPressCrossWidth = 27u;

// The front end's font page: its texture page and first CLUT, and its row of buttons with their own CLUT.
constexpr std::uint32_t kMenuFontPage = 0x800CD310u;
constexpr std::uint32_t kMenuFontClut = 0x800CD312u;
constexpr std::uint16_t kMenuButtonClut = 5u;
constexpr std::uint8_t kMenuButtonU = 0x40u;
constexpr std::uint8_t kMenuButtonV = 0x40u;
constexpr std::array kMenuButtons{kButtonSquare, kButtonCross, kButtonTriangle, kButtonCircle};

} // namespace

void PromptIcons::add(std::uint16_t tpage,
                      std::uint16_t clut,
                      std::uint8_t u,
                      std::uint8_t v,
                      double columns,
                      psx::present::OutlineGlyph glyph) {
  psx::gpu::TexPage page = psx::gpu::decodeTexPage(tpage);
  page.blend = 0;
  if (page.depth != psx::gpu::TexDepth::Indexed4) {
    return;
  }
  const auto at = std::ranges::find_if(fonts_, [&page](const psx::present::OutlineFont &font) {
    return font.page.x == page.x && font.page.y == page.y;
  });
  const auto font = static_cast<std::size_t>(at - fonts_.begin());
  if (font == glyphs_.size()) {
    return;
  }
  if (at == fonts_.end()) {
    fonts_.push_back({.page = page,
                      .textFace = "FiraSans-Regular.ttf",
                      .symbolFace = "FiraSans-Regular.ttf",
                      .texelColumns = columns});
  }
  glyph.face = psx::present::OutlineFace::Prompt;
  glyph.padArt = true;
  glyphs_[font].push_back(glyph);
  icons_.push_back(
      {.texel = u | std::uint32_t{v} << 8 | std::uint32_t{clut} << 16, .font = static_cast<std::uint8_t>(font)});
}

std::span<const psx::present::OutlineFont> PromptIcons::fonts(Core &core) {
  core_ = &core;
  icons_.clear();
  fonts_.clear();
  for (std::vector<psx::present::OutlineGlyph> &glyphs : glyphs_) {
    glyphs.clear();
  }

  const std::uint32_t buttons = core.mem_r32(kSpriteSets + kLevelButtons * 4u);
  if (buttons != 0u) {
    constexpr std::array kFrames{kButtonTriangle, kButtonCross};
    for (std::uint32_t frame = 0; frame < kFrames.size(); ++frame) {
      const std::uint8_t u = core.mem_r8(buttons + kSetFrames + frame * 2u);
      const std::uint8_t v = core.mem_r8(buttons + kSetFrames + frame * 2u + 1u);
      add(core.mem_r16(buttons + kSetTexturePage),
          core.mem_r16(buttons + kSetClut),
          u,
          v,
          kLevelColumns,
          {.u = u, .v = v, .width = kIconSize, .height = kIconSize, .button = kFrames[frame]});
    }
  }

  const std::uint32_t line = core.mem_r32(kSpriteSets + kLoadingLine * 4u);
  if (line != 0u) {
    const std::uint8_t u = core.mem_r8(line + kSetFrames);
    const std::uint8_t v = core.mem_r8(line + kSetFrames + 1u);
    add(core.mem_r16(line + kSetTexturePage),
        core.mem_r16(line + kSetClut),
        u,
        v,
        1,
        {.u = static_cast<std::uint16_t>(u + kPressCrossU),
         .v = v,
         .width = kPressCrossWidth,
         .height = kIconSize,
         .button = kButtonCross});
  }

  // The words of the font page belong to the front end's module; a level's code leaves other things there.
  if (auto *driver = core.game->frameDriverIf<FrameDriver>(); driver == nullptr || !driver->inLevel(core)) {
    // The title menu is 320 columns wide and draws them as they are.
    const double columns = core.gpuDevice().displayArea().width > kTitleMenuWidth ? kMenuColumns : 1;
    const auto clut = static_cast<std::uint16_t>(core.mem_r16(kMenuFontClut) + kMenuButtonClut);
    for (std::size_t button = 0; button < kMenuButtons.size(); ++button) {
      const auto u = static_cast<std::uint8_t>(kMenuButtonU + button * kIconSize);
      add(core.mem_r16(kMenuFontPage),
          clut,
          u,
          kMenuButtonV,
          columns,
          {.u = u, .v = kMenuButtonV, .width = kIconSize, .height = kIconSize, .button = kMenuButtons.at(button)});
    }
  }

  for (std::size_t font = 0; font < fonts_.size(); ++font) {
    fonts_[font].glyphs = glyphs_[font];
  }
  return fonts_;
}

// The menus draw a picture as a sprite (GP0 64h to 67h) or a flat textured quad (2Ch to 2Fh), the levels as a quad.
// Both hold the texel two words past the command, the first word of the packet.
std::optional<std::uint8_t> PromptIcons::glyphFont(std::uint32_t packet) const {
  if (core_ == nullptr) {
    return std::nullopt;
  }
  const std::uint32_t shape = core_->mem_r32(packet + 4u) >> 26;
  if (shape != 0x2Cu >> 2 && shape != 0x64u >> 2) {
    return std::nullopt;
  }
  const auto at = std::ranges::find(icons_, core_->mem_r32(packet + 12u), &Icon::texel);
  return at == icons_.end() ? std::nullopt : std::optional(at->font);
}

} // namespace ts2
