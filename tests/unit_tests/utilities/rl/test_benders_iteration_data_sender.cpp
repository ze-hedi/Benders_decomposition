// ===========================================================================
//
//  Unit tests for BendersIterationDataSender. The POST to a running server is not covered:
//  Send() and SetInstance() are only checked to fail without one.
//
// ===========================================================================

#include <regex>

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

TEST(BendersIterationDataSenderTest, InstanceIdIsUuidV4)
{
    const BendersIterationDataSender sender;

    const std::regex uuid_v4("[0-9a-f]{8}-[0-9a-f]{4}-4[0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}");
    EXPECT_TRUE(std::regex_match(sender.InstanceId(), uuid_v4)) << sender.InstanceId();
}

TEST(BendersIterationDataSenderTest, EachSenderHasItsOwnInstanceId)
{
    const BendersIterationDataSender first;
    const BendersIterationDataSender second;

    EXPECT_NE(first.InstanceId(), second.InstanceId());
}

TEST(BendersIterationDataSenderTest, SetInstanceWithoutServerReturnsNull)
{
    // Port 9 (discard) has no HTTP server
    const BendersIterationDataSender sender("http://127.0.0.1:9/");

    EXPECT_TRUE(sender.SetInstance().isNull());
}
