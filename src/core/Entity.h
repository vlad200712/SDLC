#pragma once

#include <string>
#include <utility>

namespace autoservice::core {

/// Abstract base class for domain entities with a stable string identifier.
class Entity {
public:
    Entity() = default;
    explicit Entity(std::string id) : id_(std::move(id)) {}
    virtual ~Entity() = default;

    const std::string& id() const noexcept { return id_; }
    void setId(std::string id) { id_ = std::move(id); }

    virtual std::string entityType() const = 0;

protected:
    std::string id_;
};

} // namespace autoservice::core
