// ===========================================================================
//
//  Unit tests for the plugin components: the constraints file naming,
//  SubproblemConstraintsManager, the factory, the input checks of Benders_MICRO_ITERS, and
//  Benders_MICRO_ITERS driving the dummy plugin library (DummyMicroIterationsPlugin.cpp).
//
//  benders_sub.mps:             min 2*y  s.t.  x + y >= 5,  y >= 0,  x free (column 0)
//  benders_sub_constraints.mps: same columns, rows y_min (y >= 4), y_max (y <= 7) and
//                               x_y_fix (x + y = 9)
//
// ===========================================================================

#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <unistd.h>

#include "gtest/gtest.h"
#include "plugin/BendersPluginFactory.h"
#include "plugin/Benders_MICRO_ITERS.h"
#include "plugin/CouplingMapGenerator.h"
#include "plugin/NoOperationPlugin.h"
#include "plugin/SubproblemConstraintsManager.h"
#include "test_utils/LoggerStub.h"

namespace fs = std::filesystem;

// ---------------------------------------------------------------------------
// CouplingMapGenerator
// ---------------------------------------------------------------------------

TEST(CouplingMapGeneratorTest, ConstraintsFileOfEachSubproblem)
{
    const CouplingMap coupling_map = {{"master", {{"x", 0}}},
                                      {"sub_0.mps", {{"x", 0}}},
                                      {"sub_12.mps", {{"x", 1}}}};
    SubProblemConstraintMap subproblem_constraint_map;
    CouplingMap constraints_coupling_map;

    CouplingMapGenerator::BuildSubProblemConstraintMap(coupling_map,
                                                       subproblem_constraint_map,
                                                       constraints_coupling_map);

    EXPECT_EQ(subproblem_constraint_map,
              SubProblemConstraintMap({{"sub_0.mps", "constraints/constraints_0.mps"},
                                       {"sub_12.mps", "constraints/constraints_12.mps"}}));
    EXPECT_EQ(constraints_coupling_map,
              CouplingMap({{"constraints/constraints_0.mps", {{"x", 0}}},
                           {"constraints/constraints_12.mps", {{"x", 1}}}}));
}

// ---------------------------------------------------------------------------
// SubproblemConstraintsManager
// ---------------------------------------------------------------------------

class SubproblemConstraintsManagerTest: public ::testing::Test
{
protected:
    void SetUp() override
    {
        subproblem_ = std::make_shared<SubproblemSolver>(data_dir_ / "benders_sub.mps",
                                                         "",
                                                         SolverType::GLOP,
                                                         0,
                                                         VariableMap{{"x", 0}},
                                                         1.0);
        subproblem_->fix_linking_variables({{"x", 2.0}});
        manager_ = SubproblemConstraintsManager::FromConstraintsFile(
          data_dir_ / "benders_sub_constraints.mps",
          SolverType::GLOP,
          "",
          subproblem_);
    }

    const fs::path data_dir_ = fs::path(TEST_DATA_DIR) / "mps";
    SubproblemSolverPtr subproblem_;
    SubproblemConstraintsManagerPtr manager_;
};

TEST_F(SubproblemConstraintsManagerTest, AddedRowChangesSubproblemCost)
{
    std::string row_name = "y_min";

    const auto row = manager_->AddRows(row_name);

    EXPECT_EQ(row.row_names, std::vector<std::string>({"y_min"}));
    EXPECT_EQ(subproblem_->get_problem_row_num(), 2);
    ASSERT_EQ(subproblem_->solve(), OPTIMAL);
    EXPECT_NEAR(subproblem_->get_objective_value(), 8.0, 1e-6);
}

TEST_F(SubproblemConstraintsManagerTest, DeleteAddedRowsRestoresSubproblem)
{
    std::string row_name = "x_y_fix";
    manager_->AddRows(row_name);

    manager_->DeleteAddedRows(1);

    EXPECT_EQ(subproblem_->get_problem_row_num(), 1);
    ASSERT_EQ(subproblem_->solve(), OPTIMAL);
    EXPECT_NEAR(subproblem_->get_objective_value(), 6.0, 1e-6);
}

