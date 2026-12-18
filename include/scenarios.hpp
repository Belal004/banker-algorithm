// Ready-made study-room scenarios used by the CLI, the demo, and the tests.
//
// Resources: Tables, Chargers, Projectors
// Processes: four study groups competing for them

#ifndef SCENARIOS_HPP
#define SCENARIOS_HPP

#include <string>

#include "bankers.hpp"

namespace banker {

enum class Scenario {
    Relaxed,  // safe, plenty of free resources
    Tight,    // safe, but only just: some requests must be refused
    Unsafe    // no process can be guaranteed to finish
};

BankersAlgorithm makeScenario(Scenario scenario);
std::string scenarioName(Scenario scenario);

}  // namespace banker

#endif  // SCENARIOS_HPP
