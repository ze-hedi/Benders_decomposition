#include "plugin/SubproblemConstraintsManager.h"

#include <utility>

SubproblemConstraintsManager::SubproblemConstraintsManager(
  std::shared_ptr<SolverMathOpt> solver,
  const SubproblemSolverPtr& subproblem_worker):
    row_extractor_(std::move(solver)),
    subproblem_worker_(subproblem_worker)
{
}

SubproblemConstraintsManagerPtr SubproblemConstraintsManager::FromConstraintsFile(
  const std::filesystem::path& constraint_file_path,
  SolverType solver_type,
  const std::filesystem::path& log_file,
  const SubproblemSolverPtr& subproblem_worker)
{
    auto solver = std::make_shared<SolverMathOpt>(constraint_file_path, log_file, solver_type);
    return std::make_shared<SubproblemConstraintsManager>(std::move(solver), subproblem_worker);
}

std::vector<double> SubproblemConstraintsManager::GetSubSolution()
{
    return subproblem_worker_->get_solution();
}

int SubproblemConstraintsManager::GetVariableIndexInSub(std::string variable_name)
{
    return subproblem_worker_->get_variable_index(variable_name);
}

void SubproblemConstraintsManager::add_rows_to_subproblem(SolverRepresentedRows& new_row)
{
    subproblem_worker_->AddRow(new_row);
}

SolverRepresentedRows SubproblemConstraintsManager::AddRows(std::string& row_name)
{
    auto constraint_row = row_extractor_.GetRow(row_name);
    add_rows_to_subproblem(constraint_row);
    return constraint_row;
}

void SubproblemConstraintsManager::DeleteAddedRows(int base_size)
{
    subproblem_worker_->delete_rows(base_size);
}
