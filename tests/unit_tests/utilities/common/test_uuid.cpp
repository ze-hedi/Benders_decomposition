// ===========================================================================
//
//  Unit tests for NewUuid
//
// ===========================================================================

#include <regex>

#include "gtest/gtest.h"
#include "utilities/common/Uuid.h"

TEST(UuidTest, IsUuidV4)
{
    const std::string uuid = NewUuid();

    const std::regex uuid_v4("[0-9a-f]{8}-[0-9a-f]{4}-4[0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}");
    EXPECT_TRUE(std::regex_match(uuid, uuid_v4)) << uuid;
}

TEST(UuidTest, EachCallGivesANewOne)
{
    EXPECT_NE(NewUuid(), NewUuid());
}
