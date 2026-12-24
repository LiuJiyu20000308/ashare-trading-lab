#include "examples/session.hpp"
#include "trading/io/csv.hpp"
#include "trading/oms/order_manager.hpp"
#include <fstream>
#include <iostream>
#include <set>

int main(int argc, char** argv) {
    const bool preview = argc == 3 && std::string_view(argv[1]) == "--preview";
    if (!preview && argc != 2) {
        std::cerr << "usage: replay [--preview] file.csv\n";
        return 2;
    }
    std::ifstream file(argv[argc - 1]);
    if (!file) { std::cerr << "无法打开 " << argv[argc - 1] << '\n'; return 2; }
    try {
        const auto catalog = sample::catalog();
        trading::OrderManager manager(catalog, sample::opening());
        const auto events = trading::read_events(file, catalog);
        std::set<trading::InstrumentId> ids;
        for (const auto& [id, pos] : manager.account().positions) ids.insert(id);
        for (const auto& e : events) ids.insert(e.instrument_id);
        const auto show = [&] {
            std::cout << manager.account() << '\n';
            for (auto id : ids)
                std::cout << "  " << catalog.at(id).symbol << " " << manager.account().position(id) << '\n';
        };
        std::cout << (preview ? "预览模式（不改账）" : "回放模式") << " | 初始 ";
        show();
        std::cout << "seq event order_id symbol side qty price_fen trade_id\n";
        for (const auto& e : events) {
            std::cout << e.seq << ' ' << trading::names.at(static_cast<std::size_t>(e.kind))
                      << ' ' << e.order_id << ' ' << catalog.at(e.instrument_id).symbol
                      << (e.side == trading::Side::Buy ? " Buy " : " Sell ")
                      << e.qty << ' ' << e.price_fen << ' ' << (e.trade_id.empty() ? "-" : e.trade_id);
            if (!preview) {
                std::cout << " | " << std::flush;
                const auto status = manager.apply(e);
                std::cout << trading::status_names.at(static_cast<std::size_t>(status))
                          << " | " << manager.account().position(e.instrument_id)
                          << " | " << manager.account();
            }
            std::cout << '\n';
        }
        if (!preview) { std::cout << "结束 "; show(); }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
