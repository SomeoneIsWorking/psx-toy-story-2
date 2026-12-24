// prompt_icons.h - the button pictures in the game's menus and signs, drawn as the key or button the player has set.
#pragma once

#include "outline_text.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

class Core;

namespace ts2 {

class PromptIcons final : public psx::present::OutlineGlyphs {
public:
  // The button pictures where the loaded screen's textures hold them now, one font for each texture page.
  std::span<const psx::present::OutlineFont> fonts(Core &core);
  [[nodiscard]] std::optional<std::uint8_t> glyphFont(std::uint32_t packet) const override;

private:
  struct Icon {
    std::uint32_t texel = 0; // the u, v and CLUT of the corner of the sprite that holds it
    std::uint8_t font = 0;
  };

  // A picture inside the sprite whose corner is at (`u`, `v`) with `clut`, on page `tpage`, drawn with
  // `columns` display columns a texel.
  void add(std::uint16_t tpage,
           std::uint16_t clut,
           std::uint8_t u,
           std::uint8_t v,
           double columns,
           psx::present::OutlineGlyph glyph);

  Core *core_ = nullptr;
  std::vector<Icon> icons_;
  std::array<std::vector<psx::present::OutlineGlyph>, psx::present::kMaxOutlineFonts> glyphs_;
  std::vector<psx::present::OutlineFont> fonts_;
};

} // namespace ts2
