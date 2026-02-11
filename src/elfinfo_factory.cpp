#include "elfinfo_factory.hpp"

#include <memory>

#include "elfinfo.hpp"

std::shared_ptr<ElfInfo>
DefaultElfInfoFactory::create(const std::filesystem::path &path) {
  return std::make_shared<ElfInfo>(path);
}
