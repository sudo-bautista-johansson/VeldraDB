cmake_minimum_required(VERSION 3.14)

project(VeldraDB VERSION 0.1)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Core Sources
set(CORE_SOURCES
    core/query/lexer.cpp
    core/query/parser.cpp
    core/query/planner.cpp
    core/query/executor.cpp
    core/query/veldra_c_api.cpp
    core/ecs/component_store.cpp
    core/ecs/archetype.cpp
    core/ecs/world.cpp
    core/storage/page_manager.cpp
    core/storage/buffer_pool.cpp
    # core/storage/btree.cpp (Future)
    # core/storage/lsm_tree.cpp (Future)
    # core/storage/wal.cpp (Future)
    # core/types/vec2.cpp (Future)
    # core/spatial/grid.cpp (Future)
)

# Shared Library (C-API Bridge for bindings)
add_library(veldra SHARED ${CORE_SOURCES})
target_include_directories(veldra PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core/headers)

# Static Library (For internal C++ tests and tools)
add_library(veldra_static STATIC ${CORE_SOURCES})
target_include_directories(veldra_static PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core/headers)

# --- Tests & Executables ---

# Main Engine Entry (CLI testing equivalent)
add_executable(veldra_cli main.cpp)
target_link_libraries(veldra_cli PRIVATE veldra_static)

# ECS Performance Test
add_executable(test_ecs tests/test_ecs.cpp)
target_link_libraries(test_ecs PRIVATE veldra_static)

# Storage Engine Test
add_executable(test_storage tests/test_storage.cpp)
target_link_libraries(test_storage PRIVATE veldra_static)
