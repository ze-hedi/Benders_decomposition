// ===========================================================================
//
//  Unit tests for BendersParallelRunner, on a toy study:
//    master: benders_master_mip.mps, subproblems: two copies of benders_sub_frac.mps, x linking
//    min x + 3 * max(0, 5.5 - x) over the integers of [0, 10]: optimum 6 at x = 6
//
// ===========================================================================

#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <unistd.h>

#include "gtest/gtest.h"
#include "implementations/BendersParallelRunner.h"

namespace fs = std::filesystem;

namespace
{
class BendersParallelRunnerTest: public ::testing::Test
{
protected:
    fs::path study_;

    void SetUp() override
    {
        study_ = fs::temp_directory_path()
                 / ("benders_parallel_runner_test_" + std::to_string(getpid()));
        fs::create_directories(study_);
        const fs::path mps_dir = fs::path(TEST_DATA_DIR) / "mps";
        fs::copy_file(mps_dir / "benders_master_mip.mps", study_ / "master.mps");
        fs::copy_file(mps_dir / "benders_sub_frac.mps", study_ / "SP1.mps");
        fs::copy_file(mps_dir / "benders_sub_frac.mps", study_ / "SP2.mps");
        std::ofstream(study_ / OPTIONS_FILE_NAME)
          << R"({"MASTER_SOLVER": "HIGHS", "SUBPROBLEM_SOLVER": "GLOP"})";
        std::ofstream(study_ / STRUCTURE_FILE_NAME) << "master x 0\nSP1.mps x 0\nSP2.mps x 0\n";
    }

    void TearDown() override
    {
        std::error_code ec;
        fs::remove_all(study_, ec);
    }
};
} // namespace

TEST_F(BendersParallelRunnerTest, EveryInstanceReachesTheOptimum)
{
    BendersParallelRunner runner(BendersOptionsManager(study_), 3);

    runner.launch();

    ASSERT_EQ(runner.Instances().size(), 3u);
    EXPECT_FALSE(runner.isExceptionRaised());
    for (const auto& instance: runner.Instances())
    {
        EXPECT_NEAR(instance->BestIterationWorkerMaster()._best_ub, 6.0, 1e-6);
    }
}

TEST_F(BendersParallelRunnerTest, EveryInstanceWritesToItsOwnFolder)
{
    BendersParallelRunner runner(BendersOptionsManager(study_), 2);

    runner.launch();

    EXPECT_TRUE(fs::exists(study_ / "output" / "instance_0" / "reportbenders.txt"));
    EXPECT_TRUE(fs::exists(study_ / "output" / "instance_1" / "reportbenders.txt"));
}

TEST_F(BendersParallelRunnerTest, MpsAreReadOnlyOnce)
{
    BendersParallelRunner runner(BendersOptionsManager(study_), 2);
    for (const auto* name: {"master.mps", "SP1.mps", "SP2.mps"})
    {
        fs::remove(study_ / name);
    }

    runner.launch();

    EXPECT_FALSE(runner.isExceptionRaised());
    for (const auto& instance: runner.Instances())
    {
        EXPECT_NEAR(instance->BestIterationWorkerMaster()._best_ub, 6.0, 1e-6);
    }
}

TEST_F(BendersParallelRunnerTest, EveryInstanceHasItsOwnId)
{
    BendersParallelRunner runner(BendersOptionsManager(study_), 3);

    std::set<std::string> ids;
    for (const auto& instance: runner.Instances())
    {
        ids.insert(instance->InstanceId());
    }
    EXPECT_EQ(ids.size(), 3u);
}
