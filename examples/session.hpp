#pragma once
#include "trading/account.hpp"
#include "trading/instrument.hpp"

// 仅在程序入口和测试中使用。真实初始化应来自证券主数据、资金与持仓查询。
namespace sample {
inline constexpr trading::InstrumentId sh = 101;
inline constexpr trading::InstrumentId sz = 202;

inline trading::InstrumentCatalog catalog() {
    using trading::Exchange;
    return trading::InstrumentCatalog{
        {sh, "600000.SH", Exchange::SSE, 1, 100},
        {sz, "000001.SZ", Exchange::SZSE, 1, 100},
    };
}

inline trading::Account opening() {
    trading::Account a;
    a.cash = 100000;
    a.positions.emplace(sh, trading::Position{.yesterday = 500});
    a.positions.emplace(sz, trading::Position{.yesterday = 200});
    return a;
}
}  // namespace sample
