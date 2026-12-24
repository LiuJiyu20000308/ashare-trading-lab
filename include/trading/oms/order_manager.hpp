#pragma once
#include "trading/account.hpp"
#include "trading/event.hpp"
#include "trading/instrument.hpp"
#include "trading/order.hpp"
#include <unordered_set>

namespace trading {
class OrderManager {
public:
    OrderManager(InstrumentCatalog catalog, Account opening);
    Status submit(const OrderRequest& request);
    Status apply(const Event& event);
    const Account& account() const noexcept { return account_; }
    const Order& order(const OrderId& id) const { return orders_.at(id); }

private:
    InstrumentCatalog catalog_;
    Account account_;
    std::unordered_map<OrderId, Order> orders_;
    // 本练习成交编号在每张订单内唯一。不同订单允许出现同一成交编号。
    std::unordered_map<OrderId, std::unordered_set<TradeId>> seen_trades_;
};
}  // namespace trading
