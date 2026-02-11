#pragma once

#include <memory>
#include <string_view>

class ElfInfo;

class LibraryResolver {
public:
  virtual ~LibraryResolver() = default;
  virtual std::shared_ptr<ElfInfo> resolve(const ElfInfo &elfInfo,
                                           std::string_view soname) = 0;
};
