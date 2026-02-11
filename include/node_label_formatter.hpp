#pragma once

#include <string>

class DependencyNode;

std::string FormatDependencyNodeLabel(const DependencyNode &node,
                                      bool resolveSymlinks);
