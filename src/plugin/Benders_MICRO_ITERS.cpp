/*
    Implementation of Benders_MICRO_ITERS
*/

#include "plugin/Benders_MICRO_ITERS.h"

#include <fstream>
#include <json/reader.h>
#include <sstream>
#include <type_traits>

#include "plugin/CouplingMapGenerator.h"

namespace
{
namespace config_keys
{
const std::string warm_start = "warm_start";
const std::string plugin_lib_path = "plugin_lib_path";
} // namespace config_keys
} // namespace

Benders_MICRO_ITERS::Benders_MICRO_ITERS(const BendersBaseOptions& options,
                                         const CouplingMap& coupling_map,
                                         mpi::communicator* world,
                                         const Logger& logger):
    options_(options),
    _logger(logger)
{
    if (options_.CACHE_PROBLEMS == CacheProblems::COMPACT)
    {
        throw std::invalid_argument("Micro iterations do not support CacheProblems::COMPACT");
    }

    coupling_map_ = coupling_map;

    CouplingMapGenerator::BuildSubProblemConstraintMap(coupling_map_,
                                                       subproblem_constraint_map_,
                                                       constraints_coupling_map_);

    warm_start_ = true;
    _world = world;
    handle_ = nullptr;
    InitialSubProblemSolverSize_ = 0;

    read_micro_iteration_config_file();
    read_variable_names_to_follow();
    load_plugin_library();
}

void Benders_MICRO_ITERS::load_plugin_library()
{
    auto cpp_lib_absolute_path = std::filesystem::path(options_.INPUTROOT) / plugin_lib_path_;
#ifdef _WIN32
    handle_ = LoadLibraryW(cpp_lib_absolute_path.wstring().c_str());
#else
    handle_ = dlopen(cpp_lib_absolute_path.c_str(), RTLD_NOW);
#endif
    if (!handle_)
    {
        std::ostringstream oss;
        oss << "failed to open the plugin given on path " << cpp_lib_absolute_path << "\n";
#ifdef _WIN32
        DWORD err = GetLastError();
        LPSTR msg = nullptr;
        FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM
                         | FORMAT_MESSAGE_IGNORE_INSERTS,
                       nullptr,
                       err,
                       0,
                       reinterpret_cast<LPSTR>(&msg),
                       0,
                       nullptr);
        oss << "LoadLibraryW error (" << err << "): " << (msg ? msg : "unknown");
        LocalFree(msg);
#else
        oss << "dlerror: " << dlerror();
#endif
        throw MicroIterationsPluginError(oss.str());
    }

    auto load_sym = [this](auto& function, const char* name)
    {
#ifdef _WIN32
        void* symbol = reinterpret_cast<void*>(GetProcAddress(handle_, name));
#else
        void* symbol = dlsym(handle_, name);
#endif
        if (!symbol)
        {
#ifdef _WIN32
            FreeLibrary(handle_);
#else
            dlclose(handle_);
#endif
            handle_ = nullptr;
            throw MicroIterationsPluginError(std::string("can't find ") + name + " in the plugin");
        }
        function = reinterpret_cast<std::remove_reference_t<decltype(function)>>(symbol);
    };

    load_sym(onBendersStartPlugin_, "OnBendersStart");
    load_sym(OnBendersEndPlugin_, "OnBendersEnd");
    load_sym(OnBendersIterationStart_, "OnBendersIterationStart");
    load_sym(OnBendersIterationEnd_, "OnBendersIterationEnd");
    load_sym(OnBendersMasterResolutionStart_, "OnBendersMasterResolutionStart");
    load_sym(OnBendersMasterResolutionEnd_, "OnBendersMasterResolutionEnd");
    load_sym(OnBendersMicroIterationStart_, "OnBendersMicroIterationStart");
    load_sym(OnBendersMicroIterationEnd_, "OnBendersMicroIterationEnd");
    load_sym(OnBendersSubResolutionStart_, "OnBendersSubResolutionStart");
    load_sym(OnBendersSubResolutionEnd_, "OnBendersSubResolutionEnd");
}

