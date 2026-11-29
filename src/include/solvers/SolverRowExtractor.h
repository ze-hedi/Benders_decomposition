#pragma once

#include <memory>
#include <string>

#include "solvers/LinearSolvers.h"
#include "solvers/SolverRepresentedRows.h"

/*!
 * \class SolverRowExtractor
 * \brief Reads rows of a solver by name, to add them to another one (port of xpansion's)
 */
class SolverRowExtractor
{
public:
    explicit SolverRowExtractor(std::shared_ptr<SolverMathOpt> solver);

    /**
     * @throws std::invalid_argument if the solver has no row named name
     */
    SolverRepresentedRows GetRow(const std::string& name);

    /**
     * @brief Row at row_pos, without its name
     *
     * @throws std::out_of_range if row_pos is not a row of solver
     */
    static SolverRepresentedRows GetRow(const std::shared_ptr<SolverMathOpt>& solver, int row_pos);

private:
    int get_row_index(const std::string& name);

    std::shared_ptr<SolverMathOpt> solver_;
};
