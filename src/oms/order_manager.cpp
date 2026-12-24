#include "trading/oms/order_manager.hpp"
#include <stdexcept>

namespace trading {
Status OrderManager::apply(const Event& event) {
    // 从 ./lab check 1 开始。实现每个分支后返回订单状态。
    switch (event.kind) {
    case Kind::Submit:
        // TODO 1: 先判断是否足额，再预留现金或可卖股数，保存订单。
        break;
    case Kind::Ack:
        // TODO 2: 晚到的确认不能让已成交订单倒退。
        break;
    case Kind::Fill:
        // TODO 3: 区分新成交与重发，按本次成交量更新账本和订单。
        break;
    case Kind::CancelRequest:
        // TODO 4: 记录撤单意图。此时剩余数量仍可能成交。
        break;
    case Kind::CancelConfirmed:
    case Kind::CancelRejected:
        // TODO 5: 撤成和撤单失败分别会影响哪部分冻结量？
        break;
    }
    throw std::logic_error("待实现 " + std::string(names.at(static_cast<std::size_t>(event.kind)))
                           + "，请编辑 src/oms/order_manager.cpp");
}
}  // namespace trading
