#pragma once

#include <string>
#include <vector>

/*!
 * \struct SolverRepresentedRows
 * \brief Rows in Xpress-style sparse row storage, as xpansion's SolverRowExtractor returns them
 *  and SubproblemSolver::AddRow takes them
 */
struct SolverRepresentedRows
{
    std::vector<int> mstart;
    std::vector<int> mclind;
    std::vector<double> dmatval;
    std::vector<char> qrtype_p;
    std::vector<double> rhs;
    std::vector<std::string> row_names;
};