void Benders_MICRO_ITERS::read_micro_iteration_config_file()
{
    // Reading the micro iterations configuration file
    std::filesystem::path micro_iterations_options_path = std::filesystem::path(options_.INPUTROOT)
                                                          / "micro_iterations_config.json";
    std::ifstream micro_iterations_options_stream(micro_iterations_options_path.string());

    if (!micro_iterations_options_stream.is_open())
    {
        throw MicroIterationsPluginError("unable to open : "
                                         + micro_iterations_options_path.string());
    }

    Json::Value config;
    Json::CharReaderBuilder reader_builder;
    std::string errors;
    if (!Json::parseFromStream(reader_builder, micro_iterations_options_stream, &config, &errors))
    {
        std::ostringstream oss;
        oss << "failed to parse : " << micro_iterations_options_path.string() << "\n"
            << "Errors: " << errors;
        throw MicroIterationsPluginError(oss.str());
    }
    // Syntactically valid inputs such as [] or "value" pass parseFromStream(), but
    // isMember()/string-key access on a non-object can raise Json::LogicError
    if (!config.isObject())
    {
        throw MicroIterationsPluginError("micro_iterations_config.json must contain a JSON "
                                         "object");
    }

    handle_warm_start(config);
    handle_plugin_lib_path(config);

    for (const auto& key: config.getMemberNames())
    {
        if (key != config_keys::warm_start && key != config_keys::plugin_lib_path)
        {
            std::ostringstream oss;
            oss << key << " is not a micro_iterations_config.json parameter";
            _logger->display_message(oss.str());
        }
    }
}

void Benders_MICRO_ITERS::handle_warm_start(const Json::Value& config)
{
    if (config.isMember(config_keys::warm_start) && config[config_keys::warm_start].isBool())
    {
        warm_start_ = config[config_keys::warm_start].asBool();
    }
    else
    {
        warm_start_ = false;
        _logger->display_message("warm start value should be set as a boolean value in the "
                                 "config. By default warm_start = false");
    }
}

void Benders_MICRO_ITERS::handle_plugin_lib_path(const Json::Value& config)
{
    if (config.isMember(config_keys::plugin_lib_path)
        && config[config_keys::plugin_lib_path].isString())
    {
        plugin_lib_path_ = std::filesystem::path(config[config_keys::plugin_lib_path].asString());
    }
    else
    {
        throw MicroIterationsPluginError("plugin_lib_path is missing or not a string in "
                                         "micro_iterations_config.json");
    }
}

void Benders_MICRO_ITERS::read_variable_names_to_follow()
{
    // Reading variable names from text file
    std::filesystem::path variable_names_path = std::filesystem::path(options_.INPUTROOT)
                                                / "variable_names.txt";
    std::ifstream variable_names_stream(variable_names_path.string());

    if (!variable_names_stream.is_open())
    {
        throw MicroIterationsPluginError("unable to open : " + variable_names_path.string());
    }

    std::string line;
    while (std::getline(variable_names_stream, line))
    {
        // Skip empty lines
        if (!line.empty())
        {
            variables_to_follow_.push_back(line);
        }
    }
}

void Benders_MICRO_ITERS::OnBendersStart(const SubproblemsMapPtr& subproblem_map,
                                         const BendersBaseOptions& options,
                                         const std::filesystem::path& solver_log_file)
{
    if (!subproblem_map.empty())
    {
        // Assumption that every subproblem has the same base structure (rows/cols; only
        // coefficients differ)
        InitialSubProblemSolverSize_ = subproblem_map.begin()->second->get_problem_row_num();
    }
    solver_log_file_ = solver_log_file;

    // as in case PER_SUB we have nothing to build initially, we load the constraint file in
    // OnBendersSubResolutionStart
    if (options.CACHE_PROBLEMS == CacheProblems::NO_CACHE)
    {
        build_subproblem_constraints_manager_map(subproblem_map, options, solver_log_file);
    }

    build_variables_to_follow_indices_vector();

    onBendersStartPlugin_(options.INPUTROOT,
                          options.OUTPUTROOT,
                          warm_start_,
                          _world,
                          options.LOG_LEVEL);
}

