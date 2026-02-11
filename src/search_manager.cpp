#include "search_manager.hpp"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "elfinfo.hpp"

namespace {
std::filesystem::path SearchLibraryPath(const ElfInfo &, std::string_view) {
  return std::filesystem::path{};
}

// GNU/Linux treats OSABI 0 (System V) as a compatible wildcard, so mirror that.
bool IsOsAbiCompatible(std::uint8_t consumer, std::uint8_t provider) {
  return consumer == provider || consumer == 0 || provider == 0;
}

template <class Range>
std::filesystem::path SearchLibraryPath(const ElfInfo &elfInfo,
                                        std::string_view soname,
                                        const Range &dirs) {
  for (const auto &dir : dirs) {
    const auto filePath = std::filesystem::path(dir) / soname;
    ElfInfo candidate(filePath);
    if (candidate.isExisting() && candidate.isValid() &&
        candidate.getArchitecture() == elfInfo.getArchitecture() &&
        IsOsAbiCompatible(elfInfo.getOSABI(), candidate.getOSABI()) &&
        candidate.getABIVersion() <= elfInfo.getABIVersion()) {
      return filePath;
    }
  }
  return std::filesystem::path{};
}

template <class Range, class... Rest>
std::filesystem::path SearchLibraryPath(const ElfInfo &elfInfo,
                                        std::string_view soname,
                                        const Range &dirs, Rest &&...rest) {
  const auto filePath = SearchLibraryPath(elfInfo, soname, dirs);
  if (!filePath.empty()) {
    return filePath;
  }
  return SearchLibraryPath(elfInfo, soname, std::forward<Rest>(rest)...);
}

template <class Range>
std::vector<std::string>
ExtractOrigin(const Range &paths, std::string_view origin,
              std::string_view originToken = "$ORIGIN") {
  // Replace $ORIGIN tokens inside RPATH/RUNPATH entries so they can be searched
  // directly.
  std::vector<std::string> result;
  result.reserve(paths.size());
  for (const auto &path : paths) {
    std::string expanded(path);
    std::string::size_type pos = 0;
    while ((pos = expanded.find(originToken, pos)) != std::string::npos) {
      expanded.replace(pos, originToken.length(), origin);
      pos += origin.length();
    }
    result.push_back(std::move(expanded));
  }
  return result;
}
} // namespace

std::shared_ptr<ElfInfo>
CacheManager::getElfInfo(const std::filesystem::path &path) const {
  auto it = m_cache.find(std::filesystem::absolute(path));
  if (it != m_cache.end()) {
    return it->second;
  }
  return nullptr;
}

void CacheManager::addElfInfo(const std::shared_ptr<ElfInfo> &elfInfo) {
  if (!elfInfo) {
    return;
  }
  m_cache[std::filesystem::absolute(elfInfo->getFilePath())] = elfInfo;
}

SearchManager::SearchManager(const std::vector<std::string_view> &libraryPaths)
    : m_libraryPaths() {
  m_libraryPaths.reserve(libraryPaths.size());
  for (const auto path : libraryPaths) {
    if (!path.empty()) {
      m_libraryPaths.emplace_back(path);
    }
  }
}

std::shared_ptr<ElfInfo> SearchManager::resolve(const ElfInfo &elfInfo,
                                                std::string_view soname) {
  const auto origin = elfInfo.getFilePath().parent_path().string();
  const auto rpathWithOrigin = ExtractOrigin(elfInfo.getRPath(), origin);
  const auto runpathWithOrigin = ExtractOrigin(elfInfo.getRunPath(), origin);
  // Search order loosely follows the ELF loader: DT_RPATH, user-supplied paths,
  // DT_RUNPATH.
  const auto found_path = SearchLibraryPath(elfInfo, soname, rpathWithOrigin,
                                            m_libraryPaths, runpathWithOrigin);
  if (found_path.empty()) {
    return nullptr;
  }
  auto cached_elf_info = m_cacheManager.getElfInfo(found_path);
  if (cached_elf_info != nullptr) {
    return cached_elf_info;
  }
  auto new_elf_info = std::make_shared<ElfInfo>(found_path);
  if (!new_elf_info->isExisting() || !new_elf_info->isValid()) {
    return nullptr;
  }
  m_cacheManager.addElfInfo(new_elf_info);
  return new_elf_info;
}
