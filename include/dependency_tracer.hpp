#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "dependency_node.hpp"
#include "elfinfo_factory.hpp"
#include "library_resolver.hpp"

class DependencyTracer {
public:
  DependencyTracer(std::filesystem::path rootFilePath,
                   std::shared_ptr<LibraryResolver> libraryResolver,
                   std::shared_ptr<ElfInfoFactory> elfFactory,
                   std::uint32_t maxDepth);
  DependencyTracer(const std::filesystem::path &rootFilePath,
                   const std::vector<std::string_view> &libraryPaths,
                   std::uint32_t maxDepth);
  std::shared_ptr<DependencyNode>
  trace(DependencyNodeVisitor *visitor = nullptr);

private:
  std::shared_ptr<LibraryResolver> m_libraryResolver;
  std::shared_ptr<ElfInfoFactory> m_elfFactory;
  std::filesystem::path m_rootFilePath;
  std::uint32_t m_maxDepth;
  std::unordered_set<std::string> m_visitedPaths;

  void traverse(const std::shared_ptr<DependencyNode> &node,
                std::uint32_t depth);
  [[nodiscard]] bool shouldStopAtDepth(std::uint32_t depth) const noexcept;
  bool markVisited(const std::filesystem::path &path);
  static std::string normalizePath(const std::filesystem::path &path);
};
