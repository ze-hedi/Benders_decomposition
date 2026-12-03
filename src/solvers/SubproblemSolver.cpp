#include "solvers/SubproblemSolver.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

SubproblemSolver::SubproblemSolver(const std::filesystem::path& mps_path,
                                   const std::filesystem::path& log_file,
                                   SolverType solver_type,
                                   int log_level,
                                   const VariableMap& variable_map,
                                   double weight):
    Solver(mps_path, log_file, solver_type, log_level, variable_map)
{
    check_is_lp();
    scale_objective(weight);
}

SubproblemSolver::SubproblemSolver(const SubproblemSolver& other,
                                   const std::filesystem::path& log_file,
                                   int log_level):
    Solver(other, log_file, log_level)
{
}

std::unique_ptr<SubproblemSolver> SubproblemSolver::clone(const std::filesystem::path& log_file,
                                                          int log_level) const
{
    return std::unique_ptr<SubproblemSolver>(new SubproblemSolver(*this, log_file, log_level));
}

int SubproblemSolver::simplex_iterations() const
{
    return static_cast<int>(last_result("simplex_iterations").solve_stats.simplex_iterations);
}

// Without a dual feasible solution, the subgradient is 0.
Point SubproblemSolver::subgradient() const
{
    const auto& result = last_result("subgradient");
    const bool has_duals = result.has_dual_feasible_solution();
    Point point;
    for (const auto& [name, id]: variable_map_)
    {
        double value = 0.0;
        if (has_duals)
        {
            const auto& reduced_costs = result.reduced_costs();
            const auto it = reduced_costs.find(_variables.at(id));
            value = it != reduced_costs.end() ? it->second : 0.0;
        }
        point[name] = value;
    }
    return point;
}

void SubproblemSolver::fix_linking_variables(const Point& x_cut)
{
    for (const auto& [name, id]: variable_map_)
    {
        const double value = solver_utils::ToMathOptBound(x_cut.at(name));
        _model->set_lower_bound(_variables.at(id), value);
        _model->set_upper_bound(_variables.at(id), value);
    }
}

namespace
{
// Integer codes of BasisStatuses: 0 free, 1 basic, 2 at upper bound, 3 at lower bound, 4 fixed
int to_int(math_opt::BasisStatus status)
{
    switch (status)
    {
    case math_opt::BasisStatus::kBasic:
        return 1;
    case math_opt::BasisStatus::kAtUpperBound:
        return 2;
    case math_opt::BasisStatus::kAtLowerBound:
        return 3;
    case math_opt::BasisStatus::kFixedValue:
        return 4;
    default:
        return 0;
    }
}

math_opt::BasisStatus to_status(int code)
{
    switch (code)
    {
    case 1:
        return math_opt::BasisStatus::kBasic;
    case 2:
        return math_opt::BasisStatus::kAtUpperBound;
    case 3:
        return math_opt::BasisStatus::kAtLowerBound;
    case 4:
        return math_opt::BasisStatus::kFixedValue;
    default:
        return math_opt::BasisStatus::kFree;
    }
}

// One code per element, 0 for the ones missing from statuses
template<typename Element, typename Statuses>
std::vector<int> to_codes(const std::vector<Element>& elements, const Statuses& statuses)
{
    std::vector<int> codes;
    codes.reserve(elements.size());
    for (const auto& element: elements)
    {
        const auto it = statuses.find(element);
        codes.push_back(it != statuses.end() ? to_int(it->second) : 0);
    }
    return codes;
}
} // namespace

BasisStatuses SubproblemSolver::get_basis() const
{
    if (!_last_result.has_value() || _last_result->solutions.empty()
        || !_last_result->solutions[0].basis.has_value())
    {
        return {std::vector<int>(_constraints.size(), 0), std::vector<int>(_variables.size(), 0)};
    }
    const auto& basis = *_last_result->solutions[0].basis;
    return {to_codes(_constraints, basis.constraint_status),
            to_codes(_variables, basis.variable_status)};
}

