#include "examples/session.hpp"
#include "trading/oms/order_manager.hpp"
#include "trading/risk/pre_trade.hpp"
#include <stdexcept>

using namespace trading;
using sample::sh;
using sample::sz;

void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

template<class F> void must_reject(F operation) {
    try { operation(); }
    catch (const std::invalid_argument&) { return; }
    throw std::runtime_error("错误的引用未被拦截");
}

int main() {
    const auto catalog = sample::catalog();
    auto a = sample::opening();
    require(a.position(sh).sellable() == 500 && a.position(sz).sellable() == 200, "期初持仓");
    require(a.cash == 100000 && a.available_cash() == 100000, "期初资金");
    require(a.position(99) == Position{} && a.positions.size() == 2, "只读访问不创建持仓");
    const Position intraday{500, 100, 200, 50};
    require(intraday.total() == 400 && intraday.sellable() == 250, "今买不可卖");
    must_reject([&] { InstrumentCatalog bad{catalog.at(sh), catalog.at(sh)}; });
    must_reject([&] { InstrumentCatalog bad{catalog.at(sh), {sz, "600000.SH", Exchange::SSE, 1, 100}}; });
    must_reject([&] { OrderManager bad(catalog, Account{0, 0, {{999, {}}}}); });

    OrderManager m(catalog, a);
    const auto& account = m.account();
    require(m.submit({"SA", sh, Side::Sell, 300, 1000}) == Status::Pending, "第一张卖单");
    require(m.order("SA").request.instrument_id == sh, "订单与证券绑定");
    require(account.position(sh).sellable() == 200 && account.position(sz) == a.position(sz), "沪股冻结隔离");
    require(m.submit({"SB", sz, Side::Sell, 200, 1200}) == Status::Pending, "第二张卖单");
    require(account.position(sh).frozen_sell == 300 && account.position(sz).frozen_sell == 200, "分别冻结");
    const Account frozen = account;
    require(m.submit({"SC", sz, Side::Sell, 100, 1200}) == Status::Rejected, "不能跨证券挪用");
    require(m.submit({"SD", sh, Side::Sell, 300, 1000}) == Status::Rejected, "同一证券不能超卖");
    must_reject([&] { m.submit({"SA", sz, Side::Buy, 100, 500}); });
    must_reject([&] { m.submit({"U", 999, Side::Buy, 100, 500}); });
    must_reject([&] { m.apply({1, Kind::Ack, "SA", sz, Side::Sell}); });
    must_reject([&] { m.apply({2, Kind::Fill, "SA", sh, Side::Buy, 100, 1000, "T"}); });
    must_reject([&] { m.apply({3, Kind::Ack, "unknown", sh, Side::Sell}); });
    require(account == frozen && m.order("SA").status == Status::Pending, "错误事件不能改账");

    require(m.submit({"BA", sh, Side::Buy, 100, 800}) == Status::Pending, "沪股买入");
    require(m.submit({"BB", sz, Side::Buy, 100, 500}) == Status::Rejected, "可用资金必须共享");
    require(account.available_cash() == 20000, "拒单不能留下冻结");
    require(m.submit({"BC", sz, Side::Buy, 100, 200}) == Status::Pending, "允许用完剩余现金");
    require(account.frozen_cash == 100000 && account.available_cash() == 0, "账户总冻结");
    require(account.positions == frozen.positions, "买单未成交不能增仓");

    OrderManager flat(catalog, Account{100000, 0, {}});
    require(flat.submit({"A", sz, Side::Sell, 100, 500}) == Status::Rejected, "无仓不可卖");
    require(flat.submit({"B", sh, Side::Buy, 100, 500}) == Status::Pending, "无仓可以买");
    require(flat.account().positions.empty(), "未成交不应凭空建仓");
    require(check_order(a, catalog.at(sh), {"C", sh, Side::Buy, 100, std::numeric_limits<Money>::max()})
            == RejectReason::InvalidOrder, "非法金额不应溢出");
}
