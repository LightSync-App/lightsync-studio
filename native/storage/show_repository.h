#pragma once

#include <filesystem>
#include <string>

namespace lightsync {

class ShowRepository {
public:
  explicit ShowRepository(std::filesystem::path filePath);

  bool Load(std::string& json);
  bool Save(const std::string& json);
  const std::filesystem::path& Path() const;

private:
  std::filesystem::path filePath_;
};

}  // namespace lightsync
