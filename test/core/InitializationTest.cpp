#include<gtest/gtest.h>

TEST(ContextTest, Initialization){
    int expected = 1;
    int actual = 1;

    EXPECT_EQ(expected, actual);
}