#include "solvers/SolverRowExtractor.h"

#include <stdexcept>
#include <utility>

SolverRowExtractor::SolverRowExtractor(std::shared_ptr<SolverMathOpt> solver):
    solver_(std::move(solver))
{
}

int SolverRowExtractor::get_row_index(const std::string& name)
{
    return solver_->get_row_index(name);
}

SolverRepresentedRows SolverRowExtractor::GetRow(const std::shared_ptr<SolverMathOpt>& solver,
                                                 int row_pos)
{
    auto rows = solver->get_rows(row_pos, row_pos);

    SolverRepresentedRows result;
    result.mstart = std::move(rows.starts);
    result.mclind = std::move(rows.indices);
    result.dmatval = std::move(rows.values);
    result.rhs = solver->get_rhs(row_pos, row_pos);
    result.qrtype_p = solver->get_row_type(row_pos, row_pos);
    return result;
}

SolverRepresentedRows SolverRowExtractor::GetRow(const std::string& name)
{
    int constraint_pos = get_row_index(name);
    if (constraint_pos < 0)
    {
        throw std::invalid_argument("GetRow: no row named '" + name + "'");
    }
    auto result = GetRow(solver_, constraint_pos);
    result.row_names = {name};
    return result;
}
