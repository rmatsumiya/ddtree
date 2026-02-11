#include "dependency_tree_printer.hpp"

#include <algorithm>

#include "elfinfo.hpp"
#include "node_label_formatter.hpp"

DependencyTreePrinter::DependencyTreePrinter(std::ostream &output,
                                             bool resolveSymlinks)
    : m_output(output), m_resolveSymlinks(resolveSymlinks) {}

DependencyNodeVisitor::VisitResult
DependencyTreePrinter::visit(const DependencyNode &node, std::uint32_t depth) {
  const auto ancestorStates = buildAncestorSiblingMap(node);
  if (depth > 0) {
    for (std::size_t i = 0; i + 1 < ancestorStates.size(); ++i) {
      m_output << (ancestorStates[i] ? "|   " : "    ");
    }
    const bool hasSibling =
        ancestorStates.empty() ? hasNextSibling(node) : ancestorStates.back();
    m_output << (hasSibling ? "+- " : "`- ");
  }
  m_output << formatNodeLabel(node) << '\n';
  return DependencyNodeVisitor::VisitResult::Continue;
}

bool DependencyTreePrinter::hasNextSibling(const DependencyNode &node) {
  auto parent = node.parent();
  if (!parent) {
    return false;
  }
  bool currentFound = false;
  for (const auto &sibling : parent->children()) {
    if (!sibling) {
      continue;
    }
    if (!currentFound) {
      if (sibling.get() == &node) {
        currentFound = true;
      }
      continue;
    }
    return true;
  }
  return false;
}

std::vector<bool>
DependencyTreePrinter::buildAncestorSiblingMap(const DependencyNode &node) {
  std::vector<bool> states;
  auto current = node.parent();
  const DependencyNode *child = &node;
  while (current) {
    // Track whether each ancestor still has siblings so connector characters
    // align.
    states.push_back(hasNextSibling(*child));
    child = current.get();
    current = current->parent();
  }
  std::reverse(states.begin(), states.end());
  return states;
}

std::string
DependencyTreePrinter::formatNodeLabel(const DependencyNode &node) const {
  return FormatDependencyNodeLabel(node, m_resolveSymlinks);
}
