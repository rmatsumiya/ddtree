#include "flat_dependency_printer.hpp"

#include "node_label_formatter.hpp"

FlatDependencyPrinter::FlatDependencyPrinter(std::ostream &output,
                                             bool deduplicate,
                                             bool resolveSymlinks)
    : m_output(output), m_deduplicate(deduplicate),
      m_resolveSymlinks(resolveSymlinks), m_seen() {}

DependencyNodeVisitor::VisitResult
FlatDependencyPrinter::visit(const DependencyNode &node, std::uint32_t) {
  auto label = FormatDependencyNodeLabel(node, m_resolveSymlinks);
  if (m_deduplicate) {
    // Skip nodes we already printed when operating in "set" mode.
    if (!m_seen.insert(label).second) {
      return DependencyNodeVisitor::VisitResult::Continue;
    }
  }
  m_output << label << '\n';
  return DependencyNodeVisitor::VisitResult::Continue;
}