TEST_F(SubproblemConstraintsManagerTest, SolutionAndVariableIndexOfSubproblem)
{
    ASSERT_EQ(subproblem_->solve(), OPTIMAL);

    EXPECT_EQ(manager_->GetSubSolution().size(), 2u);
    EXPECT_NEAR(manager_->GetSubSolution()[1], 3.0, 1e-6);
    EXPECT_EQ(manager_->GetVariableIndexInSub("y"), 1);
    EXPECT_EQ(manager_->GetVariableIndexInSub("z"), -1);
}

TEST_F(SubproblemConstraintsManagerTest, UnknownRowThrows)
{
    std::string row_name = "unknown";

    EXPECT_THROW(manager_->AddRows(row_name), std::invalid_argument);
}

// ---------------------------------------------------------------------------
// Benders_MICRO_ITERS inputs and BendersPluginFactory
// ---------------------------------------------------------------------------

class MicroItersInputsTest: public ::testing::Test
{
protected:
    void SetUp() override
    {
        input_dir_ = fs::temp_directory_path()
                     / ("micro_iters_inputs_test_" + std::to_string(getpid()) + "_"
                        + std::to_string(counter_++));
        fs::create_directories(input_dir_);
        options_.INPUTROOT = input_dir_.string();
    }

    void TearDown() override
    {
        std::error_code ec;
        fs::remove_all(input_dir_, ec);
    }

    void write(const std::string& file_name, const std::string& content) const
    {
        std::ofstream(input_dir_ / file_name) << content;
    }

    void make_plugin() const
    {
        Benders_MICRO_ITERS plugin(options_, coupling_map_, nullptr, logger_);
    }

    fs::path input_dir_;
    BendersBaseOptions options_;
    const CouplingMap coupling_map_ = {{"master", {{"x", 0}}}, {"sub_0.mps", {{"x", 0}}}};
    const Logger logger_ = std::make_shared<Benders::Test::LoggerNOOPStub>();
    static inline int counter_ = 0;
};

TEST_F(MicroItersInputsTest, MissingConfigThrows)
{
    write("variable_names.txt", "x\n");

    EXPECT_THROW(make_plugin(), MicroIterationsPluginError);
}

TEST_F(MicroItersInputsTest, InvalidConfigThrows)
{
    write("micro_iterations_config.json", "{ not json");
    write("variable_names.txt", "x\n");

    EXPECT_THROW(make_plugin(), MicroIterationsPluginError);
}

TEST_F(MicroItersInputsTest, ConfigNotAnObjectThrows)
{
    write("micro_iterations_config.json", "[]");
    write("variable_names.txt", "x\n");

    EXPECT_THROW(make_plugin(), MicroIterationsPluginError);
}

TEST_F(MicroItersInputsTest, MissingPluginLibPathThrows)
{
    write("micro_iterations_config.json", R"({"warm_start": true})");
    write("variable_names.txt", "x\n");

    EXPECT_THROW(make_plugin(), MicroIterationsPluginError);
}

TEST_F(MicroItersInputsTest, MissingVariableNamesThrows)
{
    write("micro_iterations_config.json", R"({"plugin_lib_path": "plugin.so"})");

    EXPECT_THROW(make_plugin(), MicroIterationsPluginError);
}

TEST_F(MicroItersInputsTest, MissingPluginLibraryThrows)
{
    write("micro_iterations_config.json", R"({"plugin_lib_path": "missing_plugin.so"})");
    write("variable_names.txt", "x\n");

    try
    {
        make_plugin();
        FAIL() << "expected MicroIterationsPluginError";
    }
    catch (const MicroIterationsPluginError& e)
    {
        EXPECT_NE(std::string(e.what()).find("missing_plugin.so"), std::string::npos);
    }
}

TEST_F(MicroItersInputsTest, CompactCacheThrows)
{
    options_.CACHE_PROBLEMS = CacheProblems::COMPACT;

    EXPECT_THROW(make_plugin(), std::invalid_argument);
}

