// Study Room Resource Manager: an interactive Banker's Algorithm simulator.
//
// Four study groups compete for three shared resources (tables, chargers,
// projectors). The program decides whether each request can be granted
// without risking deadlock.

#include <cctype>
#include <cstring>
#include <iostream>
#include <string>

#include "bankers.hpp"
#include "scenarios.hpp"

using banker::BankersAlgorithm;
using banker::RequestStatus;
using banker::Scenario;
using banker::Vector;

namespace {

const std::string kHeavyRule(70, '=');
const std::string kLightRule(40, '-');

// Prompts until the user enters a whole number in [low, high].
// Returns false if the input stream ends (Ctrl+D / Ctrl+Z).
bool promptInt(const std::string& prompt, int low, int high, int& value) {
    std::string line;
    while (true) {
        std::cout << prompt << std::flush;
        if (!std::getline(std::cin, line)) {
            return false;
        }
        try {
            std::size_t used = 0;
            const int parsed = std::stoi(line, &used);
            while (used < line.size() && std::isspace(static_cast<unsigned char>(line[used]))) {
                ++used;
            }
            if (used == line.size() && parsed >= low && parsed <= high) {
                value = parsed;
                return true;
            }
        } catch (const std::exception&) {
            // fall through to the error message
        }
        std::cout << "  Please enter a whole number from " << low << " to " << high << ".\n";
    }
}

void printSafety(const BankersAlgorithm& system) {
    const banker::SafetyResult result = system.checkSafety();
    if (!result.safe) {
        std::cout << "\n[UNSAFE] No safe sequence exists: the free resources cannot\n"
                     "         guarantee that every process can finish.\n";
        return;
    }
    std::cout << "\n[SAFE] Safe sequence: ";
    for (std::size_t i = 0; i < result.sequence.size(); ++i) {
        std::cout << (i ? " -> " : "") << BankersAlgorithm::processLabel(result.sequence[i]);
    }
    std::cout << "\n";
}

void printRequest(const BankersAlgorithm& system, std::size_t process, const Vector& request) {
    std::cout << "\nRequest from " << BankersAlgorithm::processLabel(process) << ": ";
    for (std::size_t j = 0; j < request.size(); ++j) {
        std::cout << (j ? ", " : "") << system.resourceNames()[j] << "=" << request[j];
    }
    std::cout << "\n";
}

void handleRequest(BankersAlgorithm& system, std::size_t process, const Vector& request) {
    printRequest(system, process, request);
    const RequestStatus status = system.requestResources(process, request);
    std::cout << (status == RequestStatus::Granted ? "[GRANTED] " : "[DENIED]  ")
              << banker::toString(status) << "\n";
    if (status == RequestStatus::Granted) {
        printSafety(system);
    }
}

void runDemo() {
    std::cout << kHeavyRule << "\nBanker's Algorithm: demonstration\n" << kHeavyRule << "\n";

    std::cout << "\nPart 1: a safe state\n" << kLightRule << "\n";
    const BankersAlgorithm relaxed = banker::makeScenario(Scenario::Relaxed);
    relaxed.print(std::cout, "Relaxed scenario");
    printSafety(relaxed);

    std::cout << "\n\nPart 2: an unsafe state\n" << kLightRule << "\n";
    const BankersAlgorithm unsafe = banker::makeScenario(Scenario::Unsafe);
    unsafe.print(std::cout, "Unsafe scenario");
    printSafety(unsafe);

    std::cout << "\n\nPart 3: handling resource requests\n" << kLightRule << "\n";
    BankersAlgorithm tight = banker::makeScenario(Scenario::Tight);
    tight.print(std::cout, "Tight scenario (safe, but little slack)");
    printSafety(tight);

    // Each case starts from a fresh copy of the tight scenario.
    struct Case {
        const char* title;
        std::size_t process;
        Vector request;
    };
    const Case cases[] = {
        {"Case 1: granted, the state stays safe", 0, {1, 0, 1}},
        {"Case 2: denied, it would lead to an unsafe state", 3, {0, 1, 1}},
        {"Case 3: denied, more than is available", 3, {0, 2, 1}},
        {"Case 4: denied, more than the process declared it needs", 0, {2, 0, 0}},
    };
    for (const Case& c : cases) {
        std::cout << "\n\n" << c.title << "\n";
        BankersAlgorithm system = banker::makeScenario(Scenario::Tight);
        handleRequest(system, c.process, c.request);
    }

    std::cout << "\n" << kHeavyRule << "\nEnd of demonstration\n" << kHeavyRule << "\n";
}

void requestFromUser(BankersAlgorithm& system) {
    std::cout << "\nSelect the process making the request:\n";
    for (std::size_t i = 0; i < system.processCount(); ++i) {
        std::cout << "  " << i + 1 << ". " << BankersAlgorithm::processLabel(i) << " ("
                  << system.processNames()[i] << ")\n";
    }

    int processNumber = 0;
    if (!promptInt("Process number (1-" + std::to_string(system.processCount()) + "): ", 1,
                   static_cast<int>(system.processCount()), processNumber)) {
        return;
    }

    Vector request;
    for (const std::string& resource : system.resourceNames()) {
        int amount = 0;
        if (!promptInt("  " + resource + " requested: ", 0, 1000, amount)) {
            return;
        }
        request.push_back(amount);
    }
    handleRequest(system, static_cast<std::size_t>(processNumber - 1), request);
}

void interactiveMode(Scenario start) {
    BankersAlgorithm system = banker::makeScenario(start);

    std::cout << kHeavyRule << "\nSTUDY ROOM RESOURCE MANAGER (Banker's Algorithm)\n"
              << kHeavyRule << "\n";

    while (true) {
        std::cout << "\n1. Display current system state\n"
                     "2. Check safety\n"
                     "3. Request resources\n"
                     "4. Load the safe scenario\n"
                     "5. Load the unsafe scenario\n"
                     "6. Run the full demonstration\n"
                     "7. Exit\n"
                  << kLightRule << "\n";

        int choice = 0;
        if (!promptInt("Enter choice (1-7): ", 1, 7, choice)) {
            std::cout << "\n";
            return;
        }

        switch (choice) {
            case 1: system.print(std::cout, "Current system state"); break;
            case 2: printSafety(system); break;
            case 3: requestFromUser(system); break;
            case 4:
                system = banker::makeScenario(Scenario::Relaxed);
                std::cout << "\nLoaded the safe scenario.\n";
                break;
            case 5:
                system = banker::makeScenario(Scenario::Unsafe);
                std::cout << "\nLoaded the unsafe scenario.\n";
                break;
            case 6: runDemo(); break;
            case 7: std::cout << "\nGoodbye.\n"; return;
        }
    }
}

void printUsage(const char* program) {
    std::cout << "Usage: " << program << " [--demo] [--scenario relaxed|tight|unsafe] [--help]\n\n"
                 "  --demo       run the scripted demonstration and exit\n"
                 "  --scenario   starting scenario for interactive mode (default: relaxed)\n"
                 "  --help       show this message\n";
}

bool parseScenario(const char* name, Scenario& out) {
    for (Scenario s : {Scenario::Relaxed, Scenario::Tight, Scenario::Unsafe}) {
        if (banker::scenarioName(s) == name) {
            out = s;
            return true;
        }
    }
    return false;
}

}  // namespace

int main(int argc, char* argv[]) {
    bool demo = false;
    Scenario scenario = Scenario::Relaxed;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--help") == 0) {
            printUsage(argv[0]);
            return 0;
        }
        if (std::strcmp(argv[i], "--demo") == 0) {
            demo = true;
        } else if (std::strcmp(argv[i], "--scenario") == 0 && i + 1 < argc &&
                   parseScenario(argv[i + 1], scenario)) {
            ++i;
        } else {
            printUsage(argv[0]);
            return 2;
        }
    }

    try {
        if (demo) {
            runDemo();
        } else {
            interactiveMode(scenario);
        }
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << "\n";
        return 1;
    }
    return 0;
}
