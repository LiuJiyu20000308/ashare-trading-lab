#pragma once
#include "trading/types.hpp"
#include <array>
#include <string_view>

namespace trading {
enum class Status { Pending, Accepted, Partial, CancelPending, Canceled, Filled, Rejected };
inline constexpr std::array<std::string_view, 7> status_names{
    "Pending", "Accepted", "Partial", "CancelPending", "Canceled", "Filled", "Rejected"
};

// 策略、风控和网关共享的委托内容，不依赖 CSV 或某个 SDK。
struct OrderRequest {
    OrderId order_id;
    InstrumentId instrument_id;
    Side side;
    Quantity qty;
    Money limit_fen;
};

struct Order {
    OrderRequest request;
    Quantity filled = 0;
    Status status = Status::Pending;
    Quantity remaining() const noexcept { return request.qty - filled; }
};
}  // namespace trading
