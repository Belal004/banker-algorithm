#include "bankers.hpp"

#include <algorithm>
#include <iomanip>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace banker {

namespace {

// True if a[j] <= b[j] for every j.
bool fits(const Vector& a, const Vector& b) {
    for (std::size_t j = 0; j < a.size(); ++j) {
        if (a[j] > b[j]) {
            return false;
        }
    }
    return true;
}

bool hasNegative(const Vector& v) {
    return std::any_of(v.begin(), v.end(), [](int x) { return x < 0; });
}

void printTable(std::ostream& out,
                const std::string& title,
                const std::vector<std::string>& columns,
                const Matrix& rows) {
    constexpr int kLabelWidth = 9;
    int colWidth = 8;
    for (const std::string& name : columns) {
        colWidth = std::max(colWidth, static_cast<int>(name.size()) + 2);
    }

    out << "\n" << title << "\n";
    out << "  " << std::left << std::setw(kLabelWidth) << "Process" << std::right;
    for (const std::string& name : columns) {
        out << std::setw(colWidth) << name;
    }
    out << "\n";
    for (std::size_t i = 0; i < rows.size(); ++i) {
        out << "  " << std::left << std::setw(kLabelWidth)
            << BankersAlgorithm::processLabel(i) << std::right;
        for (int value : rows[i]) {
            out << std::setw(colWidth) << value;
        }
        out << "\n";
    }
}

}  // namespace

std::string toString(RequestStatus status) {
    switch (status) {
        case RequestStatus::Granted:
            return "Request granted: the system stays in a safe state";
        case RequestStatus::InvalidRequest:
            return "Request denied: invalid request";
        case RequestStatus::ExceedsNeed:
            return "Request denied: more than the process's remaining need";
        case RequestStatus::ExceedsAvailable:
            return "Request denied: resources are not currently available";
        case RequestStatus::UnsafeState:
            return "Request denied: granting it would lead to an unsafe state";
    }
    return "Unknown status";
}

BankersAlgorithm::BankersAlgorithm(std::vector<std::string> resourceNames,
                                   std::vector<std::string> processNames,
                                   Vector available,
                                   Matrix maxDemand,
                                   Matrix allocation)
    : resourceNames_(std::move(resourceNames)),
      processNames_(std::move(processNames)),
      available_(std::move(available)),
      maxDemand_(std::move(maxDemand)),
      allocation_(std::move(allocation)) {
    const std::size_t m = resourceNames_.size();
    const std::size_t n = processNames_.size();

    if (m == 0 || n == 0) {
        throw std::invalid_argument("at least one resource type and one process are required");
    }
    if (available_.size() != m) {
        throw std::invalid_argument("available must have one entry per resource type");
    }
    if (maxDemand_.size() != n || allocation_.size() != n) {
        throw std::invalid_argument("max demand and allocation need one row per process");
    }
    if (hasNegative(available_)) {
        throw std::invalid_argument("available must not contain negative values");
    }

    need_.assign(n, Vector(m, 0));
    for (std::size_t i = 0; i < n; ++i) {
        if (maxDemand_[i].size() != m || allocation_[i].size() != m) {
            throw std::invalid_argument("every matrix row needs one entry per resource type");
        }
        if (hasNegative(maxDemand_[i]) || hasNegative(allocation_[i])) {
            throw std::invalid_argument("matrices must not contain negative values");
        }
        for (std::size_t j = 0; j < m; ++j) {
            if (allocation_[i][j] > maxDemand_[i][j]) {
                throw std::invalid_argument(
                    "a process cannot hold more than its declared maximum demand");
            }
            need_[i][j] = maxDemand_[i][j] - allocation_[i][j];
        }
    }
}

std::string BankersAlgorithm::processLabel(std::size_t process) {
    return "P" + std::to_string(process + 1);
}

SafetyResult BankersAlgorithm::checkSafety() const {
    const std::size_t n = processCount();
    const std::size_t m = resourceCount();

    Vector work = available_;
    std::vector<bool> finished(n, false);
    SafetyResult result;

    bool progress = true;
    while (result.sequence.size() < n && progress) {
        progress = false;
        for (std::size_t i = 0; i < n; ++i) {
            if (finished[i] || !fits(need_[i], work)) {
                continue;
            }
            // Process i can run to completion and hands back everything it holds.
            for (std::size_t j = 0; j < m; ++j) {
                work[j] += allocation_[i][j];
            }
            finished[i] = true;
            result.sequence.push_back(i);
            progress = true;
        }
    }

    result.safe = (result.sequence.size() == n);
    if (!result.safe) {
        result.sequence.clear();
    }
    return result;
}

RequestStatus BankersAlgorithm::requestResources(std::size_t process, const Vector& request) {
    if (process >= processCount() || request.size() != resourceCount() || hasNegative(request)) {
        return RequestStatus::InvalidRequest;
    }
    if (!fits(request, need_[process])) {
        return RequestStatus::ExceedsNeed;
    }
    if (!fits(request, available_)) {
        return RequestStatus::ExceedsAvailable;
    }

    // Pretend to grant the request on a copy. The real state is only replaced
    // if the copy is safe, so a refused request needs no explicit rollback.
    BankersAlgorithm trial = *this;
    for (std::size_t j = 0; j < resourceCount(); ++j) {
        trial.available_[j] -= request[j];
        trial.allocation_[process][j] += request[j];
        trial.need_[process][j] -= request[j];
    }
    if (!trial.checkSafety().safe) {
        return RequestStatus::UnsafeState;
    }

    *this = std::move(trial);
    return RequestStatus::Granted;
}

void BankersAlgorithm::print(std::ostream& out, const std::string& title) const {
    const std::string rule(60, '=');
    out << "\n" << rule << "\n" << title << "\n" << rule << "\n";

    out << "\nProcesses:\n";
    for (std::size_t i = 0; i < processCount(); ++i) {
        out << "  " << processLabel(i) << ": " << processNames_[i] << "\n";
    }

    out << "\nAvailable: ";
    for (std::size_t j = 0; j < resourceCount(); ++j) {
        out << (j ? ", " : "") << resourceNames_[j] << "=" << available_[j];
    }
    out << "\n";

    printTable(out, "Maximum demand (Max):", resourceNames_, maxDemand_);
    printTable(out, "Current allocation:", resourceNames_, allocation_);
    printTable(out, "Remaining need (Max - Allocation):", resourceNames_, need_);
}

}  // namespace banker
