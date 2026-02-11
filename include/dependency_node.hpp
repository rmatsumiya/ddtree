#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "elfinfo.hpp"

class DependencyNodeVisitor;

class DependencyNode {
private:
  std::string m_name;
  std::weak_ptr<DependencyNode> m_parent;
  std::vector<std::shared_ptr<DependencyNode>> m_children;
  std::shared_ptr<ElfInfo> m_elfInfo;

public:
  explicit DependencyNode(std::string name,
                          std::shared_ptr<ElfInfo> elfInfo = nullptr,
                          std::shared_ptr<DependencyNode> parent = nullptr);
  std::string_view name() const noexcept;
  std::shared_ptr<DependencyNode> parent() const noexcept;
  const std::vector<std::shared_ptr<DependencyNode>> &children() const noexcept;
  void addChild(std::shared_ptr<DependencyNode> child);
  const std::shared_ptr<ElfInfo> &getElfInfo() const noexcept;
  bool accept(DependencyNodeVisitor &visitor, std::uint32_t depth = 0) const;
};

class DependencyNodeVisitor {
public:
  enum class VisitResult { Continue, SkipChildren, Stop };
  virtual ~DependencyNodeVisitor() = default;
  virtual VisitResult visit(const DependencyNode &node,
                            std::uint32_t depth) = 0;
};
