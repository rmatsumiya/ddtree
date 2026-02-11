#pragma once

#include <cstdint>
#include <ostream>
#include <vector>

#include "dependency_node.hpp"

class DependencyTreePrinter : public DependencyNodeVisitor {
public:
  explicit DependencyTreePrinter(std::ostream &output,
                                 bool resolveSymlinks = false);
  VisitResult visit(const DependencyNode &node, std::uint32_t depth) override;

private:
  std::ostream &m_output;
  bool m_resolveSymlinks;

  static bool hasNextSibling(const DependencyNode &node);
  static std::vector<bool> buildAncestorSiblingMap(const DependencyNode &node);
  std::string formatNodeLabel(const DependencyNode &node) const;
};
