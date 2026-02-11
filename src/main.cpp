#include <algorithm>
#include <cctype>
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <cxxopts.hpp>

#include "dependency_tracer.hpp"
#include "dependency_tree_printer.hpp"
#include "flat_dependency_printer.hpp"
#include "library_path_builder.hpp"

namespace {

// Supported renderers for the collected dependency graph.
enum class OutputFormat { Tree, List, Set };

// Normalizes user input and maps it onto an OutputFormat token.
std::optional<OutputFormat> ParseOutputFormat(std::string value) {
  std::transform(
      value.begin(), value.end(), value.begin(),
      [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
  if (value == "tree") {
    return OutputFormat::Tree;
  }
  if (value == "list") {
    return OutputFormat::List;
  }
  if (value == "set") {
    return OutputFormat::Set;
  }
  return std::nullopt;
}

} // namespace

int main(int argc, const char *const argv[]) {
  cxxopts::options options("ddtree", "A tool for displaying a dependency tree "
                                     "for a given ELF-formatted binary.");
  // Keep the CLI readable by grouping every option in a single declaration
  // block.
  options.add_options()("h,help", "Print usage")("v,version",
                                                 "Print version information")(
      "binary", "The binary to analyze", cxxopts::value<std::string>())(
      "librarypath",
      "Colon-separated list of directories to search for libraries",
      cxxopts::value<std::string>()->env("LD_LIBRARY_PATH")->default_value(""))(
      "max-depth", "Maximum depth of the dependency tree, 0 means unlimited",
      cxxopts::value<int>()->default_value("0"))(
      "use-ldconfig",
      "Whether to parse ld.so.conf for additional library paths (true/false)",
      cxxopts::value<bool>()->default_value("true"))(
      "ldconfig-path", "Path to ld.so.conf",
      cxxopts::value<std::string>()->default_value("/etc/ld.so.conf"))(
      "resolve-symlinks",
      "Resolve symlinks when displaying library paths (true/false)",
      cxxopts::value<bool>()->default_value("false"))(
      "output-format", "Output format: tree (default), list, or set",
      cxxopts::value<std::string>()->default_value("tree"));
  options.parse_positional({"binary"});
  auto result = options.parse(argc, argv);
  if (result.count("help")) {
    std::cout << options.help() << std::endl;
    return 0;
  }
  if (result.count("version")) {
    std::cout << "ddtree version 0.1.0" << std::endl;
    return 0;
  }
  if (!result.count("binary")) {
    std::cerr << "Error: No binary specified." << std::endl;
    std::cout << options.help() << std::endl;
    return 1;
  }
  const auto binary = result["binary"].as<std::string>();
  const auto maxDepth = result["max-depth"].as<int>();
  if (maxDepth < 0) {
    std::cerr << "Error: max-depth must be non-negative." << std::endl;
    return 1;
  }
  const auto libraryPathRaw = result["librarypath"].as<std::string>();
  const bool useLdSoConf = result["use-ldconfig"].as<bool>();
  const auto ldSoConfPath =
      std::filesystem::path(result["ldconfig-path"].as<std::string>());
  const bool resolveSymlinks = result["resolve-symlinks"].as<bool>();
  const auto outputFormatValue = result["output-format"].as<std::string>();
  const auto outputFormatOpt = ParseOutputFormat(outputFormatValue);
  if (!outputFormatOpt) {
    std::cerr << "Error: Invalid output format '" << outputFormatValue
              << "'. Supported values are tree, list, set." << std::endl;
    return 1;
  }
  // Merge explicit library paths with ld.so.conf derived directories.
  const auto resolvedPaths =
      BuildLibrarySearchPaths(libraryPathRaw, useLdSoConf, ldSoConfPath);
  std::vector<std::string_view> libraryPaths;
  libraryPaths.reserve(resolvedPaths.size());
  for (const auto &path : resolvedPaths) {
    libraryPaths.emplace_back(path);
  }
  try {
    DependencyTracer tracer(binary, libraryPaths,
                            static_cast<std::uint32_t>(maxDepth));
    const auto root = tracer.trace();
    if (!root) {
      std::cerr << "Error: Failed to analyze binary '" << binary << "'."
                << std::endl;
      return 1;
    }
    // Defer actual rendering to the requested visitor implementation.
    switch (*outputFormatOpt) {
    case OutputFormat::Tree: {
      DependencyTreePrinter printer(std::cout, resolveSymlinks);
      root->accept(printer);
      break;
    }
    case OutputFormat::List: {
      FlatDependencyPrinter printer(std::cout, false, resolveSymlinks);
      root->accept(printer);
      break;
    }
    case OutputFormat::Set: {
      FlatDependencyPrinter printer(std::cout, true, resolveSymlinks);
      root->accept(printer);
      break;
    }
    }
  } catch (const std::exception &ex) {
    std::cerr << "Error: " << ex.what() << std::endl;
    return 1;
  }

  return 0;
}
