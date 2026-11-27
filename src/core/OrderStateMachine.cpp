#include "OrderStateMachine.h"

namespace autoservice::core {

bool OrderStateMachine::canTransition(
    OrderStatus from,
    OrderStatus to,
    int hoursBeforeSlot) noexcept {
    switch (from) {
        case OrderStatus::Scheduled:
            if (to == OrderStatus::Accepted) return true;
            if (to == OrderStatus::Scheduled || to == OrderStatus::Cancelled) {
                return hoursBeforeSlot >= 2;
            }
            return false;
        case OrderStatus::Accepted:
            return to == OrderStatus::Diagnostics;
        case OrderStatus::Diagnostics:
            return to == OrderStatus::InProgress || to == OrderStatus::ExtraWorkApproval;
        case OrderStatus::ExtraWorkApproval:
            return to == OrderStatus::InProgress;
        case OrderStatus::InProgress:
            return to == OrderStatus::Ready || to == OrderStatus::ExtraWorkApproval;
        case OrderStatus::Ready:
            return to == OrderStatus::Completed;
        case OrderStatus::Completed:
        case OrderStatus::Cancelled:
            return false;
    }
    return false;
}

bool OrderStateMachine::transition(
    Order& order,
    OrderStatus target,
    int hoursBeforeSlot) noexcept {
    if (!canTransition(order.status, target, hoursBeforeSlot)) {
        return false;
    }
    order.status = target;
    return true;
}

} // namespace autoservice::core
