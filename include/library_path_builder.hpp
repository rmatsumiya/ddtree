#pragma once

#include <filesystem>
#include <string>
#include <vector>

std::vector<std::string>
BuildLibrarySearchPaths(const std::string &colonSeparatedPaths,
                        bool includeLdSoConf,
                        const std::filesystem::path &ldSoConfPath);
