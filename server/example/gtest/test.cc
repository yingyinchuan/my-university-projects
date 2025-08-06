#include <gtest/gtest.h>

#include <iostream>
#include <string>

int abs(int x) { return x > 0 ? x : -x; }

TEST(测试名称, 绝对值) { ASSERT_EQ(30, abs(-30)); }

TEST(测试名称, 字符串) {
  std::string str = "Hello";
  EXPECT_EQ(str, "hello");
  printf("失败后打印\n");
  ASSERT_EQ(str, "Hello");
}

int main(int argc, char *argv[]) {
  // 单元测试初始化
  testing::InitGoogleTest(&argc, argv);

  return RUN_ALL_TESTS();
}