#pragma once
#include "trading/types.hpp"
#include <ostream>

namespace trading {
// 单证券、单交易日。today_buy 不增加今日可卖量。
struct Position {
    Quantity yesterday = 0;
    Quantity today_buy = 0;
    Quantity today_sell = 0;
    Quantity frozen_sell = 0;

    Quantity total() const noexcept { return (yesterday - today_sell) + today_buy; }
    Quantity sellable() const noexcept { return yesterday - today_sell - frozen_sell; }
    bool operator==(const Position&) const = default;
};

inline std::ostream& operator<<(std::ostream& os, const Position& p) {
    return os << "持仓=" << p.total() << " 可卖=" << p.sellable()
              << " 冻结股=" << p.frozen_sell;
}
}  // namespace trading
