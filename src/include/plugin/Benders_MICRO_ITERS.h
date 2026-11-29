/*
This header file contains the necessary classes and structure to implement the benders plugin
mechanism for the micro iteration. As some of necessary code components for micro iterations is
written in Julia, this code will be compiled into a dynamic library, loaded into
Benders_MICRO_ITERS class.
*/

#pragma once
#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif
#include <filesystem>
#include <json/value.h>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "plugin/BendersPlugin.h"
#include "plugin/SubproblemConstraintsManager.h"
#include "utilities/interfaces/ILogger.h"

// The plugin library is given a boost::mpi::communicator*, as in xpansion: only a pointer to it
// crosses the library boundary, so the plugins library does not need Boost.MPI itself.
namespace boost::mpi
{
class communicator;
} // namespace boost::mpi

namespace mpi = boost::mpi;

// Signatures of the functions the plugin library exports (extern "C"), as in xpansion
using on_Benders_start_Func = void (*)(std::filesystem::path,
                                       std::filesystem::path,
                                       bool,
                                       mpi::communicator*,
                                       int);
using on_Benders_end_Func = void (*)();
using on_Benders_iteration_start = void (*)();
using on_Benders_iteration_end = void (*)();
using on_Benders_master_resolution_start = void (*)();
using on_Benders_master_resolution_end = void (*)(std::map<std::string, double>&,
                                                  int&,
                                                  mpi::communicator*,
                                                  std::filesystem::path input_root);

using on_Benders_micro_iteration_start = void (*)();
using on_Benders_micro_iteration_end = void (*)(std::string sub_name,
                                                std::string solving_time,
                                                std::vector<double> sub_solution,
                                                std::vector<int>& variables_indices_vector,
                                                std::vector<std::string>& variables_names_vector,
                                                std::filesystem::path input_root,
                                                std::vector<std::string>& contraints_to_add_vec,
                                                int,
                                                int);
using on_Benders_sub_resolution_start = void (*)();
using on_Benders_sub_resolution_end = void (*)();

/*
    Thrown when the micro iterations inputs (config file, variable names, plugin library) are
    invalid. xpansion exits or aborts the MPI world instead: throwing lets the Benders run report
    it, and works without a communicator.
*/
class MicroIterationsPluginError: public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

/*
    Implementation of BendersPlugin to manage the microiterations workflow

    Unlike xpansion, CacheProblems::COMPACT (skeleton) is not supported, as in the rest of this
    port.
*/

class Benders_MICRO_ITERS final: public BendersPlugin
{
public:
    /*
        Constructor
        Inputs :
            - options : study options
            - coupling_map : coupling map (master and sub to variables)
            - world : given to the plugin library, nullptr when running without MPI
            - logger : benders logger
        @throws MicroIterationsPluginError if the inputs or the plugin library are invalid
        @throws std::invalid_argument if options.CACHE_PROBLEMS is COMPACT
    */
    Benders_MICRO_ITERS(const BendersBaseOptions& options,
                        const CouplingMap& coupling_map,
                        mpi::communicator* world,
                        const Logger& logger);

    /*
        Default destrucor
    */
    virtual ~Benders_MICRO_ITERS() = default;

    /*
        Implementation of benders start call back
    */
    void OnBendersStart(const SubproblemsMapPtr& subproblem_map,
                        const BendersBaseOptions& options,
                        const std::filesystem::path& solver_log_file) override;

    void OnBendersIterationStart() override;
    void OnBendersIterationEnd() override;

    /*
        Implementation of benders end call back
    */
    void OnBendersEnd() override;

    /*
        Implementation of master resolution end call back
    */
    void OnBendersMasterResolutionEnd(std::map<std::string, double>& master_out,
                                      int& num_iter) override;

    /*
        Implementation of master resolution start call back
    */
    void OnBendersMasterResolutionStart() override;

    /*
        Implementation of micro iteration start call back
    */
    void OnBendersMicroIterationStart() override;

    /*
        Implementation of micro iteration end callback
    */
    void OnBendersMicroIterationEnd(std::string sub_name,
                                    bool& added_rows,
                                    std::string solving_time,
                                    int num_master_iter,
                                    int num_micro_iter) override;

