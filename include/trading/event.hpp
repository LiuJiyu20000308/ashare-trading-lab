#pragma once
#include "trading/types.hpp"
#include <array>
#include <string_view>

namespace trading {
    enum class Kind { Submit, Ack, Fill, CancelRequest, CancelConfirmed, CancelRejected };
    inline constexpr std::array<std::string_view, 6> names{
        "Submit", "Ack", "Fill", "CancelRequest", "CancelConfirmed", "CancelRejected"
    };

    // 内部事件已归一化。若外部回报省略证券，适配层可按原单补齐。
    struct Event {
        int seq;
        Kind kind;
        OrderId order_id;
        InstrumentId instrument_id;
        Side side;
        Quantity qty = 0;
        Money price_fen = 0;
        TradeId trade_id{};
    };
}  // namespace trading
