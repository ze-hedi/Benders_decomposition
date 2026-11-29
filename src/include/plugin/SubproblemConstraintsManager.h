#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "solvers/SolverRowExtractor.h"
#include "solvers/SubproblemSolver.h"

class SubproblemConstraintsManager;
typedef std::shared_ptr<SubproblemConstraintsManager> SubproblemConstraintsManagerPtr;

/*!
 * \class SubproblemConstraintsManager
 * \brief Adds rows of a subproblem's constraints file to that subproblem, by name
 */
class SubproblemConstraintsManager
{
public:
    // Dedicated MPS file per subproblem, with the subproblem's columns in the same order
    static SubproblemConstraintsManagerPtr FromConstraintsFile(
      const std::filesystem::path& constraint_file_path,
      SolverType solver_type,
      const std::filesystem::path& log_file,
      const SubproblemSolverPtr& subproblem_worker);

    /**
     * @throws std::invalid_argument if the constraints file has no row named row_name
     */
    SolverRepresentedRows AddRows(std::string& row_name);
    std::vector<double> GetSubSolution();
    int GetVariableIndexInSub(std::string variable_id);
    void DeleteAddedRows(int base_size);

    SubproblemConstraintsManager(std::shared_ptr<SolverMathOpt> solver,
                                 const SubproblemSolverPtr& subproblem_worker);

private:
    void add_rows_to_subproblem(SolverRepresentedRows& new_row);

    SolverRowExtractor row_extractor_;
    SubproblemSolverPtr subproblem_worker_;
};

typedef std::map<std::string, SubproblemConstraintsManagerPtr> SubproblemConstraintsManagerPtrMap;
