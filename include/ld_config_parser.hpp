#pragma once

#include <filesystem>
#include <string>
#include <unordered_set>
#include <vector>

class LdConfigParser {
public:
  explicit LdConfigParser(std::filesystem::path rootConfig);
  std::vector<std::string> parse() const;

private:
  std::filesystem::path m_rootConfig;
  void parseFile(const std::filesystem::path &configPath,
                 std::unordered_set<std::string> &visitedConfigs,
                 std::unordered_set<std::string> &emittedDirs,
                 std::vector<std::string> &directories) const;
};
