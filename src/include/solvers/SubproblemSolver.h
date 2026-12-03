#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "solvers/Solver.h"
#include "solvers/SolverRepresentedRows.h"

class SubproblemSolver;
using SubproblemSolverPtr = std::shared_ptr<SubproblemSolver>;
using SubproblemsMapPtr = std::map<std::string, SubproblemSolverPtr>;

/*!
 * \class SubproblemSolver
 * \brief One Benders subproblem, an LP with a weighted objective, built directly on MathOpt
 */
class SubproblemSolver: public Solver
{
public:
    /**
     * @brief Loads the subproblem and multiplies its objective by weight
     *
     * @throws std::invalid_argument if the subproblem has integer variables
     */
    SubproblemSolver(const std::filesystem::path& mps_path,
                     const std::filesystem::path& log_file,
                     SolverType solver_type,
                     int log_level,
                     const VariableMap& variable_map,
                     double weight);

    /**
     * @brief Independent copy of this subproblem (weighted objective, fixed linking variables
     *  and added rows included), without reading the MPS again. To run several Benders in
     *  parallel, clone them all before any of them solves
     */
    [[nodiscard]] std::unique_ptr<SubproblemSolver> clone(const std::filesystem::path& log_file,
                                                          int log_level) const;

    [[nodiscard]] int simplex_iterations() const;

    /**
     * @brief Reduced costs of the linking variables after the last solve, by name
     */
    [[nodiscard]] Point subgradient() const;

    /**
     * @brief Fixes each linking variable to its value in x_cut (lower = upper bound)
     *
     * @throws std::out_of_range if a linking variable is missing from x_cut
     */
    void fix_linking_variables(const Point& x_cut);

    /**
     * @brief Basis of the last solve, all 0 (free) if there is none
     */
    [[nodiscard]] BasisStatuses get_basis() const;

    /**
     * @brief Warm start for the next solve, with the statuses of get_basis()
     */
    void set_basis(const BasisStatuses& basis);

    [[nodiscard]] std::vector<std::string> get_col_names() const;

    // Micro-iterations support, with the names and behaviour of xpansion's SubproblemWorker

    /**
     * @brief Value of each column after the last solve, in column order
     *
     * @throws GenericSolverException if solve was not called
     */
    std::vector<double> get_solution() const;

    /**
     * @brief Dual value of each row after the last solve, in row order, all zeros without a dual
     *  feasible solution
     *
     * @throws GenericSolverException if solve was not called
     */
    std::vector<double> get_duals() const;

    /**
     * @brief Column of the variable named variable_name, -1 if there is none
     */
    int get_variable_index(const std::string& variable_name);

    /**
     * @brief Deletes the rows from start_pos to the last one, none if start_pos == nrows()
     *
     * @throws std::out_of_range if start_pos is outside [0, nrows()]
     */
    void delete_rows(int start_pos);

    int get_problem_row_num();

    /**
     * @brief Appends the rows, whose column indices are the subproblem's
     *
     * @throws std::invalid_argument if rhs or row_names do not have one entry per row
     */
    void AddRow(const SolverRepresentedRows& row);

private:
    SubproblemSolver(const SubproblemSolver& other,
                     const std::filesystem::path& log_file,
                     int log_level);

    void check_is_lp() const;
    void scale_objective(double factor);
};
