// ===========================================================================
//
//  Unit tests for BendersIterationDataSender. The POST to a running server is not covered:
//  Send() is only checked to fail without one.
//
// ===========================================================================

#include "gtest/gtest.h"
#include "utilities/rl/BendersIterationDataSender.h"

TEST(BendersIterationDataSenderTest, RewardIsZeroOnFirstIteration)
{
    BendersIterationDataSender sender;
    sender.SetBoundaries(50.0, 100.0, 1);

    EXPECT_DOUBLE_EQ(sender.ComputeReward(), 0.0);
}

TEST(BendersIterationDataSenderTest, SendWithoutServerReturnsNull)
{
    // Port 9 (discard) has no HTTP server
    BendersIterationDataSender sender("http://127.0.0.1:9");
    sender.SetBoundaries(50.0, 100.0, 1);
    sender.SetSubProblemData({});
    sender.BuildStateVector();

    EXPECT_TRUE(sender.Send().isNull());
}
