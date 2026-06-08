#pragma once

template<typename TickT>
class virtual_need
{
    public:
    constexpr virtual_need(float decayRate) noexcept : 
        _base(255.0f), _decay(decayRate), _lastUpdated(0) {}

    virtual_need(const virtual_need&) = default;
    virtual_need(virtual_need&&) noexcept = default;
    ~virtual_need() noexcept = default;

    [[nodiscard]] 
    float current(const time_state<TickT>& time) const noexcept
    {
        auto elapsed = time.ticks() - _lastUpdated;
        auto decayed = _base - (_decay * static_cast<float>(elapsed));
        return std::clamp(decayed, 0.0f, 255.0f);
    }

    void refill(float amount, const time_state<TickT>& time) noexcept
    {
        _base = std::min(current(time) + amount, 255.0f);
        _lastUpdated = time.ticks();
    }

    void drain(float amount, const time_state<TickT>& time) noexcept
    {
        _base = std::max(current(time) - amount, 0.0f);
        _lastUpdated = time.ticks();
    }

    friend void swap(virtual_need& first, virtual_need& second) noexcept
    {
        using std::swap;
        swap(first._base, second._base);
        swap(first._decay, second._decay);
        swap(first._lastUpdated, second._lastUpdated);
    }

    virtual_need& operator=(virtual_need r) noexcept
    {
        swap(*this, r);
        return *this;
    }

private:
    float _base;       // Current value, [0.0f, 255.0f]
    float _decay;      // Units lost per tick
    TickT _lastUpdated;// Total ticks since simulation start
};

template<typename TickT, typename ParentT>
class computed_need
{
public:
    using evaluator_t = std::function<float(const ParentT&, const time_state<TickT>&)>;

    // Default constructor needed to initialize the guest_needs later.
    constexpr computed_need() :
        _parent(nullptr),
        _base(0.0f)
    {

    }

    constexpr computed_need(const ParentT* parent, evaluator_t evaluator, float base = 0.0f) noexcept: 
        _parent(parent),
        _evaluator(std::move(evaluator)),
        _base(std::clamp(base, 0.0f, 255.0f))
    {
        if (!_parent)
        {
            throw std::invalid_argument("Parent pointer must not be null.");
        }
    }

    computed_need(const computed_need&) = default;
    computed_need(computed_need&&) noexcept = default;
    ~computed_need() = default;

    [[nodiscard]]
    float current(const time_state<TickT>& time) const noexcept
    {
        if (!_evaluator) 
        {
            return _base;
        }

        const float value = _base + _evaluator(*_parent, time);
        return std::clamp(value, 0.0f, 255.0f);
    }

    [[nodiscard]]
    constexpr float base() const noexcept
    {
        return _base;
    }

    constexpr void base(float value) noexcept
    {
        _base = std::clamp(value, 0.0f, 255.0f);
    }

    [[nodiscard]]
    constexpr const ParentT* parent() const noexcept
    {
        return _parent;
    }

private:
    const ParentT* _parent;
    evaluator_t _evaluator;
    float _base;
};

template<typename TickT, typename ParentT>
struct needs_config
{
    using evaluator_t = std::function<float(const ParentT&, const time_state<TickT>&)>;
    
    evaluator_t happiness_fn;
    evaluator_t health_fn;
    float energy_drain;
    float hunger_drain;
    float thirst_drain;
    float toilet_drain;
};

template<typename TickT>
struct guest_needs
{
    public:
    guest_needs(const needs_config<TickT, guest_needs>& needs) :
        energy_level(needs.energy_drain), hunger_satisfaction(needs.hunger_drain),
        thirst_satisfaction(needs.thirst_drain), toilet_satisfaction(needs.toilet_drain),
        happiness(), // These rely on the "this" pointer which is not available yet. So do default construction
        health()
    {
        // Now we can use "this"
        happiness = computed_need<TickT, guest_needs>(this, needs.happiness_fn);
        health = computed_need<TickT, guest_needs>(this, needs.health_fn);
    }

    guest_needs(const guest_needs&) = default;
    guest_needs(guest_needs&) = default;
    ~guest_needs() noexcept = default;

    virtual_need<TickT> energy_level;
    virtual_need<TickT> hunger_satisfaction;
    virtual_need<TickT> thirst_satisfaction;
    virtual_need<TickT> toilet_satisfaction;
    computed_need<TickT, guest_needs<TickT>> happiness;
    computed_need<TickT, guest_needs<TickT>> health;
};