// Extra statuses, beyond the rows and columns of the model, are ignored.
void SubproblemSolver::set_basis(const BasisStatuses& statuses)
{
    math_opt::Basis basis;
    for (size_t i = 0; i < statuses.cols.size() && i < _variables.size(); ++i)
    {
        basis.variable_status[_variables[i]] = to_status(statuses.cols[i]);
    }
    for (size_t i = 0; i < statuses.rows.size() && i < _constraints.size(); ++i)
    {
        basis.constraint_status[_constraints[i]] = to_status(statuses.rows[i]);
    }
    _initial_basis = std::move(basis);
}

std::vector<std::string> SubproblemSolver::get_col_names() const
{
    std::vector<std::string> names;
    names.reserve(_variables.size());
    for (const auto& var: _variables)
    {
        names.emplace_back(var.name());
    }
    return names;
}

std::vector<double> SubproblemSolver::get_solution() const
{
    const auto& result = last_result("get_solution");
    std::vector<double> solution(_variables.size(), 0.0);
    if (!result.has_primal_feasible_solution())
    {
        return solution;
    }
    const auto& values = result.variable_values();
    for (size_t i = 0; i < _variables.size(); ++i)
    {
        const auto it = values.find(_variables[i]);
        if (it != values.end())
        {
            solution[i] = it->second;
        }
    }
    return solution;
}

std::vector<double> SubproblemSolver::get_duals() const
{
    const auto& result = last_result("get_duals");
    std::vector<double> duals(_constraints.size(), 0.0);
    if (!result.has_dual_feasible_solution())
    {
        return duals;
    }
    const auto& values = result.dual_values();
    for (size_t i = 0; i < _constraints.size(); ++i)
    {
        const auto it = values.find(_constraints[i]);
        if (it != values.end())
        {
            duals[i] = it->second;
        }
    }
    return duals;
}

int SubproblemSolver::get_variable_index(const std::string& variable_name)
{
    const auto it = std::ranges::find_if(_variables,
                                         [&variable_name](const math_opt::Variable& var)
                                         { return var.name() == variable_name; });
    return it != _variables.end() ? static_cast<int>(it - _variables.begin()) : -1;
}

void SubproblemSolver::delete_rows(int start_pos)
{
    const int last = nrows() - 1;
    solver_utils::check_range(start_pos, last, nrows(), "delete_rows");
    for (int i = last; i >= start_pos; --i)
    {
        _model->DeleteLinearConstraint(_constraints[i]);
    }
    _constraints.erase(_constraints.begin() + start_pos, _constraints.end());
}

int SubproblemSolver::get_problem_row_num()
{
    return nrows();
}

void SubproblemSolver::AddRow(const SolverRepresentedRows& row)
{
    const size_t newrows = row.qrtype_p.size();
    const int newnz = static_cast<int>(row.dmatval.size());
    if (row.rhs.size() != newrows || (!row.row_names.empty() && row.row_names.size() != newrows))
    {
        throw std::invalid_argument("AddRow: rhs and row_names must have one entry per row");
    }

    for (size_t i = 0; i < newrows; ++i)
    {
        const auto [lb, ub] = solver_utils::row_type_to_bounds(row.qrtype_p[i], row.rhs[i]);
        const std::string name = row.row_names.empty() ? "" : row.row_names[i];
        auto ct = _model->AddLinearConstraint(lb, ub, name);

        const int start = row.mstart.empty() ? 0 : row.mstart[i];
        const int end = row.mstart.empty() ? 0 : (i + 1 < newrows) ? row.mstart[i + 1] : newnz;
        for (int k = start; k < end; ++k)
        {
            _model->set_coefficient(ct, _variables.at(row.mclind[k]), row.dmatval[k]);
        }

        _constraints.push_back(ct);
    }
}

// Benders cuts are built from the reduced costs, which only an LP solve provides.
void SubproblemSolver::check_is_lp() const
{
    const auto count = std::ranges::count_if(_variables,
                                             [this](const math_opt::Variable& var)
                                             { return _model->is_integer(var); });
    if (count > 0)
    {
        throw std::invalid_argument("Subproblems must be LPs, found " + std::to_string(count)
                                    + " integer variables");
    }
}

void SubproblemSolver::scale_objective(double factor)
{
    for (const auto& var: _variables)
    {
        _model->set_objective_coefficient(var, factor * _model->objective_coefficient(var));
    }
}

