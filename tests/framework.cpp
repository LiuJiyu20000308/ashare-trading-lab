#include "examples/session.hpp"
#include "trading/io/csv.hpp"
#include "trading/oms/order_manager.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace trading;
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const auto catalog = sample::catalog();
    std::ifstream input(argv[1]);
    auto events = read_events(input, catalog);
    if (events.size() != 11 || events[0].qty != 300 || events[0].price_fen != 1000 ||
        events[4].trade_id != "T2" || events[5].trade_id != "T2" ||
        events[7].side != Side::Buy || events[8].kind != Kind::Fill ||
        events.back().order_id != "S2") return 1;
    for (const auto& e : events) if (e.instrument_id != sample::sh) return 1;
    const std::string header = "seq,event,order_id,symbol,side,qty,price_fen,trade_id\r\n";
    std::istringstream valid(header + "1,CancelRejected,S1,000001.SZ,Sell,,,\r\n");
    const auto e = read_events(valid, catalog).at(0);
    if (e.kind != Kind::CancelRejected || e.instrument_id != sample::sz) return 1;
    for (const auto* bad : {"", "1,Unknown,A,600000.SH,Buy,,,", "1,Ack,A,600000.SH,Sell,,",
                            "1,Ack,A,600000.SH,Sell,,,,", "1,Submit,A,600000.SH,Buy,-1,100,",
                            "1,Fill,A,600000.SH,Buy,1,2,", "1,Submit,A,000001.SH,Buy,100,10,",
                            "1,Submit,A,600000.SH,Buy,2,9223372036854775807,",
                            "1,Ack,A,600000.SH,Buy,,,\n1,Ack,A,600000.SH,Buy,,,"}) {
        std::istringstream stream(header + bad);
        try { read_events(stream, catalog); }
        catch (const std::invalid_argument&) { continue; }
        std::cerr << "错误输入未被拦截：" << bad << '\n';
        return 1;
    }
}
