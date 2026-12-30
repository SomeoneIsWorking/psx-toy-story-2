// title_state.h — Toy Story 2's save-state section: the frame driver's place in the outer loop with the guest call it
// has suspended, and the state of the native screens, so a state resumes anywhere.
#pragma once

#include "machine_state.h"

#include <memory>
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
    return 4;
  }
  [[nodiscard]] std::uint32_t oldestVersion() const override {
    return 1; // 1 held nothing, 2 only whether a level ran, 3 not what the levels keep
  }
  bool save(psx::platform::BlobWriter &out, std::string &error) const override;
  bool load(psx::platform::BlobReader &in, std::string &error) override;
  bool loadVersion(psx::platform::BlobReader &in, std::uint32_t fileVersion, std::string &error) override;
  // The restored frame does not follow the last one drawn.
  void restored(Core &core) override;

  explicit TitleState(Core &core);
  ~TitleState() override;

private:
  struct Resume;

  Core &core_;
  // Of the file being loaded, taken up by restored().
  std::optional<bool> savedInLevel_;
  std::unique_ptr<Resume> resume_; // null for a file older than version 3
};

} // namespace ts2
