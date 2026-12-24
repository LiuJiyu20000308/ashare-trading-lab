#include "examples/session.hpp"
#include "trading/io/csv.hpp"
#include "trading/oms/order_manager.hpp"
#include <charconv>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace trading;
using enum Status;
struct Snapshot {
    Quantity total, sellable, frozen_sell;
    Money cash, frozen_cash;
    bool operator==(const Snapshot&) const = default;
};
std::ostream& operator<<(std::ostream& os, const Snapshot& s) {
    return os << "持仓=" << s.total << " 可卖=" << s.sellable << " 冻结股=" << s.frozen_sell
              << " 现金(分)=" << s.cash << " 冻结(分)=" << s.frozen_cash;
}
struct Expected { Status status; Snapshot account; };

// 持仓、可卖、卖出冻结、现金余额、买入冻结
constexpr Expected steps[] = {
    {Pending,       {500, 200, 300, 100000, 0}},
    {Accepted,      {500, 200, 300, 100000, 0}},
    {Partial,       {400, 200, 200, 200000, 0}},
    {CancelPending, {400, 200, 200, 200000, 0}},
    {CancelPending, {300, 200, 100, 300000, 0}},
    {CancelPending, {300, 200, 100, 300000, 0}},
    {Canceled,      {300, 300,   0, 300000, 0}},
    {Pending,       {300, 300,   0, 300000, 99000}},
    {Filled,        {400, 300,   0, 201000, 0}},
    {Filled,        {400, 300,   0, 201000, 0}},
    {Rejected,      {400, 300,   0, 201000, 0}},
};

void check(OrderManager& manager, const Event& e, const Expected& expected) {
    std::cout << "seq=" << e.seq << " " << e.order_id << " "
              << names.at(static_cast<std::size_t>(e.kind)) << "  " << std::flush;
    const auto actual = manager.apply(e);
    const auto& account = manager.account();
    const auto p = account.position(sample::sh);
    const Snapshot snapshot{p.total(), p.sellable(), p.frozen_sell, account.cash, account.frozen_cash};
    if (account.position(sample::sz) != sample::opening().position(sample::sz))
        throw std::runtime_error("另一只证券的持仓不应变化");
    if (actual != Rejected && manager.order(e.order_id).status != actual)
        throw std::runtime_error("返回状态和订单表不一致");
    if (actual != expected.status || snapshot != expected.account) {
        std::cerr << "\n预期 " << status_names.at(static_cast<std::size_t>(expected.status))
                  << " " << expected.account << "\n实际 "
                  << status_names.at(static_cast<std::size_t>(actual)) << " " << snapshot << '\n';
        throw std::runtime_error("请检查上面的第一处差异");
    }
    std::cout << "通过\n";
}

void additional_cases(const std::vector<Event>& events) {
    OrderManager cancel(sample::catalog(), sample::opening());
    for (std::size_t i = 0; i < 5; ++i) check(cancel, events[i], steps[i]);
    Event repeat = events[5];
    for (int seq = 6; seq < 16; ++seq) {
        repeat.seq = seq;
        check(cancel, repeat, steps[5]);
    }
    check(cancel, {16, Kind::CancelRejected, "S1", sample::sh, Side::Sell}, {Partial, steps[5].account});
    check(cancel, {17, Kind::Fill, "S1", sample::sh, Side::Sell, 100, 1000, "T4"},
          {Filled, {200, 200, 0, 400000, 0}});

    OrderManager buy(sample::catalog(), sample::opening());
    check(buy, {1, Kind::Submit, "X", sample::sh, Side::Buy, 200, 500}, {Pending, {500,500,0,100000,100000}});
    check(buy, {2, Kind::Submit, "Y", sample::sh, Side::Buy, 100, 500}, {Rejected, {500,500,0,100000,100000}});
    check(buy, {3, Kind::Fill, "X", sample::sh, Side::Buy, 100, 490, "X1"}, {Partial, {600,500,0,51000,50000}});
    check(buy, {4, Kind::CancelRequest, "X", sample::sh, Side::Buy}, {CancelPending, {600,500,0,51000,50000}});
    check(buy, {5, Kind::CancelConfirmed, "X", sample::sh, Side::Buy, 100}, {Canceled, {600,500,0,51000,0}});
}

// 两张订单复用同一成交编号。卖出回报与买入回报交错到达。
void interleaved_cases() {
    OrderManager m(sample::catalog(), sample::opening());
    auto expect = [&](const Event& event, Status status) {
        if (m.apply(event) != status) throw std::runtime_error("跨证券订单状态错误：" + event.order_id);
    };
    expect({1, Kind::Submit, "A", sample::sh, Side::Sell, 200, 1000}, Pending);
    expect({2, Kind::Submit, "B", sample::sz, Side::Buy, 100, 800}, Pending);
    expect({3, Kind::Fill, "B", sample::sz, Side::Buy, 100, 790, "T1"}, Filled);
    expect({4, Kind::Fill, "A", sample::sh, Side::Sell, 100, 1000, "T1"}, Partial);
    expect({5, Kind::CancelRequest, "A", sample::sh, Side::Sell}, CancelPending);
    expect({6, Kind::CancelConfirmed, "A", sample::sh, Side::Sell, 100}, Canceled);
    const auto& a = m.account();
    if (a.position(sample::sh) != Position{500,0,100,0} ||
        a.position(sample::sz) != Position{200,100,0,0} ||
        a.cash != 121000 || a.frozen_cash != 0)
        throw std::runtime_error("跨证券成交或撤单记账错误");
    std::cout << "交错成交和撤单通过\n";
}

int main(int argc, char** argv) {
    constexpr auto total = std::size(steps);
    std::size_t limit = total;
    if (argc < 2 || argc > 3) return 2;
    if (argc == 3) {
        std::string_view arg(argv[2]);
        auto end = arg.data() + arg.size();
        auto result = std::from_chars(arg.data(), end, limit);
        if (result.ec != std::errc{} || result.ptr != end || limit == 0 || limit > total) {
            std::cerr << "用法：./lab check [1-11]\n";
            return 2;
        }
    }
    try {
        std::ifstream file(argv[1]);
        const auto events = read_events(file, sample::catalog());
        if (events.size() != total) throw std::runtime_error("请保留原始 11 条验收事件");
        OrderManager manager(sample::catalog(), sample::opening());
        for (std::size_t i = 0; i < limit; ++i) check(manager, events[i], steps[i]);
        if (argc == 2) { additional_cases(events); interleaved_cases(); }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
