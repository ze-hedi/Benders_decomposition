// ===========================================================================
//
//  Unit tests for BendersIterationDataSender. The POST to a running server is not covered:
//  Send(), SetInstance() and SendEnd() are only checked to fail without one.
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

TEST(BendersIterationDataSenderTest, InstanceIdIsTheOneSet)
{
    BendersIterationDataSender sender;
    sender.SetInstanceId("3f2b8c1e-9d4a-4f6b-a1c2-7e5d9b0f8a34");

    EXPECT_EQ(sender.InstanceId(), "3f2b8c1e-9d4a-4f6b-a1c2-7e5d9b0f8a34");
}

TEST(BendersIterationDataSenderTest, SetInstanceWithoutServerReturnsNull)
{
    // Port 9 (discard) has no HTTP server
    const BendersIterationDataSender sender("http://127.0.0.1:9/");

    EXPECT_TRUE(sender.SetInstance().isNull());
}

TEST(BendersIterationDataSenderTest, SendEndWithoutServerReturnsNull)
{
    // Port 9 (discard) has no HTTP server
    const BendersIterationDataSender sender("http://127.0.0.1:9");

    EXPECT_TRUE(sender.SendEnd().isNull());
}
