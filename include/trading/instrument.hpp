#pragma once
#include "trading/types.hpp"
#include <initializer_list>
#include <stdexcept>
#include <unordered_map>

namespace trading {
struct Instrument {
    InstrumentId id;
    std::string symbol;     // 交易所限定的代码，例如 600000.SH
    Exchange exchange;
    Money tick_fen;
    Quantity buy_lot;
};

// 在程序入口构造，之后只读。ID 不依赖 CSV 行号或容器遍历顺序。
class InstrumentCatalog {
public:
    explicit InstrumentCatalog(std::initializer_list<Instrument> instruments) {
        for (const auto& i : instruments) {
            const bool valid_symbol = i.symbol.size() == 9 &&
                i.symbol.find_first_not_of("0123456789") == 6 &&
                ((i.exchange == Exchange::SSE && i.symbol.ends_with(".SH")) ||
                 (i.exchange == Exchange::SZSE && i.symbol.ends_with(".SZ")));
            if (i.id == 0 || !valid_symbol || i.tick_fen <= 0 || i.buy_lot <= 0)
                throw std::invalid_argument("证券定义错误：" + i.symbol);
            if (!by_id_.emplace(i.id, i).second || !by_symbol_.emplace(i.symbol, i.id).second)
                throw std::invalid_argument("证券 ID 或代码重复：" + i.symbol);
        }
    }

    const Instrument& at(InstrumentId id) const {
        auto it = by_id_.find(id);
        if (it == by_id_.end()) throw std::invalid_argument("未登记证券 ID：" + std::to_string(id));
        return it->second;
    }

    InstrumentId resolve(const std::string& symbol) const {
        auto it = by_symbol_.find(symbol);
        if (it == by_symbol_.end()) throw std::invalid_argument("未登记证券：" + symbol);
        return it->second;
    }

private:
    std::unordered_map<InstrumentId, Instrument> by_id_;
    std::unordered_map<std::string, InstrumentId> by_symbol_;
};
}  // namespace trading
