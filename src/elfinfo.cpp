#include <filesystem>

#include <elf.h>
#include <fcntl.h>
#include <gelf.h>
#include <libelf.h>
#include <unistd.h>

#include "elfinfo.hpp"

namespace {
std::vector<std::string_view> ExtractPaths(const std::string &raw_paths,
                                           const char delimiter) {
  std::vector<std::string_view> paths;
  size_t start = 0;
  while (start <= raw_paths.size()) {
    const size_t end = raw_paths.find(delimiter, start);
    const size_t length =
        (end == std::string::npos) ? raw_paths.size() - start : end - start;
    paths.emplace_back(raw_paths.data() + start, length);
    if (end == std::string::npos) {
      break;
    }
    start = end + 1;
  }
  return paths;
}
} // namespace

void ElfInfo::parseELF(const int fd) {
  if (::elf_version(EV_CURRENT) == EV_NONE) {
    return;
  }
  auto *const elf = ::elf_begin(fd, ELF_C_READ, nullptr);
  if (elf == nullptr) {
    return;
  }
  GElf_Ehdr ehdr;
  const auto *const ehdr_ptr = ::gelf_getehdr(elf, &ehdr);
  if (ehdr_ptr == nullptr) {
    ::elf_end(elf);
    return;
  }
  m_architecture = ehdr.e_machine;
  m_osabi = ehdr.e_ident[EI_OSABI];
  m_abiversion = ehdr.e_ident[EI_ABIVERSION];
  m_is_valid = true;
  Elf_Scn *scn = nullptr;
  while ((scn = ::elf_nextscn(elf, scn)) != nullptr) {
    GElf_Shdr shdr;
    if (::gelf_getshdr(scn, &shdr) == nullptr) {
      continue;
    }
    if (shdr.sh_type != SHT_DYNAMIC) {
      continue;
    }
    const auto dynStrIndex = shdr.sh_link;
    if (dynStrIndex == SHN_UNDEF) {
      continue;
    }
    Elf_Data *data = ::elf_getdata(scn, nullptr);
    if (data == nullptr) {
      continue;
    }
    const size_t entry_count = shdr.sh_size / shdr.sh_entsize;
    for (size_t i = 0; i < entry_count; ++i) {
      GElf_Dyn dyn;
      if (::gelf_getdyn(data, static_cast<int>(i), &dyn) == nullptr) {
        continue;
      }
      const auto value = dyn.d_un.d_val;
      const auto *const str =
          ::elf_strptr(elf, static_cast<std::size_t>(dynStrIndex), value);
      if (str == nullptr) {
        continue;
      }
      if (dyn.d_tag == DT_RPATH) {
        m_rpath_raw = std::string(str);
      } else if (dyn.d_tag == DT_RUNPATH) {
        m_runpath_raw = std::string(str);
      } else if (dyn.d_tag == DT_NEEDED) {
        m_needed_libraries.emplace_back(str);
      }
    }
  }
  ::elf_end(elf);
}

ElfInfo::ElfInfo(const std::filesystem::path &file_path)
    : m_file_path(file_path), m_is_existing(false), m_is_valid(false),
      m_architecture(0), m_osabi(0), m_abiversion(0), m_rpath_raw(""),
      m_runpath_raw("") {
  std::error_code ec;
  const auto file_stat = std::filesystem::status(m_file_path, ec);
  if (ec) {
    return;
  }
  if (file_stat.type() == std::filesystem::file_type::not_found) {
    return;
  }
  m_is_existing = true;
  if (file_stat.type() != std::filesystem::file_type::regular) {
    return;
  }
  const int fd = ::open(m_file_path.c_str(), O_RDONLY);
  if (fd < 0) {
    return;
  }
  parseELF(fd);
  ::close(fd);
}

std::vector<std::string_view> ElfInfo::getRPath() const {
  return ExtractPaths(m_rpath_raw, ':');
}

std::vector<std::string_view> ElfInfo::getRunPath() const {
  return ExtractPaths(m_runpath_raw, ':');
}

std::vector<std::string> ElfInfo::getNeededLibraries() const {
  return m_needed_libraries;
}

bool ElfInfo::isExisting() const { return m_is_existing; }
bool ElfInfo::isValid() const { return m_is_valid; }
std::uint64_t ElfInfo::getArchitecture() const { return m_architecture; }
std::uint8_t ElfInfo::getOSABI() const { return m_osabi; }
std::uint8_t ElfInfo::getABIVersion() const { return m_abiversion; }
std::filesystem::path ElfInfo::getFilePath() const { return m_file_path; }
