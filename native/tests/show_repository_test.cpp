#include "storage/show_repository.h"

#include <filesystem>
#include <string>

int main() {
  std::filesystem::path directory = std::filesystem::temp_directory_path() / "lightsync-native-storage-test";
  std::filesystem::remove_all(directory);
  lightsync::ShowRepository repository(directory / "shows.json");
  if (!repository.Save("{\"shows\":[]}")) return 1;
  std::string value;
  if (!repository.Load(value)) return 2;
  if (value != "{\"shows\":[]}") return 3;
  std::filesystem::remove_all(directory);
  return 0;
}
