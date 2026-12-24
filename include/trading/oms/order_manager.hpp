#pragma once
#include "trading/event.hpp"
#include <unordered_map>
#include <unordered_set>
#include <ostream>

namespace trading {
struct Account {
    Quantity position = 500;
    Quantity sellable = 500;
    Quantity frozen_sell = 0;
    Money cash = 100000;  // 余额包含冻结额
    Money frozen_cash = 0;
    bool operator==(const Account&) const = default;
};

inline std::ostream& operator<<(std::ostream& os, const Account& a) {
    return os << "持仓=" << a.position << " 可卖=" << a.sellable
              << " 冻结股=" << a.frozen_sell << " 现金(分)=" << a.cash
              << " 冻结(分)=" << a.frozen_cash;
}

enum class Status { Pending, Accepted, Partial, CancelPending, Canceled, Filled, Rejected };
inline constexpr std::array<std::string_view, 7> status_names{
    "Pending", "Accepted", "Partial", "CancelPending", "Canceled", "Filled", "Rejected"
};
struct Order {
    Side side{};
    Quantity requested{};
    Quantity filled{};
    Money limit_fen{};
    Status status = Status::Pending;
};

class OrderManager {
public:
    explicit OrderManager(Account opening = {}) : account_(opening) {}
    // 返回本次涉及的订单处理后的状态。回放时不要向外发送任何指令。
    Status apply(const Event& event);
    const Account& account() const { return account_; }

private:
    Account account_;
    std::unordered_map<std::string, Order> orders_;
    std::unordered_set<std::string> seen_trades_;  // 仅本练习假设成交编号全局唯一
};
}  // namespace trading
