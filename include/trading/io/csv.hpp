#pragma once
#include "trading/event.hpp"
#include "trading/instrument.hpp"
#include <istream>
#include <vector>

namespace trading {
std::vector<Event> read_events(std::istream& input, const InstrumentCatalog& catalog);
}  // namespace trading
