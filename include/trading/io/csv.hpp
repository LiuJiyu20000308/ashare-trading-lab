#pragma once
#include "trading/event.hpp"
#include <istream>
#include <vector>

namespace trading {
// 教学数据格式：固定七列、无引号，按 seq 严格递增。
std::vector<Event> read_events(std::istream& input);
}  // namespace trading