void Benders_MICRO_ITERS::OnBendersEnd()
{
    OnBendersEndPlugin_();
#ifdef _WIN32
    FreeLibrary(handle_);
#else
    dlclose(handle_);
#endif
}

bool Benders_MICRO_ITERS::ShouldRestoreSubproblemBasis() const
{
    return warm_start_;
}

void Benders_MICRO_ITERS::OnBendersIterationStart()
{
    OnBendersIterationStart_();
}

void Benders_MICRO_ITERS::OnBendersIterationEnd()
{
    OnBendersIterationEnd_();
    if (!warm_start_)
    {
        if (options_.CACHE_PROBLEMS == CacheProblems::NO_CACHE)
        {
            // Only NO_CACHE keeps the same manager alive across iterations, so
            // it is the only mode where added rows must be physically removed here.
            // PER_SUB rebuilds a fresh manager from disk on the next
            // OnBendersSubResolutionStart, making this step moot for that mode.
            for (auto& [sub_name, constraint_mgr_name]: subproblem_constraint_map_)
            {
                auto it = constraints_map_.find(constraint_mgr_name);
                if (it != constraints_map_.end())
                {
                    it->second->DeleteAddedRows(InitialSubProblemSolverSize_);
                }
            }
        }
        ClearPersistedConstraintsTracking();
    }
}

void Benders_MICRO_ITERS::OnBendersMasterResolutionEnd(std::map<std::string, double>& master_out,
                                                       int& num_iter)
{
    OnBendersMasterResolutionEnd_(master_out, num_iter, _world, options_.INPUTROOT);
}

void Benders_MICRO_ITERS::build_variables_to_follow_indices_vector()
{
    // Only meaningful for NO_CACHE: constraints_map_ stays empty for PER_SUB, whose
    // per-subproblem manager is instead built (and its indices filled in) on demand in
    // OnBendersSubResolutionStart.
    for (auto& [sub_name, constraint_mgr_name]: subproblem_constraint_map_)
    {
        variables_to_follow_indices_per_sub_[sub_name] = std::vector<int>();

        auto it = constraints_map_.find(constraint_mgr_name);
        if (it == constraints_map_.end())
        {
            // This subproblem is handled by another MPI rank
            continue;
        }
        auto constraint_manager = it->second;
        for (auto& variable: variables_to_follow_)
        {
            int variable_index = constraint_manager->GetVariableIndexInSub(variable);
            variables_to_follow_indices_per_sub_[sub_name].push_back(variable_index);
        }
    }
}

SubproblemConstraintsManagerPtr Benders_MICRO_ITERS::GetActiveManager(const std::string& sub_name)
{
    std::string constraints_manager_name = subproblem_constraint_map_[sub_name];
    return constraints_map_[constraints_manager_name];
}

void Benders_MICRO_ITERS::TrackAddedConstraint(const std::string& sub_name,
                                               const std::string& constraint)
{
    // NO_CACHE keeps the same manager alive for the whole run, so its added rows
    // already persist on their own; nothing needs tracking for replay there.
    if (options_.CACHE_PROBLEMS == CacheProblems::NO_CACHE || !warm_start_)
    {
        return;
    }
    added_constraints_per_sub_[sub_name].push_back(constraint);
}

void Benders_MICRO_ITERS::ReplayPersistedConstraints(const std::string& sub_name)
{
    if (!warm_start_)
    {
        return;
    }
    if (options_.CACHE_PROBLEMS == CacheProblems::PER_SUB)
    {
        std::string constraints_manager_name = subproblem_constraint_map_[sub_name];
        for (auto& constraint_name: added_constraints_per_sub_[sub_name])
        {
            constraints_map_[constraints_manager_name]->AddRows(constraint_name);
        }
    }
}

void Benders_MICRO_ITERS::ClearPersistedConstraintsTracking()
{
    for (auto& [sub_name, constraint_mgr_name]: subproblem_constraint_map_)
    {
        added_constraints_per_sub_[sub_name].clear();
    }
}

void Benders_MICRO_ITERS::OnBendersMasterResolutionStart()
{
    OnBendersMasterResolutionStart_();
}

void Benders_MICRO_ITERS::OnBendersMicroIterationStart()
{
    OnBendersMicroIterationStart_();
}

