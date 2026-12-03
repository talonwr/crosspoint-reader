#include <Epub/Epub/PageLink.h>
#include <gtest/gtest.h>

#include <cstring>
#include <new>
#include <vector>

TEST(PageLinkTest, HitAreaIncludesFingerSlopAndMinimumWidth) {
  PageLink link;
  link.x = 100;
  link.y = 50;
  link.width = 8;
  link.height = 20;

  EXPECT_TRUE(link.contains(90, 44, 6, 28));
  EXPECT_TRUE(link.contains(117, 75, 6, 28));
  EXPECT_FALSE(link.contains(89, 50, 6, 28));
  EXPECT_FALSE(link.contains(118, 50, 6, 28));
  EXPECT_FALSE(link.contains(100, 76, 6, 28));
}

TEST(PageLinkTest, ConstructionZeroesTheWholeHrefBuffer) {
  // Page::serialize writes all FOOTNOTE_HREF_LEN bytes of href, while addLink copies only the
  // string. Bytes past the terminator must not carry whatever the allocation held before.
  alignas(PageLink) unsigned char storage[sizeof(PageLink)];
  std::memset(storage, 0xAA, sizeof(storage));
  auto* link = new (storage) PageLink();
  for (size_t i = 0; i < sizeof(link->href); ++i) {
    EXPECT_EQ(link->href[i], '\0') << "byte " << i;
  }
  link->~PageLink();
}

namespace {
PageLink makeLink(const char* href, int16_t y) {
  PageLink link;
  strncpy(link.href, href, sizeof(link.href) - 1);
  link.y = y;
  link.width = 10;
  link.height = 10;
  return link;
}
}  // namespace

TEST(PageLinkTest, RepeatedHrefsClaimSuccessiveLinks) {
  // A contents list where three entries point at the same chapter (#3915).
  const std::vector<PageLink> links = {makeLink("ch1.html#p2", 0), makeLink("ch1.html#p2", 20),
                                       makeLink("ch1.html#p2", 40), makeLink("ch2.html#p3", 60)};
  uint32_t claimed = 0;
  EXPECT_EQ(claimLinkForHref(links, "ch1.html#p2", claimed), 0);
  EXPECT_EQ(claimLinkForHref(links, "ch1.html#p2", claimed), 1);
  EXPECT_EQ(claimLinkForHref(links, "ch1.html#p2", claimed), 2);
  EXPECT_EQ(claimLinkForHref(links, "ch1.html#p2", claimed), -1);
  EXPECT_EQ(claimLinkForHref(links, "ch2.html#p3", claimed), 3);
}

TEST(PageLinkTest, ClaimIgnoresOrderOfDistinctHrefs) {
  // Right-to-left lines store links in visual order, so a later footnote can own an earlier link.
  const std::vector<PageLink> links = {makeLink("#b", 0), makeLink("#a", 0)};
  uint32_t claimed = 0;
  EXPECT_EQ(claimLinkForHref(links, "#a", claimed), 1);
  EXPECT_EQ(claimLinkForHref(links, "#b", claimed), 0);
  EXPECT_EQ(claimLinkForHref(links, "#missing", claimed), -1);
}
