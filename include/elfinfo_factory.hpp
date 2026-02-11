#pragma once

#include <filesystem>
#include <memory>

class ElfInfo;

class ElfInfoFactory {
public:
  virtual ~ElfInfoFactory() = default;
  virtual std::shared_ptr<ElfInfo>
  create(const std::filesystem::path &path) = 0;
};

class DefaultElfInfoFactory final : public ElfInfoFactory {
public:
  std::shared_ptr<ElfInfo> create(const std::filesystem::path &path) override;
};
