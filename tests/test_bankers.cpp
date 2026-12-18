// Dependency-free tests. Build and run with `make test`.

#include <iostream>
#include <stdexcept>

#include "bankers.hpp"
#include "scenarios.hpp"

using banker::BankersAlgorithm;
using banker::RequestStatus;
using banker::Scenario;
using banker::Vector;

namespace {

int failures = 0;

#define CHECK(condition)                                                           \
    do {                                                                           \
        if (!(condition)) {                                                        \
            ++failures;                                                            \
            std::cerr << "FAILED " << __FILE__ << ":" << __LINE__ << "  " #condition \
                      << "\n";                                                     \
        }                                                                          \
    } while (0)

// Replays a claimed safe sequence against the system to prove it is valid.
bool sequenceIsValid(const BankersAlgorithm& system, const std::vector<std::size_t>& sequence) {
    Vector work = system.available();
    if (sequence.size() != system.processCount()) {
        return false;
    }
    std::vector<bool> seen(system.processCount(), false);
    for (std::size_t p : sequence) {
        if (p >= system.processCount() || seen[p]) {
            return false;
        }
        seen[p] = true;
        for (std::size_t j = 0; j < system.resourceCount(); ++j) {
            if (system.need()[p][j] > work[j]) {
                return false;
            }
        }
        for (std::size_t j = 0; j < system.resourceCount(); ++j) {
            work[j] += system.allocation()[p][j];
        }
    }
    return true;
}

void testScenarioSafety() {
    for (Scenario s : {Scenario::Relaxed, Scenario::Tight}) {
        const BankersAlgorithm system = banker::makeScenario(s);
        const banker::SafetyResult result = system.checkSafety();
        CHECK(result.safe);
        CHECK(sequenceIsValid(system, result.sequence));
    }

    const BankersAlgorithm unsafe = banker::makeScenario(Scenario::Unsafe);
    const banker::SafetyResult result = unsafe.checkSafety();
    CHECK(!result.safe);
    CHECK(result.sequence.empty());
}

void testNeedMatrix() {
    const BankersAlgorithm system = banker::makeScenario(Scenario::Tight);
    for (std::size_t i = 0; i < system.processCount(); ++i) {
        for (std::size_t j = 0; j < system.resourceCount(); ++j) {
            CHECK(system.need()[i][j] == system.maxDemand()[i][j] - system.allocation()[i][j]);
        }
    }
}

void testGrantedRequestUpdatesState() {
    BankersAlgorithm system = banker::makeScenario(Scenario::Tight);
    CHECK(system.requestResources(0, {1, 0, 1}) == RequestStatus::Granted);
    CHECK((system.available() == Vector{1, 1, 0}));
    CHECK((system.allocation()[0] == Vector{3, 1, 2}));
    CHECK((system.need()[0] == Vector{0, 1, 0}));
    CHECK(system.checkSafety().safe);
}

void testUnsafeRequestIsRolledBack() {
    BankersAlgorithm system = banker::makeScenario(Scenario::Tight);
    const Vector availableBefore = system.available();
    const banker::Matrix allocationBefore = system.allocation();
    const banker::Matrix needBefore = system.need();

    CHECK(system.requestResources(3, {0, 1, 1}) == RequestStatus::UnsafeState);
    CHECK(system.available() == availableBefore);
    CHECK(system.allocation() == allocationBefore);
    CHECK(system.need() == needBefore);
}

void testRequestValidation() {
    BankersAlgorithm system = banker::makeScenario(Scenario::Tight);
    CHECK(system.requestResources(3, {0, 2, 1}) == RequestStatus::ExceedsAvailable);
    CHECK(system.requestResources(0, {2, 0, 0}) == RequestStatus::ExceedsNeed);
    CHECK(system.requestResources(0, {-1, 0, 0}) == RequestStatus::InvalidRequest);
    CHECK(system.requestResources(0, {1, 0}) == RequestStatus::InvalidRequest);
    CHECK(system.requestResources(9, {0, 0, 0}) == RequestStatus::InvalidRequest);
}

void testNegativeRequestCannotInflateAvailable() {
    BankersAlgorithm system = banker::makeScenario(Scenario::Tight);
    const Vector before = system.available();
    system.requestResources(0, {-5, 0, 0});
    CHECK(system.available() == before);
}

void testZeroRequestIsGranted() {
    BankersAlgorithm system = banker::makeScenario(Scenario::Relaxed);
    CHECK(system.requestResources(1, {0, 0, 0}) == RequestStatus::Granted);
}

void testConstructorRejectsBadInput() {
    const std::vector<std::string> resources = {"A", "B"};
    const std::vector<std::string> processes = {"p"};

    bool threw = false;
    try {  // allocation larger than max
        BankersAlgorithm bad(resources, processes, {1, 1}, {{1, 1}}, {{2, 0}});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);

    threw = false;
    try {  // wrong row width
        BankersAlgorithm bad(resources, processes, {1, 1}, {{1}}, {{0, 0}});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);

    threw = false;
    try {  // negative available
        BankersAlgorithm bad(resources, processes, {-1, 1}, {{1, 1}}, {{0, 0}});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

}  // namespace

int main() {
    testScenarioSafety();
    testNeedMatrix();
    testGrantedRequestUpdatesState();
    testUnsafeRequestIsRolledBack();
    testRequestValidation();
    testNegativeRequestCannotInflateAvailable();
    testZeroRequestIsGranted();
    testConstructorRejectsBadInput();

    if (failures == 0) {
        std::cout << "All tests passed.\n";
        return 0;
    }
    std::cerr << failures << " check(s) failed.\n";
    return 1;
}
