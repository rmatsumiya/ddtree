#include "library_path_builder.hpp"

#include "ld_config_parser.hpp"

namespace {

// Splits LD_LIBRARY_PATH-style strings while skipping empty segments.
void AppendColonSeparatedPaths(const std::string &raw,
                               std::vector<std::string> &output) {
  if (raw.empty()) {
    return;
  }
  std::size_t start = 0;
  while (start <= raw.size()) {
    const auto pos = raw.find(':', start);
    const auto length =
        (pos == std::string::npos) ? raw.size() - start : pos - start;
    if (length > 0) {
      output.emplace_back(raw.substr(start, length));
    }
    if (pos == std::string::npos) {
      break;
    }
    start = pos + 1;
  }
}

} // namespace

std::vector<std::string>
BuildLibrarySearchPaths(const std::string &colonSeparatedPaths,
                        bool includeLdSoConf,
                        const std::filesystem::path &ldSoConfPath) {
  std::vector<std::string> paths;
  paths.reserve(16);
  AppendColonSeparatedPaths(colonSeparatedPaths, paths);
  if (includeLdSoConf) {
    // ld.so.conf entries are appended after explicit directories to match
    // ldconfig behavior.
    LdConfigParser parser(ldSoConfPath);
    auto ldSoDirs = parser.parse();
    paths.insert(paths.end(), ldSoDirs.begin(), ldSoDirs.end());
  }
  return paths;
}
