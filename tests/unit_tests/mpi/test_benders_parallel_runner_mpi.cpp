// ===========================================================================
//
//  BendersParallelRunner with BendersMpi instances, run on several processes, on a toy study:
//    master: benders_master_mip.mps, subproblems: three copies of benders_sub_frac.mps,
//    x linking. min x + 3 * max(0, 5.5 - x) over the integers of [0, 10]: optimum 6 at x = 6
//
// ===========================================================================

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <unistd.h>

#include "gtest/gtest.h"
#include "implementations/BendersParallelRunner.h"

namespace fs = std::filesystem;

class BendersParallelRunnerMpiTest: public ::testing::Test
{
protected:
    void SetUp() override
    {
        // Rank 0 names and fills the study, every rank reads it
        std::string dir;
        if (world_.rank() == 0)
        {
            dir = (fs::temp_directory_path()
                   / ("benders_parallel_runner_mpi_test_" + std::to_string(getpid()) + "_"
                      + std::to_string(counter_++)))
                    .string();
            fs::create_directories(dir);
            const fs::path mps_dir = fs::path(TEST_DATA_DIR) / "mps";
            fs::copy_file(mps_dir / "benders_master_mip.mps", fs::path(dir) / "master.mps");
            for (int i = 1; i <= 3; ++i)
            {
                fs::copy_file(mps_dir / "benders_sub_frac.mps",
                              fs::path(dir) / ("SP" + std::to_string(i) + ".mps"));
            }
            std::ofstream(fs::path(dir) / OPTIONS_FILE_NAME)
              << R"({"MASTER_SOLVER": "HIGHS", "SUBPROBLEM_SOLVER": "GLOP", "ALGORITHM": "MPI"})";
            std::ofstream(fs::path(dir) / STRUCTURE_FILE_NAME)
              << "master x 0\nSP1.mps x 0\nSP2.mps x 0\nSP3.mps x 0\n";
        }
        mpi::broadcast(world_, dir, 0);
        study_ = dir;
    }

    void TearDown() override
    {
        world_.barrier();
        if (world_.rank() == 0)
        {
            std::error_code ec;
            fs::remove_all(study_, ec);
        }
    }

    // The MPS of a rank are removed once read: the instances must run on clones
    void remove_mps()
    {
        world_.barrier();
        if (world_.rank() == 0)
        {
            for (const auto& entry: fs::directory_iterator(study_))
            {
                if (entry.path().extension() == ".mps")
                {
                    fs::remove(entry.path());
                }
            }
        }
        world_.barrier();
    }

    mpi::communicator world_;
    fs::path study_;
    static inline int counter_ = 0;
};

TEST_F(BendersParallelRunnerMpiTest, EveryInstanceReachesTheOptimumWithoutReadingAgain)
{
    BendersParallelRunner runner(BendersOptionsManager(study_), 3, world_);
    remove_mps();

    runner.launch();

    ASSERT_EQ(runner.Instances().size(), 3u);
    EXPECT_FALSE(runner.isExceptionRaised());
    // Only rank 0 holds the master and the bounds
    if (world_.rank() == 0)
    {
        for (const auto& instance: runner.Instances())
        {
            EXPECT_NEAR(instance->BestIterationWorkerMaster()._best_ub, 6.0, 1e-6);
        }
        EXPECT_TRUE(fs::exists(study_ / "output" / "instance_0" / "reportbenders.txt"));
        EXPECT_TRUE(fs::exists(study_ / "output" / "instance_2" / "reportbenders.txt"));
    }
}

int main(int argc, char** argv)
{
    const mpi::environment env(argc, argv, mpi::threading::multiple);
    if (env.thread_level() < mpi::threading::multiple)
    {
        std::cerr << "MPI_THREAD_MULTIPLE is not supported, skipped\n";
        return 0;
    }
    ::testing::InitGoogleTest(&argc, argv);
    // Only rank 0 prints the results
    if (mpi::communicator().rank() != 0)
    {
        delete ::testing::UnitTest::GetInstance()->listeners().Release(
          ::testing::UnitTest::GetInstance()->listeners().default_result_printer());
    }
    return RUN_ALL_TESTS();
}
