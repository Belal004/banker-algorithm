#include "scenarios.hpp"

#include <stdexcept>
#include <utility>

namespace banker {

namespace {

const std::vector<std::string> kResources = {"Tables", "Chargers", "Projectors"};

const std::vector<std::string> kProcesses = {
    "PowerPoint Presentation Group",
    "Laptop Study Group",
    "Lab Report Group",
    "Recorded Lectures Group",
};

}  // namespace

BankersAlgorithm makeScenario(Scenario scenario) {
    switch (scenario) {
        case Scenario::Relaxed:
            return BankersAlgorithm(kResources, kProcesses,
                                    /*available=*/{6, 4, 2},
                                    /*max=*/{{3, 1, 2}, {2, 3, 0}, {2, 1, 1}, {1, 2, 1}},
                                    /*allocation=*/{{1, 0, 1}, {1, 1, 0}, {1, 0, 0}, {0, 1, 0}});

        case Scenario::Tight:
            return BankersAlgorithm(kResources, kProcesses,
                                    /*available=*/{2, 1, 1},
                                    /*max=*/{{3, 2, 2}, {2, 3, 1}, {2, 2, 1}, {1, 2, 1}},
                                    /*allocation=*/{{2, 1, 1}, {1, 2, 0}, {1, 1, 0}, {1, 0, 0}});

        case Scenario::Unsafe:
            // Every process still needs at least 2 Chargers but only 1 is free,
            // so nobody can be guaranteed to finish (a potential deadlock).
            return BankersAlgorithm(kResources, kProcesses,
                                    /*available=*/{1, 1, 0},
                                    /*max=*/{{4, 3, 2}, {3, 4, 1}, {3, 3, 2}, {2, 2, 1}},
                                    /*allocation=*/{{2, 1, 1}, {1, 2, 0}, {1, 1, 0}, {1, 0, 0}});
    }
    throw std::invalid_argument("unknown scenario");
}

std::string scenarioName(Scenario scenario) {
    switch (scenario) {
        case Scenario::Relaxed: return "relaxed";
        case Scenario::Tight:   return "tight";
        case Scenario::Unsafe:  return "unsafe";
    }
    return "unknown";
}

}  // namespace banker
