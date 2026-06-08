#pragma once
#include "guest_needs.h"

enum guest_actions {
    LOOKING_FOR,
    HEADING_FOR,
    WATCHING,
    WANDERING,
    EATING,
    DRINKING,
    RESTING,
}

template<typename TickT>
class guest
{
public:
    guest(uint32_t id, const std::string& name, guest_needs<TickT>& needs) :
        _id(id),
        _needs(needs),
        _name(name),
        _action(guest_actions::WANDERING),
        _directObjectId(0)
    {
    }

    // No copy (due to external resource ownership)
    guest(const guest&) = delete;
    guest(guest&&) = default;

    ~guest() noexcept = default; // No need to null the reference

    [[nodiscard]]
    const std::string& name() const noexcept { return _name; }

    [[nodiscard]]
    uint32_t id() const noexcept { return _id; }

    [[nodiscard]]
    const guest_needs<TickT>& needs() const noexcept { return _needs; }

    [[nodiscard]]
    guest_needs<TickT>& needs() noexcept { return _needs; }

    friend void swap(guest& first, guest& second) noexcept
    {
        using std::swap;
        swap(first._id, second._id);
        swap(first._needs, second._needs); // std::swap works on references-to-references
        swap(first._name, second._name);
        swap(first._action, second._action);
        swap(first._directObjectId, second._directObjectId);
    }

private:
    // Guest Id
    uint32_t _id;

    // Id of the object the guest is doing the action on
    uint32_t _directObjectId;

    // Guest needs like toilet and thirst
    guest_needs<TickT>& _needs;

    // Guest name
    std::string _name;

    // What the guest is doing
    guest_actions _action;
};