TEST_F(MicroItersInputsTest, FactoryWithoutMicroIterationsMakesNoOperationPlugin)
{
    BendersPluginFactory factory(options_);

    const auto plugin = factory.CreatePlugin(coupling_map_, false, nullptr, logger_);

    EXPECT_NE(std::dynamic_pointer_cast<NoOperationPlugin>(plugin), nullptr);
    EXPECT_TRUE(plugin->ShouldRestoreSubproblemBasis());
}

TEST_F(MicroItersInputsTest, FactoryWithMicroIterationsChecksInputs)
{
    BendersPluginFactory factory(options_);

    EXPECT_THROW(factory.CreatePlugin(coupling_map_, true, nullptr, logger_),
                 MicroIterationsPluginError);
}

// ---------------------------------------------------------------------------
// Benders_MICRO_ITERS with the dummy plugin library
//
// The study has one subproblem, sub_0.mps (benders_sub.mps), whose constraints file is
// constraints/constraints_0.mps (benders_sub_constraints.mps). The dummy plugin returns the
// constraints listed in sub_0_master_<it>_micro_<micro_it>.txt, nothing if it does not exist.
// ---------------------------------------------------------------------------

class MicroItersDummyPluginTest: public ::testing::Test
{
protected:
    void SetUp() override
    {
        input_dir_ = fs::temp_directory_path()
                     / ("micro_iters_dummy_plugin_test_" + std::to_string(getpid()) + "_"
                        + std::to_string(counter_++));
        fs::create_directories(input_dir_ / "constraints");
        fs::copy_file(data_dir_ / "benders_sub_constraints.mps",
                      input_dir_ / "constraints" / "constraints_0.mps");
        write("variable_names.txt", "y\n");
        options_.INPUTROOT = input_dir_.string();
        options_.OUTPUTROOT = input_dir_.string();
        options_.SUBPROBLEM_SOLVER = SolverType::GLOP;
        options_.MICRO_ITERATIONS = true;

        subproblem_ = std::make_shared<SubproblemSolver>(data_dir_ / "benders_sub.mps",
                                                         "",
                                                         SolverType::GLOP,
                                                         0,
                                                         VariableMap{{"x", 0}},
                                                         1.0);
        subproblem_->fix_linking_variables({{"x", 2.0}});
    }

    void TearDown() override
    {
        std::error_code ec;
        fs::remove_all(input_dir_, ec);
    }

    void write(const std::string& file_name, const std::string& content) const
    {
        std::ofstream(input_dir_ / file_name) << content;
    }

    // Plugin started on the subproblem, as BendersSequential does with NO_CACHE
    std::unique_ptr<Benders_MICRO_ITERS> start_plugin(bool warm_start) const
    {
        write("micro_iterations_config.json",
              std::string(R"({"plugin_lib_path": ")") + DUMMY_PLUGIN_PATH
                + R"(", "warm_start": )" + (warm_start ? "true" : "false") + "}");
        auto plugin = std::make_unique<Benders_MICRO_ITERS>(options_,
                                                            coupling_map_,
                                                            nullptr,
                                                            logger_);
        plugin->OnBendersStart({{"sub_0.mps", subproblem_}}, options_, "");
        return plugin;
    }

    // One micro iteration of sub_0.mps at Benders iteration 1, true if rows were added
    static bool micro_iteration(Benders_MICRO_ITERS& plugin, int num_micro_iter)
    {
        bool added_rows = false;
        plugin.OnBendersMicroIterationEnd("sub_0.mps", added_rows, "0", 1, num_micro_iter);
        return added_rows;
    }

    const fs::path data_dir_ = fs::path(TEST_DATA_DIR) / "mps";
    fs::path input_dir_;
    BendersBaseOptions options_;
    SubproblemSolverPtr subproblem_;
    const CouplingMap coupling_map_ = {{"master", {{"x", 0}}}, {"sub_0.mps", {{"x", 0}}}};
    const Logger logger_ = std::make_shared<Benders::Test::LoggerNOOPStub>();
    static inline int counter_ = 0;
};

TEST_F(MicroItersDummyPluginTest, LoadsPluginLibrary)
{
    const auto plugin = start_plugin(false);

    EXPECT_FALSE(plugin->ShouldRestoreSubproblemBasis());
}

