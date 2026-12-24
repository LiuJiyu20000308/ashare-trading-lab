#include "trading/io/csv.hpp"
#include <algorithm>
#include <charconv>
#include <limits>
#include <stdexcept>
#include <utility>

namespace trading {
namespace {
template<class T>
T positive(std::string_view text) {
    T value{};
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end || value <= 0)
        throw std::invalid_argument("需要正整数");
    return value;
}

Event parse(std::string_view line) {
    std::array<std::string_view, 7> f;
    for (std::size_t i = 0; i < f.size(); ++i) {
        const auto pos = line.find(',');
        if ((pos == line.npos) != (i == f.size() - 1))
            throw std::invalid_argument("需要 7 列");
        f[i] = line.substr(0, pos);
        if (pos != line.npos) line.remove_prefix(pos + 1);
    }
    const auto it = std::find(names.begin(), names.end(), f[1]);
    if (it == names.end()) throw std::invalid_argument("未知事件");
    if (f[2].empty()) throw std::invalid_argument("缺少订单编号");
    if (f[3] != "Buy" && f[3] != "Sell") throw std::invalid_argument("方向应为 Buy 或 Sell");
    Event event{positive<int>(f[0]), static_cast<Kind>(it - names.begin()),
                std::string(f[2]), f[3] == "Buy" ? Side::Buy : Side::Sell};
    const bool priced = event.kind == Kind::Submit || event.kind == Kind::Fill;
    const bool sized = priced || event.kind == Kind::CancelConfirmed;
    if (sized != !f[4].empty() || priced != !f[5].empty() ||
        (event.kind == Kind::Fill) != !f[6].empty())
        throw std::invalid_argument("数量、价格或成交编号与事件类型不符");
    if (sized) event.qty = positive<Quantity>(f[4]);
    if (priced) {
        event.price_fen = positive<Money>(f[5]);
        if (event.price_fen > std::numeric_limits<Money>::max() / event.qty)
            throw std::invalid_argument("金额超出 64 位整数范围");
    }
    event.trade_id = f[6];
    return event;
}
}  // namespace

std::vector<Event> read_events(std::istream& input) {
    std::string line;
    std::vector<Event> events;
    int row = 0;
    while (std::getline(input, line)) {
        ++row;
        if (line.ends_with('\r')) line.pop_back();
        if (row == 1) {
            if (line != "seq,event,order_id,side,qty,price_fen,trade_id")
                throw std::invalid_argument("CSV 表头不匹配");
            continue;
        }
        try {
            auto event = parse(line);
            if (!events.empty() && event.seq <= events.back().seq)
                throw std::invalid_argument("seq 必须严格递增");
            events.push_back(std::move(event));
        } catch (const std::invalid_argument& e) {
            throw std::invalid_argument("CSV 第 " + std::to_string(row) + " 行：" + e.what());
        }
    }
    if (input.bad() || !input.eof()) throw std::runtime_error("CSV 读取失败");
    if (events.empty()) throw std::invalid_argument("CSV 没有事件");
    return events;
}
}  // namespace trading
