#pragma once
#include "trading/account.hpp"
#include "trading/instrument.hpp"
#include "trading/order.hpp"
#include <limits>

namespace trading {
// 首周的纯检查函数，后续在这里加入交易时段、费率和限额等规则。
enum class RejectReason { None, InvalidOrder, InsufficientCash, InsufficientPosition };

inline RejectReason check_order(const Account& account, const Instrument& instrument,
                                const OrderRequest& request) {
    if (instrument.tick_fen <= 0 || instrument.buy_lot <= 0 ||
        request.instrument_id != instrument.id || request.order_id.empty() ||
        request.qty <= 0 || request.limit_fen <= 0 ||
        request.limit_fen > std::numeric_limits<Money>::max() / request.qty ||
        request.limit_fen % instrument.tick_fen != 0)
        return RejectReason::InvalidOrder;

    if (request.side == Side::Buy) {
        if (request.qty % instrument.buy_lot != 0) return RejectReason::InvalidOrder;
        if (account.available_cash() < request.qty * request.limit_fen)
            return RejectReason::InsufficientCash;
    } else if (request.side == Side::Sell) {
        if (account.position(request.instrument_id).sellable() < request.qty)
            return RejectReason::InsufficientPosition;
    } else {
        return RejectReason::InvalidOrder;
    }
    return RejectReason::None;
}
}  // namespace trading