    void OnBendersSubResolutionStart(const SubproblemSolverPtr& sub_worker,
                                     std::string sub_name) override;
    void OnBendersSubResolutionEnd() override;

    bool ShouldRestoreSubproblemBasis() const override;

    /*
        This functions sets sub_pb_ids_ which is necessary in handeling the julia code
        @inputs
            - subs_ids : the subproblem ids
    */
    void SetSubProblemIDs(std::vector<std::string>&);

private:
    /*
        This function is used to build the SubproblemConstraintsManager objects associated to each
       subproblem
        @inputs :
            - subproblem_map : the map to the subproblem workers
            - options : study options
            - solver_log_file : log file of the solvers
    */
    void build_subproblem_constraints_manager_map(const SubproblemsMapPtr& subproblem_map,
                                                  const BendersBaseOptions& options,
                                                  const std::filesystem::path& solver_log_file);

    void read_micro_iteration_config_file();

    /*
        Reads the warm_start key of micro_iterations_config.json. Falls back to
        warm_start_ = false (with a warning) if the key is missing or not a boolean.
    */
    void handle_warm_start(const Json::Value& config);

    /*
        Reads the plugin_lib_path key of micro_iterations_config.json. Throws if the
        key is missing or not a string.
    */
    void handle_plugin_lib_path(const Json::Value& config);

    void read_variable_names_to_follow();
    void build_variables_to_follow_indices_vector();

    /*
        Opens the plugin library and loads its functions. Throws if the library cannot be
        opened or misses one of them.
    */
    void load_plugin_library();

    /*
        Returns the SubproblemConstraintsManager currently representing sub_name's added
        constraints.
    */
    SubproblemConstraintsManagerPtr GetActiveManager(const std::string& sub_name);

    /*
        Records constraint as added for sub_name so it can be replayed on a future Benders
        iteration. A no-op unless warm_start_ is set (NO_CACHE never needs tracking,
        since its manager is never rebuilt/reset).
    */
    void TrackAddedConstraint(const std::string& sub_name, const std::string& constraint);

    /*
        Re-applies the constraints tracked for sub_name onto its currently active manager.
        A no-op unless warm_start_ is set.
    */
    void ReplayPersistedConstraints(const std::string& sub_name);

    /*
        Clears the tracked added-constraints list for every subproblem, so nothing gets
        replayed on the next Benders iteration.
    */
    void ClearPersistedConstraintsTracking();

    mpi::communicator* _world;
#ifdef _WIN32
    HMODULE handle_;
#else
    void* handle_;
#endif

    on_Benders_start_Func onBendersStartPlugin_;
    on_Benders_end_Func OnBendersEndPlugin_;
    on_Benders_iteration_start OnBendersIterationStart_;
    on_Benders_iteration_end OnBendersIterationEnd_;
    on_Benders_master_resolution_start OnBendersMasterResolutionStart_;
    on_Benders_master_resolution_end OnBendersMasterResolutionEnd_;
    on_Benders_micro_iteration_start OnBendersMicroIterationStart_;
    on_Benders_micro_iteration_end OnBendersMicroIterationEnd_;
    on_Benders_sub_resolution_start OnBendersSubResolutionStart_;
    on_Benders_sub_resolution_end OnBendersSubResolutionEnd_;
    std::map<std::string, std::vector<int>> variables_to_follow_indices_per_sub_;
    // A copy, unlike xpansion's reference, so the plugin cannot outlive the options
    const BendersBaseOptions options_;

    std::vector<std::string> sub_names_;
    std::map<std::string, std::vector<std::string>> added_constraints_per_sub_;
    std::vector<std::string> variables_to_follow_;
    CouplingMap coupling_map_;
    CouplingMap constraints_coupling_map_;
    SubProblemConstraintMap subproblem_constraint_map_;
    SubproblemConstraintsManagerPtrMap constraints_map_;
    std::filesystem::path solver_log_file_;
    Logger _logger;
    bool warm_start_;
    std::filesystem::path plugin_lib_path_;
    int InitialSubProblemSolverSize_;
};
