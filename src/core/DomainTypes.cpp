#include "DomainTypes.h"
#include "OrderStateMachine.h"

namespace autoservice::core {

int Order::activeServicesCount() const noexcept {
    if (status == OrderStatus::Cancelled) {
        return 0;
    }
    return static_cast<int>(items.size());
}

bool Order::isCancellable(int hoursBeforeSlot) const noexcept {
    return OrderStateMachine::canTransition(status, OrderStatus::Cancelled, hoursBeforeSlot);
}

} // namespace autoservice::core
