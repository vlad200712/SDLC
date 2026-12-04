#pragma once

#include "DomainTypes.h"

namespace autoservice::core {

/// Enforces valid order lifecycle transitions from UML State Machine (DV-006).
class OrderStateMachine final {
public:
    OrderStateMachine() = delete;
    static bool canTransition(
        OrderStatus from,
        OrderStatus to,
        int hoursBeforeSlot = 0) noexcept;

    static bool transition(
        Order& order,
        OrderStatus target,
        int hoursBeforeSlot = 0) noexcept;
};

} // namespace autoservice::core
