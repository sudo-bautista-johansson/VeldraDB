#pragma once

#include "planner.h"
#include <string_view>
#include <memory>

namespace veldradb {
namespace query {

// ─────────────────────────────────────────
//  Ejecutor
// ─────────────────────────────────────────

class Executor {
public:
    Executor() = default;
    
    // Ejecuta el plan completo
    void execute(const ExecutionPlan& plan);

private:
    void execute_select(const SelectPlanNode* node);
    void execute_insert(const InsertPlanNode* node);
    void execute_update(const UpdatePlanNode* node);
    void execute_delete(const DeletePlanNode* node);
    void execute_find(const FindPlanNode* node);
    void execute_spawn(const SpawnPlanNode* node);
    void execute_snapshot(const SnapshotPlanNode* node);
    void execute_restore(const RestorePlanNode* node);
};

} // namespace query
} // namespace veldradb
