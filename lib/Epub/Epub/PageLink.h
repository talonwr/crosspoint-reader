#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

#include "FootnoteEntry.h"

// One laid-out internal EPUB link. Coordinates are relative to the page origin;
// the reader adds its oriented margins when hit-testing the displayed page.
struct PageLink {
  char href[FOOTNOTE_HREF_LEN];
  int16_t x = 0;
  int16_t y = 0;
  int16_t width = 0;
  int16_t height = 0;

  // Zero the whole buffer: Page::serialize writes all of href, not just the string.
  PageLink() : href{} {}

  bool contains(const int pageX, const int pageY, const int slop, const int minWidth) const {
    const int horizontalSlop = std::max(slop, (minWidth - width) / 2);
    return pageX >= x - horizontalSlop && pageX < x + width + horizontalSlop && pageY >= y - slop &&
           pageY < y + height + slop;
  }
};

// Returns the index of the first link with this href whose bit is not yet set
// in claimed, and sets that bit; -1 if none. Links that share an href (such as
// a list of links to one chapter) then each go to their own footnote entry.
// Only the first 32 links can be claimed; Page caps links at 32.
inline int claimLinkForHref(const std::vector<PageLink>& links, const char* href, uint32_t& claimed) {
  const size_t count = std::min<size_t>(links.size(), 32);
  for (size_t i = 0; i < count; ++i) {
    const uint32_t bit = uint32_t{1} << i;
    if ((claimed & bit) == 0 && strcmp(links[i].href, href) == 0) {
      claimed |= bit;
      return static_cast<int>(i);
    }
  }
  return -1;
}
