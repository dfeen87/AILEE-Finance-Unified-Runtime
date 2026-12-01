// Synthetic standalone native consensus oracle for differential tests.
#include "ailee_finance_governor.hpp"
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>

#if __has_include(<Python.h>)
#error Differential tests must exercise the independent native backend
#endif

int main() {
    ailee::AileeFinanceGovernor governor;
    std::size_t count;
    std::cout << std::setprecision(std::numeric_limits<double>::max_digits10);
    while (std::cin >> count) {
        if (count > 64) return 2;
        ailee::RawSellSignals signals;
        signals.position_size = 1000.0;
        signals.trust_score = 0.95;
        for (std::size_t i = 0; i < count; ++i) {
            std::string p, c;
            if (!(std::cin >> p >> c)) return 2;
            char* end = nullptr;
            const double price = std::strtod(p.c_str(), &end);
            if (end != p.c_str() + p.size()) return 2;
            const double confidence = std::strtod(c.c_str(), &end);
            if (end != c.c_str() + c.size()) return 2;
            signals.feeds.push_back({std::to_string(i), price, confidence});
        }
        const auto result = governor.evaluateSell(signals);
        std::cout << result.consensus_score << ' ' << result.allowed_sell_amount
                  << ' ' << result.level << '\n';
    }
    return std::cin.eof() ? 0 : 2;
}
