#pragma once
#include <cstdint>
#include <string>

namespace trading {
    using InstrumentId = std::uint32_t;  // 0 保留，ID 由证券表显式分配
    using OrderId = std::string;         // 单账户内唯一的本地订单号
    using TradeId = std::string;
    using Quantity = std::int64_t;       // 股
    using Money = std::int64_t;          // 分（普通 A 股练习）
    enum class Side { Buy, Sell };
    enum class Exchange { SSE, SZSE };
}  // namespace trading
