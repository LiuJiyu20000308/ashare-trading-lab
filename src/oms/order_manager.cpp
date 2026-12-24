#include "trading/oms/order_manager.hpp"
#include "trading/risk/pre_trade.hpp"
#include <stdexcept>
#include <utility>

namespace trading {
OrderManager::OrderManager(InstrumentCatalog catalog, Account opening)
    : catalog_(std::move(catalog)), account_(std::move(opening)) {
    // 第一周从无挂单的期初状态启动。带有未决订单的恢复留到第 9 周。
    if (account_.cash < 0 || account_.frozen_cash != 0)
        throw std::invalid_argument("期初资金异常或存在未核对冻结");
    for (const auto& [id, pos] : account_.positions) {
        catalog_.at(id);
        if (pos.yesterday < 0 || pos.today_buy != 0 || pos.today_sell != 0 || pos.frozen_sell != 0)
            throw std::invalid_argument("需要无挂单的日初持仓");
    }
}

Status OrderManager::submit(const OrderRequest& request) {
    const auto& instrument = catalog_.at(request.instrument_id);
    if (orders_.contains(request.order_id))
        throw std::invalid_argument("本地订单号重复：" + request.order_id);
    if (check_order(account_, instrument, request) != RejectReason::None)
        return Status::Rejected;

    // 只有通过检查的委托才进入订单表。外部发送不属于本地状态更新。
    orders_.emplace(request.order_id, Order{request});
    if (request.side == Side::Buy) {
        account_.frozen_cash += request.qty * request.limit_fen;
    } else {
        account_.positions.at(request.instrument_id).frozen_sell += request.qty;
    }
    return Status::Pending;
}

Status OrderManager::apply(const Event& event) {
    if (event.kind == Kind::Submit)
        return submit({event.order_id, event.instrument_id, event.side, event.qty, event.price_fen});

    // 先定位原单再核对回报。证券或方向矛盾时停止回放，不能改错账。
    auto it = orders_.find(event.order_id);
    if (it == orders_.end()) throw std::invalid_argument("未知订单：" + event.order_id);
    Order& order = it->second;
    const auto& request = order.request;
    if (event.instrument_id != request.instrument_id || event.side != request.side)
        throw std::invalid_argument("回报与原单的证券或方向不一致：" + event.order_id);

    switch (event.kind) {
    case Kind::Ack:
        // TODO 1: 从 ./lab check 2 开始。只允许 Pending 前进至 Accepted。
        break;
    case Kind::Fill:
        // TODO 2: 使用 seen_trades_[event.order_id] 去重，检查成交量与金额。
        // 按 request.instrument_id 找持仓。首次买成可按需建仓，卖出不可凭空建仓。
        break;
    case Kind::CancelRequest:
        // TODO 3: 记录撤单意图，未成交部分仍然冻结。
        break;
    case Kind::CancelConfirmed:
    case Kind::CancelRejected:
        // TODO 4: 确认撤成才释放余量。撤单失败时原订单仍可能成交。
        break;
    case Kind::Submit:
        throw std::logic_error("Submit 已在入口处理");
    }
    throw std::logic_error("待实现 " + std::string(names.at(static_cast<std::size_t>(event.kind)))
                           + "，请编辑 src/oms/order_manager.cpp");
}
}  // namespace trading
