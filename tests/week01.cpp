#include "trading/io/csv.hpp"
#include "trading/oms/order_manager.hpp"
#include <charconv>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace trading;
using enum Status;
struct Expected { Status status; Account account; };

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
    if (actual != expected.status || manager.account() != expected.account) {
        std::cerr << "\n预期 " << status_names.at(static_cast<std::size_t>(expected.status))
                  << " " << expected.account << "\n实际 "
                  << status_names.at(static_cast<std::size_t>(actual)) << " " << manager.account() << '\n';
        throw std::runtime_error("请检查上面的第一处差异");
    }
    std::cout << "通过\n";
}

void additional_cases(const std::vector<Event>& events) {
    OrderManager cancel;
    for (std::size_t i = 0; i < 5; ++i) check(cancel, events[i], steps[i]);
    Event repeat = events[5];
    for (int seq = 6; seq < 16; ++seq) {
        repeat.seq = seq;
        check(cancel, repeat, steps[5]);
    }
    check(cancel, {16, Kind::CancelRejected, "S1", Side::Sell}, {Partial, steps[5].account});
    check(cancel, {17, Kind::Fill, "S1", Side::Sell, 100, 1000, "T4"},
          {Filled, {200, 200, 0, 400000, 0}});

    OrderManager buy;
    check(buy, {1, Kind::Submit, "X", Side::Buy, 200, 500}, {Pending, {500,500,0,100000,100000}});
    check(buy, {2, Kind::Submit, "Y", Side::Buy, 100, 500}, {Rejected, {500,500,0,100000,100000}});
    check(buy, {3, Kind::Fill, "X", Side::Buy, 100, 490, "X1"}, {Partial, {600,500,0,51000,50000}});
    check(buy, {4, Kind::CancelRequest, "X", Side::Buy}, {CancelPending, {600,500,0,51000,50000}});
    check(buy, {5, Kind::CancelConfirmed, "X", Side::Buy, 100}, {Canceled, {600,500,0,51000,0}});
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
        const auto events = read_events(file);
        if (events.size() != total) throw std::runtime_error("请保留原始 11 条验收事件");
        OrderManager manager;
        for (std::size_t i = 0; i < limit; ++i) check(manager, events[i], steps[i]);
        if (argc == 2) additional_cases(events);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
