#pragma once
#include "trading/position.hpp"
#include <unordered_map>

namespace trading {
struct Account {
    Money cash = 0;  // 含已冻结资金
    Money frozen_cash = 0;
    std::unordered_map<InstrumentId, Position> positions;

    Money available_cash() const noexcept { return cash - frozen_cash; }

    // 查询空仓返回零值副本。只读查询不会向持仓表插入条目。
    Position position(InstrumentId id) const {
        const auto it = positions.find(id);
        return it == positions.end() ? Position{} : it->second;
    }
    bool operator==(const Account&) const = default;
};

inline std::ostream& operator<<(std::ostream& os, const Account& a) {
    return os << "现金(分)=" << a.cash << " 冻结(分)=" << a.frozen_cash
              << " 可用(分)=" << a.available_cash();
}
}  // namespace trading
