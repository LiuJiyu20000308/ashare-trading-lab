#include "trading/io/csv.hpp"
#include "trading/oms/order_manager.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace trading;
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    std::ifstream input(argv[1]);
    auto events = read_events(input);
    if (events.size() != 11 || events[0].qty != 300 || events[0].price_fen != 1000 ||
        events[4].trade_id != "T2" || events[5].trade_id != "T2" ||
        events[7].side != Side::Buy || events[8].kind != Kind::Fill ||
        events.back().order_id != "S2") return 1;
    if (OrderManager{}.account() != Account{500, 500, 0, 100000, 0}) return 1;

    const std::string header = "seq,event,order_id,side,qty,price_fen,trade_id\r\n";
    std::istringstream valid(header + "1,CancelRejected,S1,Sell,,,\r\n");
    if (read_events(valid).at(0).kind != Kind::CancelRejected) return 1;
    for (const auto* bad : {"", "1,Unknown,A,Buy,,,", "1,Ack,A,Sell,,", "1,Ack,A,Sell,,,,",
                            "1,Submit,A,Buy,-1,100,", "1,Fill,A,Buy,1,2,",
                            "1,Submit,A,Buy,2,9223372036854775807,",
                            "1,Ack,A,Buy,,,\n1,Ack,A,Buy,,,"}) {
        std::istringstream stream(header + bad);
        try { read_events(stream); }
        catch (const std::invalid_argument&) { continue; }
        std::cerr << "错误输入未被拦截：" << bad << '\n';
        return 1;
    }
}
