#include <gtest/gtest.h>

#include "PhotoSyncPlan.h"

using photosync::Remote;
using photosync::Step;

TEST(PhotoSyncPlan, NewPhotosAreDownloadedToTheirFolder) {
  const auto steps = photosync::plan({{"a", "Beach", false}, {"b", "Cat", true}}, {});
  ASSERT_EQ(steps.size(), 2u);
  EXPECT_EQ(steps[0].kind, Step::Download);
  EXPECT_EQ(steps[0].to, "/Photos/Beach.bmp");
  EXPECT_EQ(steps[1].to, "/sleep/Cat.bmp");
}

TEST(PhotoSyncPlan, NothingToDoWhenTheCardMatches) {
  EXPECT_TRUE(photosync::plan({{"a", "Beach", false}}, {{"a", "/Photos/Beach.bmp"}}).empty());
}

TEST(PhotoSyncPlan, RenamedOrSwitchedPhotosMove) {
  const auto steps = photosync::plan({{"a", "Beach", true}}, {{"a", "/Photos/Beach.bmp"}});
  ASSERT_EQ(steps.size(), 1u);
  EXPECT_EQ(steps[0].kind, Step::Move);
  EXPECT_EQ(steps[0].from, "/Photos/Beach.bmp");
  EXPECT_EQ(steps[0].to, "/sleep/Beach.bmp");
}

TEST(PhotoSyncPlan, DeletedPhotosAreRemovedFirst) {
  const auto steps = photosync::plan({{"b", "Beach", false}}, {{"a", "/Photos/Beach.bmp"}});
  ASSERT_EQ(steps.size(), 2u);
  EXPECT_EQ(steps[0].kind, Step::Remove);
  EXPECT_EQ(steps[0].from, "/Photos/Beach.bmp");
  EXPECT_EQ(steps[1].kind, Step::Download);
  EXPECT_EQ(steps[1].to, "/Photos/Beach.bmp");
}

TEST(PhotoSyncPlan, ChangingOnlyCapitalsIsNotAMove) {
  EXPECT_TRUE(photosync::plan({{"a", "beach", false}}, {{"a", "/Photos/Beach.bmp"}}).empty());
}
