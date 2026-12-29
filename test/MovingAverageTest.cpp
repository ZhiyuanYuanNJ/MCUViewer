#include <gtest/gtest.h>

#include "MovingAverage.hpp"

TEST(MovingAverageTest, AveragesOnlyReceivedSamplesBeforeWindowFills)
{
	MovingAverage average(3);
	EXPECT_DOUBLE_EQ(average.filter(10.0), 10.0);
	EXPECT_DOUBLE_EQ(average.filter(20.0), 15.0);
	EXPECT_DOUBLE_EQ(average.filter(30.0), 20.0);
	EXPECT_DOUBLE_EQ(average.filter(40.0), 30.0);
}
