#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace trading {
using Quantity = std::int64_t;  // 股
using Money = std::int64_t;     // 分
enum class Side { Buy, Sell };
enum class Kind { Submit, Ack, Fill, CancelRequest, CancelConfirmed, CancelRejected };
inline constexpr std::array<std::string_view, 6> names{
    "Submit", "Ack", "Fill", "CancelRequest", "CancelConfirmed", "CancelRejected"
};
struct Event {
    int seq;
    Kind kind;
    std::string order_id;
    Side side;
    Quantity qty = 0;
    Money price_fen = 0;
    std::string trade_id{};
};
}  // namespace trading
