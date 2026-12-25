#include "storage/show_repository.h"

#include <fstream>
#include <iterator>
#include <system_error>

namespace lightsync {

ShowRepository::ShowRepository(std::filesystem::path filePath)
    : filePath_(std::move(filePath)) {
}

const std::filesystem::path& ShowRepository::Path() const {
  return filePath_;
}

bool ShowRepository::Load(std::string& json) {
  std::error_code error;
  if (!std::filesystem::exists(filePath_, error) || error) {
    json.clear();
    return true;
  }
  std::ifstream input(filePath_, std::ios::binary);
  if (!input) {
    return false;
  }
  json.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
  return input.good() || input.eof();
}

bool ShowRepository::Save(const std::string& json) {
  std::error_code error;
  std::filesystem::create_directories(filePath_.parent_path(), error);
  if (error) {
    return false;
  }

  std::filesystem::path temporary = filePath_;
  temporary += ".tmp";
  {
    std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
    if (!output) {
      return false;
    }
    output.write(json.data(), static_cast<std::streamsize>(json.size()));
    output.flush();
    if (!output) {
      return false;
    }
  }

  std::error_code replaceError;
  std::filesystem::rename(temporary, filePath_, replaceError);
  if (replaceError) {
    std::filesystem::remove(filePath_, replaceError);
    replaceError.clear();
    std::filesystem::rename(temporary, filePath_, replaceError);
    if (replaceError) {
      std::filesystem::remove(temporary, replaceError);
      return false;
    }
  }
  return true;
}

}  // namespace lightsync
