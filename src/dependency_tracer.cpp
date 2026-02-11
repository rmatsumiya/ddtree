#include "dependency_tracer.hpp"

#include <memory>
#include <stdexcept>
#include <utility>

#include "elfinfo.hpp"
#include "search_manager.hpp"

DependencyTracer::DependencyTracer(
    std::filesystem::path rootFilePath,
    std::shared_ptr<LibraryResolver> libraryResolver,
    std::shared_ptr<ElfInfoFactory> elfFactory, std::uint32_t maxDepth)
    : m_libraryResolver(std::move(libraryResolver)),
      m_elfFactory(std::move(elfFactory)),
      m_rootFilePath(std::filesystem::absolute(std::move(rootFilePath))),
      m_maxDepth(maxDepth), m_visitedPaths() {
  if (!m_libraryResolver) {
    throw std::invalid_argument("libraryResolver must not be null");
  }
  if (!m_elfFactory) {
    throw std::invalid_argument("elfFactory must not be null");
  }
}

DependencyTracer::DependencyTracer(
    const std::filesystem::path &rootFilePath,
    const std::vector<std::string_view> &libraryPaths, std::uint32_t maxDepth)
    : DependencyTracer(rootFilePath,
                       std::make_shared<SearchManager>(libraryPaths),
                       std::make_shared<DefaultElfInfoFactory>(), maxDepth) {}

std::shared_ptr<DependencyNode>
DependencyTracer::trace(DependencyNodeVisitor *visitor) {
  m_visitedPaths.clear();
  // Each trace starts from a freshly constructed ELF descriptor of the root
  // binary.
  auto rootElf = m_elfFactory->create(m_rootFilePath);
  if (!rootElf || !rootElf->isExisting() || !rootElf->isValid()) {
    return nullptr;
  }
  auto rootNode = std::make_shared<DependencyNode>(
      rootElf->getFilePath().filename().string(), rootElf);
  markVisited(rootElf->getFilePath());
  traverse(rootNode, 0);
  if (visitor) {
    rootNode->accept(*visitor);
  }
  return rootNode;
}

void DependencyTracer::traverse(const std::shared_ptr<DependencyNode> &node,
                                std::uint32_t depth) {
  if (!node || shouldStopAtDepth(depth)) {
    return;
  }
  const auto elfInfo = node->getElfInfo();
  if (!elfInfo) {
    return;
  }

  for (const auto &neededLib : elfInfo->getNeededLibraries()) {
    // Resolve each DT_NEEDED entry relative to the currently visited ELF.
    auto dependencyElf = m_libraryResolver->resolve(*elfInfo, neededLib);
    const bool isResolved = dependencyElf && dependencyElf->isExisting() &&
                            dependencyElf->isValid();

    auto childNode = std::make_shared<DependencyNode>(
        neededLib, isResolved ? dependencyElf : nullptr, node);
    node->addChild(childNode);

    if (!isResolved) {
      continue;
    }

    // Avoid infinite recursion by stopping when a file path was already
    // visited.
    const bool isNewDependency = markVisited(dependencyElf->getFilePath());
    if (isNewDependency) {
      traverse(childNode, depth + 1);
    }
  }
}

bool DependencyTracer::shouldStopAtDepth(std::uint32_t depth) const noexcept {
  return m_maxDepth != 0 && depth >= m_maxDepth;
}

bool DependencyTracer::markVisited(const std::filesystem::path &path) {
  return m_visitedPaths.insert(normalizePath(path)).second;
}

std::string DependencyTracer::normalizePath(const std::filesystem::path &path) {
  try {
    return std::filesystem::weakly_canonical(path).string();
  } catch (const std::filesystem::filesystem_error &) {
    return std::filesystem::absolute(path).string();
  }
}
