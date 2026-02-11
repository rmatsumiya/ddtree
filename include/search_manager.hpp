#pragma once
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "elfinfo.hpp"
#include "library_resolver.hpp"

class CacheManager {
public:
  std::shared_ptr<ElfInfo> getElfInfo(const std::filesystem::path &path) const;
  void addElfInfo(const std::shared_ptr<ElfInfo> &elfInfo);

private:
  mutable std::map<std::filesystem::path, std::shared_ptr<ElfInfo>> m_cache;
};

class SearchManager final : public LibraryResolver {
public:
  explicit SearchManager(const std::vector<std::string_view> &libraryPaths);
  std::shared_ptr<ElfInfo> resolve(const ElfInfo &elfInfo,
                                   std::string_view soname) override;

private:
  std::vector<std::string> m_libraryPaths;
  CacheManager m_cacheManager{};
};
