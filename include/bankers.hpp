// Banker's Algorithm: deadlock avoidance for multiple resource types.
//
// The system tracks, for every process, its maximum demand and its current
// allocation. A state is "safe" if the processes can all run to completion in
// some order. A resource request is granted only if the state that would
// result from granting it is still safe.

#ifndef BANKERS_HPP
#define BANKERS_HPP

#include <cstddef>
#include <iosfwd>
#include <string>
#include <vector>

namespace banker {

using Vector = std::vector<int>;
using Matrix = std::vector<Vector>;

struct SafetyResult {
    bool safe = false;
    // Zero-based process indices in a valid completion order.
    // Empty when the state is unsafe.
    std::vector<std::size_t> sequence;
};

enum class RequestStatus {
    Granted,
    InvalidRequest,    // bad process index, wrong length, or negative amounts
    ExceedsNeed,       // asks for more than the process declared it would need
    ExceedsAvailable,  // the resources are not free right now
    UnsafeState        // granting would leave the system in an unsafe state
};

std::string toString(RequestStatus status);

class BankersAlgorithm {
public:
    // Throws std::invalid_argument if the dimensions are inconsistent, any
    // value is negative, or a process holds more than its declared maximum.
    BankersAlgorithm(std::vector<std::string> resourceNames,
                     std::vector<std::string> processNames,
                     Vector available,
                     Matrix maxDemand,
                     Matrix allocation);

    std::size_t processCount() const { return processNames_.size(); }
    std::size_t resourceCount() const { return resourceNames_.size(); }

    const std::vector<std::string>& resourceNames() const { return resourceNames_; }
    const std::vector<std::string>& processNames() const { return processNames_; }
    const Vector& available() const { return available_; }
    const Matrix& maxDemand() const { return maxDemand_; }
    const Matrix& allocation() const { return allocation_; }
    const Matrix& need() const { return need_; }

    // Runs the safety algorithm on the current state.
    SafetyResult checkSafety() const;

    // Attempts to grant `request` to `process` (zero-based). The state changes
    // only when the result is RequestStatus::Granted.
    RequestStatus requestResources(std::size_t process, const Vector& request);

    // Human-readable dump of the whole state.
    void print(std::ostream& out, const std::string& title) const;

    // "P1", "P2", ... for a zero-based process index.
    static std::string processLabel(std::size_t process);

private:
    std::vector<std::string> resourceNames_;
    std::vector<std::string> processNames_;
    Vector available_;
    Matrix maxDemand_;
    Matrix allocation_;
    Matrix need_;  // maxDemand_ - allocation_
};

}  // namespace banker

#endif  // BANKERS_HPP
