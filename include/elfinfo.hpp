#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

class ElfInfo {
public:
  explicit ElfInfo(const std::filesystem::path &file_path);
  bool isExisting() const;
  bool isValid() const;
  std::uint64_t getArchitecture() const;
  std::uint8_t getOSABI() const;
  std::uint8_t getABIVersion() const;
  std::filesystem::path getFilePath() const;
  std::vector<std::string_view> getRPath() const;
  std::vector<std::string_view> getRunPath() const;
  std::vector<std::string> getNeededLibraries() const;

private:
  std::filesystem::path m_file_path;
  bool m_is_existing;
  bool m_is_valid;
  std::uint64_t m_architecture;
  std::uint8_t m_osabi;
  std::uint8_t m_abiversion;
  std::string m_rpath_raw;
  std::string m_runpath_raw;
  std::vector<std::string> m_needed_libraries;
  void parseELF(const int fd);
};
