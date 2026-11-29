// ===========================================================================
//
//  Unit tests for SolverRowExtractor.
//
//  benders_sub_constraints.mps: the columns of benders_sub.mps (x free, y >= 0) and the rows
//    dem:      x + y >= 5
//    y_min:        y >= 4
//    y_max:        y <= 7
//    x_y_fix:  x + y  = 9
//
// ===========================================================================

#include <filesystem>
#include <memory>
#include <stdexcept>
#include <vector>

#include "gtest/gtest.h"
#include "solvers/SolverRowExtractor.h"
#include "solvers/SubproblemSolver.h"

namespace fs = std::filesystem;

class SolverRowExtractorTest: public ::testing::Test
{
protected:
    std::shared_ptr<SolverMathOpt> make_constraints_solver() const
    {
        return std::make_shared<SolverMathOpt>(data_dir_ / "benders_sub_constraints.mps",
                                               "",
                                               SolverType::GLOP);
    }

    const fs::path data_dir_ = fs::path(TEST_DATA_DIR) / "mps";
};

TEST_F(SolverRowExtractorTest, RowByName)
{
    SolverRowExtractor extractor(make_constraints_solver());

    const auto row = extractor.GetRow("y_min");

    EXPECT_EQ(row.mstart, std::vector<int>({0, 1}));
    EXPECT_EQ(row.mclind, std::vector<int>({1}));
    EXPECT_EQ(row.dmatval, std::vector<double>({1.0}));
    EXPECT_EQ(row.qrtype_p, std::vector<char>({'G'}));
    EXPECT_EQ(row.rhs, std::vector<double>({4.0}));
    EXPECT_EQ(row.row_names, std::vector<std::string>({"y_min"}));
}

TEST_F(SolverRowExtractorTest, RowTypes)
{
    SolverRowExtractor extractor(make_constraints_solver());

    EXPECT_EQ(extractor.GetRow("y_max").qrtype_p, std::vector<char>({'L'}));
    EXPECT_EQ(extractor.GetRow("x_y_fix").qrtype_p, std::vector<char>({'E'}));
}

TEST_F(SolverRowExtractorTest, RowByPositionHasNoName)
{
    const auto row = SolverRowExtractor::GetRow(make_constraints_solver(), 3);

    EXPECT_EQ(row.mclind, std::vector<int>({0, 1}));
    EXPECT_EQ(row.rhs, std::vector<double>({9.0}));
    EXPECT_TRUE(row.row_names.empty());
}

TEST_F(SolverRowExtractorTest, UnknownRowNameThrows)
{
    SolverRowExtractor extractor(make_constraints_solver());

    EXPECT_THROW(extractor.GetRow("unknown"), std::invalid_argument);
}

TEST_F(SolverRowExtractorTest, RowPositionOutOfRangeThrows)
{
    EXPECT_THROW(SolverRowExtractor::GetRow(make_constraints_solver(), 4), std::out_of_range);
}

// The extracted row is added to the subproblem it was written for
TEST_F(SolverRowExtractorTest, ExtractedRowAddsToSubproblem)
{
    SolverRowExtractor extractor(make_constraints_solver());
    SubproblemSolver
      subproblem(data_dir_ / "benders_sub.mps", "", SolverType::GLOP, 0, {{"x", 0}}, 1.0);
    subproblem.fix_linking_variables({{"x", 2.0}});

    subproblem.AddRow(extractor.GetRow("x_y_fix"));

    ASSERT_EQ(subproblem.solve(), OPTIMAL);
    EXPECT_NEAR(subproblem.get_objective_value(), 14.0, 1e-6);
}
