// title_state.h — Toy Story 2's save-state section: whether it was saved in a level, where it resumes in the level
// loop.
#pragma once

#include "machine_state.h"

#include <optional>

class Core;

namespace ts2 {

class TitleState final : public psx::state::NativeStatePort {
public:
  // Renaming the section is a format change.
  [[nodiscard]] const char *sectionName() const override {
    return "ts2";
  }
  [[nodiscard]] std::uint32_t version() const override {
    return 2;
  }
  [[nodiscard]] std::uint32_t oldestVersion() const override {
    return 1; // held nothing
  }
  bool save(psx::platform::BlobWriter &out, std::string &error) const override;
  bool load(psx::platform::BlobReader &in, std::string &error) override;
  bool loadVersion(psx::platform::BlobReader &in, std::uint32_t fileVersion, std::string &error) override;
  // The restored frame does not follow the last one drawn.
  void restored(Core &core) override;

  explicit TitleState(Core &core) : core_(core) {}

private:
  Core &core_;
  std::optional<bool> savedInLevel_; // of the file being loaded
};

} // namespace ts2
