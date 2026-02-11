#include "ld_config_parser.hpp"

#include <cctype>
#include <fstream>
#include <glob.h>
#include <string_view>
#include <system_error>
#include <utility>

namespace {

// Mirrors ldconfig's whitespace trimming to keep tokenization predictable.
std::string TrimCopy(std::string_view text) {
  const auto begin = text.find_first_not_of(" \t\r\n");
  if (begin == std::string_view::npos) {
    return {};
  }
  const auto end = text.find_last_not_of(" \t\r\n");
  return std::string{text.substr(begin, end - begin + 1)};
}

bool IsIncludeDirective(std::string_view line) {
  constexpr std::string_view keyword = "include";
  if (line.size() < keyword.size()) {
    return false;
  }
  if (line.compare(0, keyword.size(), keyword) != 0) {
    return false;
  }
  if (line.size() == keyword.size()) {
    return true;
  }
  return std::isspace(static_cast<unsigned char>(line[keyword.size()]));
}

bool IsHwCapDirective(std::string_view line) {
  constexpr std::string_view keyword = "hwcap";
  return line.rfind(keyword, 0) == 0;
}

std::filesystem::path ResolveRelativePath(const std::filesystem::path &baseDir,
                                          std::string_view token) {
  std::filesystem::path pathValue{std::string(token)};
  if (pathValue.is_absolute() || baseDir.empty()) {
    return pathValue;
  }
  return baseDir / pathValue;
}

std::string NormalizePathString(const std::filesystem::path &path) {
  try {
    return std::filesystem::weakly_canonical(path).string();
  } catch (const std::filesystem::filesystem_error &) {
    try {
      return std::filesystem::absolute(path).lexically_normal().string();
    } catch (const std::filesystem::filesystem_error &) {
      return path.lexically_normal().string();
    }
  }
}

std::vector<std::filesystem::path>
ExpandIncludePattern(const std::filesystem::path &pattern) {
  std::vector<std::filesystem::path> matches;
  glob_t globResult{};
  const int status = glob(pattern.c_str(), 0, nullptr, &globResult);
  if (status == 0) {
    for (size_t i = 0; i < globResult.gl_pathc; ++i) {
      matches.emplace_back(globResult.gl_pathv[i]);
    }
  }
  globfree(&globResult);
  return matches;
}

} // namespace

LdConfigParser::LdConfigParser(std::filesystem::path rootConfig)
    : m_rootConfig(std::move(rootConfig)) {}

std::vector<std::string> LdConfigParser::parse() const {
  std::vector<std::string> directories;
  std::unordered_set<std::string> visitedConfigs;
  std::unordered_set<std::string> emittedDirs;
  // The parser recurses into `include` directives, so keep track of
  // already-visited files.
  parseFile(m_rootConfig, visitedConfigs, emittedDirs, directories);
  return directories;
}

void LdConfigParser::parseFile(const std::filesystem::path &configPath,
                               std::unordered_set<std::string> &visitedConfigs,
                               std::unordered_set<std::string> &emittedDirs,
                               std::vector<std::string> &directories) const {
  std::error_code ec;
  if (!std::filesystem::exists(configPath, ec)) {
    return;
  }
  const auto normalizedFile = NormalizePathString(configPath);
  if (normalizedFile.empty()) {
    return;
  }
  if (!visitedConfigs.insert(normalizedFile).second) {
    return;
  }
  std::ifstream input(normalizedFile);
  if (!input) {
    return;
  }
  const auto baseDir = std::filesystem::path(normalizedFile).parent_path();
  std::string line;
  while (std::getline(input, line)) {
    const auto commentPos = line.find('#');
    if (commentPos != std::string::npos) {
      line.erase(commentPos);
    }
    auto trimmed = TrimCopy(line);
    if (trimmed.empty()) {
      continue;
    }
    std::string_view trimmedView(trimmed);
    if (IsIncludeDirective(trimmedView)) {
      constexpr std::string_view keyword = "include";
      auto remainder = trimmedView.substr(keyword.size());
      auto patternToken = TrimCopy(remainder);
      if (patternToken.empty()) {
        continue;
      }
      const auto includePattern = ResolveRelativePath(baseDir, patternToken);
      for (const auto &includePath : ExpandIncludePattern(includePattern)) {
        parseFile(includePath, visitedConfigs, emittedDirs, directories);
      }
      continue;
    }
    if (IsHwCapDirective(trimmedView)) {
      continue;
    }
    // Non-directive lines represent directories that should be appended
    // verbatim.
    const auto candidatePath = ResolveRelativePath(baseDir, trimmedView);
    const auto normalizedDir = NormalizePathString(candidatePath);
    if (normalizedDir.empty()) {
      continue;
    }
    if (emittedDirs.insert(normalizedDir).second) {
      directories.emplace_back(normalizedDir);
    }
  }
}
