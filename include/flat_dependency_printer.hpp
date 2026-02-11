#pragma once

#include <cstdint>
#include <ostream>
#include <string>
#include <unordered_set>

#include "dependency_node.hpp"

class FlatDependencyPrinter : public DependencyNodeVisitor {
public:
  FlatDependencyPrinter(std::ostream &output, bool deduplicate,
                        bool resolveSymlinks);
  VisitResult visit(const DependencyNode &node, std::uint32_t depth) override;

private:
  std::ostream &m_output;
  bool m_deduplicate;
  bool m_resolveSymlinks;
  std::unordered_set<std::string> m_seen;
};
