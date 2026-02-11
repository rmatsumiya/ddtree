#include "dependency_node.hpp"

#include <utility>

DependencyNode::DependencyNode(std::string name,
                               std::shared_ptr<ElfInfo> elfInfo,
                               std::shared_ptr<DependencyNode> parent)
    : m_name(std::move(name)), m_parent(std::move(parent)), m_children(),
      m_elfInfo(std::move(elfInfo)) {}

std::string_view DependencyNode::name() const noexcept { return m_name; }

std::shared_ptr<DependencyNode> DependencyNode::parent() const noexcept {
  return m_parent.lock();
}

const std::vector<std::shared_ptr<DependencyNode>> &
DependencyNode::children() const noexcept {
  return m_children;
}

void DependencyNode::addChild(std::shared_ptr<DependencyNode> child) {
  if (child) {
    m_children.emplace_back(std::move(child));
  }
}

const std::shared_ptr<ElfInfo> &DependencyNode::getElfInfo() const noexcept {
  return m_elfInfo;
}

bool DependencyNode::accept(DependencyNodeVisitor &visitor,
                            std::uint32_t depth) const {
  const auto result = visitor.visit(*this, depth);
  if (result == DependencyNodeVisitor::VisitResult::Stop) {
    return false;
  }
  if (result == DependencyNodeVisitor::VisitResult::SkipChildren) {
    return true;
  }
  for (const auto &child : m_children) {
    if (child && !child->accept(visitor, depth + 1)) {
      return false;
    }
  }
  return true;
}