TEST_F(MicroItersDummyPluginTest, WarmStartRestoresSubproblemBasis)
{
    EXPECT_TRUE(start_plugin(true)->ShouldRestoreSubproblemBasis());
}

TEST_F(MicroItersDummyPluginTest, FactoryWithMicroIterationsMakesMicroItersPlugin)
{
    write("micro_iterations_config.json",
          std::string(R"({"plugin_lib_path": ")") + DUMMY_PLUGIN_PATH + R"("})");
    BendersPluginFactory factory(options_);

    const auto plugin = factory.CreatePlugin(coupling_map_, true, nullptr, logger_);

    EXPECT_NE(std::dynamic_pointer_cast<Benders_MICRO_ITERS>(plugin), nullptr);
}

TEST_F(MicroItersDummyPluginTest, RunCallsAllPluginLibraryFunctions)
{
    auto plugin = start_plugin(false);
    std::map<std::string, double> master_out = {{"x", 2.0}};
    int num_iter = 1;

    EXPECT_NO_THROW({
        plugin->OnBendersIterationStart();
        plugin->OnBendersMasterResolutionStart();
        plugin->OnBendersMasterResolutionEnd(master_out, num_iter);
        plugin->OnBendersSubResolutionStart(subproblem_, "sub_0.mps");
        plugin->OnBendersMicroIterationStart();
        EXPECT_EQ(subproblem_->solve(), OPTIMAL);
        EXPECT_FALSE(micro_iteration(*plugin, 1));
        plugin->OnBendersSubResolutionEnd();
        plugin->OnBendersIterationEnd();
        plugin->OnBendersEnd();
    });
}

TEST_F(MicroItersDummyPluginTest, MicroIterationAddsReturnedConstraints)
{
    write("sub_0_master_1_micro_1.txt", "y_min\n");
    auto plugin = start_plugin(false);
    ASSERT_EQ(subproblem_->solve(), OPTIMAL);
    ASSERT_NEAR(subproblem_->get_objective_value(), 6.0, 1e-6);

    EXPECT_TRUE(micro_iteration(*plugin, 1));

    EXPECT_EQ(subproblem_->get_problem_row_num(), 2);
    ASSERT_EQ(subproblem_->solve(), OPTIMAL);
    EXPECT_NEAR(subproblem_->get_objective_value(), 8.0, 1e-6);
    // No file for the second micro iteration: nothing more to add, the loop stops
    EXPECT_FALSE(micro_iteration(*plugin, 2));
    EXPECT_EQ(subproblem_->get_problem_row_num(), 2);
}

TEST_F(MicroItersDummyPluginTest, WithoutWarmStartAddedRowsAreDeletedAtIterationEnd)
{
    write("sub_0_master_1_micro_1.txt", "y_min\ny_max\n");
    auto plugin = start_plugin(false);
    ASSERT_EQ(subproblem_->solve(), OPTIMAL);
    ASSERT_TRUE(micro_iteration(*plugin, 1));
    ASSERT_EQ(subproblem_->get_problem_row_num(), 3);

    plugin->OnBendersIterationEnd();

    EXPECT_EQ(subproblem_->get_problem_row_num(), 1);
}

TEST_F(MicroItersDummyPluginTest, WithWarmStartAddedRowsAreKept)
{
    write("sub_0_master_1_micro_1.txt", "y_min\n");
    auto plugin = start_plugin(true);
    ASSERT_EQ(subproblem_->solve(), OPTIMAL);
    ASSERT_TRUE(micro_iteration(*plugin, 1));

    plugin->OnBendersIterationEnd();

    EXPECT_EQ(subproblem_->get_problem_row_num(), 2);
}

TEST_F(MicroItersDummyPluginTest, UnknownReturnedConstraintThrows)
{
    write("sub_0_master_1_micro_1.txt", "unknown\n");
    auto plugin = start_plugin(false);
    ASSERT_EQ(subproblem_->solve(), OPTIMAL);

    EXPECT_THROW(micro_iteration(*plugin, 1), std::invalid_argument);
}