void Benders_MICRO_ITERS::OnBendersMicroIterationEnd(std::string sub_name,
                                                     bool& added_rows,
                                                     std::string solving_time,
                                                     int num_master_iter,
                                                     int num_micro_iter)
{
    auto sub_constraints_manager = GetActiveManager(sub_name);
    std::vector<double> sub_solution = sub_constraints_manager->GetSubSolution();

    std::vector<int> variables_indices = variables_to_follow_indices_per_sub_[sub_name];
    std::vector<std::string> constraints_to_add_vec;
    OnBendersMicroIterationEnd_(sub_name,
                                solving_time,
                                sub_solution,
                                variables_indices,
                                variables_to_follow_,
                                options_.INPUTROOT,
                                constraints_to_add_vec,
                                num_master_iter,
                                num_micro_iter);
    added_rows = !constraints_to_add_vec.empty();
    for (auto& constraint_to_add: constraints_to_add_vec)
    {
        // we add the constraint for the next microiteration
        sub_constraints_manager->AddRows(constraint_to_add);
        // We keep the constraint in a list to replay at a future Benders iteration, if
        // warm_start_ says it should persist
        TrackAddedConstraint(sub_name, constraint_to_add);
    }
}

void Benders_MICRO_ITERS::OnBendersSubResolutionStart(const SubproblemSolverPtr& sub_worker,
                                                      std::string sub_name)
{
    if (options_.CACHE_PROBLEMS == CacheProblems::PER_SUB)
    {
        // In this case we are supposed to have One mps loaded on RAM
        constraints_map_.clear();
        // PER_SUB rebuilds a fresh SubproblemSolver from disk every iteration
        // (see BendersSubProblemsManager::GetSubproblemCutCache), so the constraints manager
        // built once in OnBendersStart (from the never-populated subproblem_map
        // for this cache level) must instead be rebuilt here, per subproblem,
        // every time a fresh worker is handed to us.
        std::string constraints_manager_name = subproblem_constraint_map_[sub_name];
        auto constraints_file_path = std::filesystem::path(options_.INPUTROOT)
                                     / constraints_manager_name;
        constraints_map_[constraints_manager_name] = SubproblemConstraintsManager::
          FromConstraintsFile(constraints_file_path,
                              options_.SUBPROBLEM_SOLVER,
                              solver_log_file_,
                              sub_worker);

        if (variables_to_follow_indices_per_sub_[sub_name].size() == 0)
        {
            for (auto& variable: variables_to_follow_)
            {
                int variable_index = constraints_map_[constraints_manager_name]
                                       ->GetVariableIndexInSub(variable);
                variables_to_follow_indices_per_sub_[sub_name].push_back(variable_index);
            }
        }

        // Replay the rows micro-iterations added for this subproblem in previous
        // Benders iterations, so the freshly-rebuilt worker's row count matches
        // what a cached warm-start basis expects (see SubproblemBasisCache).
        ReplayPersistedConstraints(sub_name);
    }

    OnBendersSubResolutionStart_();
}

void Benders_MICRO_ITERS::OnBendersSubResolutionEnd()
{
    OnBendersSubResolutionEnd_();
}

void Benders_MICRO_ITERS::SetSubProblemIDs(std::vector<std::string>& sub_names)
{
    sub_names_ = sub_names;
}

void Benders_MICRO_ITERS::build_subproblem_constraints_manager_map(
  const SubproblemsMapPtr& subproblem_map,
  const BendersBaseOptions& options,
  const std::filesystem::path& solver_log_file)
{
    for (auto& [sub, sub_worker]: subproblem_map)
    {
        added_constraints_per_sub_[sub] = std::vector<std::string>();
        std::string constraints_file_name = subproblem_constraint_map_[sub];
        auto constraints_file_path = std::filesystem::path(options.INPUTROOT)
                                     / constraints_file_name;
        constraints_map_[constraints_file_name] = SubproblemConstraintsManager::
          FromConstraintsFile(constraints_file_path,
                              options.SUBPROBLEM_SOLVER,
                              solver_log_file,
                              sub_worker);
    }
}
