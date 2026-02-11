#include "node_label_formatter.hpp"

#include <filesystem>

#include "dependency_node.hpp"
#include "elfinfo.hpp"

namespace {

std::string ResolvePath(const std::filesystem::path &path,
                        bool resolveSymlinks) {
  if (!resolveSymlinks) {
    return path.string();
  }
  try {
    return std::filesystem::canonical(path).string();
  } catch (const std::filesystem::filesystem_error &) {
    try {
      return std::filesystem::weakly_canonical(path).string();
    } catch (const std::filesystem::filesystem_error &) {
      return path.string();
    }
  }
}

} // namespace

std::string FormatDependencyNodeLabel(const DependencyNode &node,
                                      bool resolveSymlinks) {
  std::string label(node.name());
  label.append(" (");
  if (const auto &elf = node.getElfInfo()) {
    // Resolved paths make it easier to differentiate between soname symlinks
    // and their targets.
    label.append(ResolvePath(elf->getFilePath(), resolveSymlinks));
  } else {
    label.append("not found");
  }
  label.push_back(')');
  return label;
}
