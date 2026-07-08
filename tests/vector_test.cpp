#include "vector.h"

#include <gtest/gtest.h>

TEST(VectorTest, PushBackStoresValues)
{
    vector<int> values;

    values.push_back(1);
    values.push_back(2);
    values.push_back(3);

    EXPECT_EQ(values.size(), 3U);
    EXPECT_EQ(values[0], 1);
    EXPECT_EQ(values[1], 2);
    EXPECT_EQ(values[2], 3);
}

TEST(VectorTest, PopBackRemovesLastValue)
{
    vector<int> values;

    values.push_back(1);
    values.push_back(2);
    values.pop_back();

    EXPECT_EQ(values.size(), 1U);
    EXPECT_EQ(values[0], 1);
}

TEST(VectorTest, ClearRemovesAllValues)
{
    vector<int> values;

    values.push_back(1);
    values.push_back(2);
    values.clear();

    EXPECT_EQ(values.size(), 0U);
}
