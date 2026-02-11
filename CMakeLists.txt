cmake_minimum_required(VERSION 3.10)
project(ddtree)

set(DEPENDENCY_SOURCE_ROOT ${PROJECT_SOURCE_DIR}/external)
set(DEPENDENCY_BUILD_ROOT ${PROJECT_BINARY_DIR}/external)

include(FetchContent)
FetchContent_Declare(
    cxxopts
    GIT_REPOSITORY https://github.com/artpaul/cxxopts.git
    GIT_TAG 5.3.0
)
FetchContent_MakeAvailable(cxxopts)

set(CMAKE_CXX_STANDARD 20)

include_directories(include)
add_executable(ddtree
    src/elfinfo.cpp
    src/main.cpp
    src/dependency_node.cpp
    src/dependency_tracer.cpp
    src/dependency_tree_printer.cpp
    src/flat_dependency_printer.cpp
    src/ld_config_parser.cpp
    src/library_path_builder.cpp
    src/node_label_formatter.cpp
    src/elfinfo_factory.cpp
    src/search_manager.cpp
    include/elfinfo.hpp
    include/dependency_node.hpp
    include/dependency_tracer.hpp
    include/dependency_tree_printer.hpp
    include/flat_dependency_printer.hpp
    include/ld_config_parser.hpp
    include/library_path_builder.hpp
    include/node_label_formatter.hpp
    include/elfinfo_factory.hpp
    include/library_resolver.hpp
    include/search_manager.hpp
)
target_link_libraries(ddtree PUBLIC elf)
target_include_directories(ddtree PRIVATE "${cxxopts_SOURCE_DIR}/include")
