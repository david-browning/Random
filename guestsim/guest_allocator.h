#pragma once
#include "guest.h"

template<typename TickT>
class guest_allocator
{
    public:
    guest_allocator(size_t maxGuests)
    {
        reset(maxGuests);
    }

    guest_allocator(const guest_allocator&) = delete;
    guest_allocator(guest_allocator&&) = default;
    ~guest_allocator() noexcept = default;

    [[nodiscard]]
    bool full() const noexcept
    {
        return _freeIndices.empty();
    }

    [[nodiscard]]
    size_t capacity() const noexcept
    {
        return _guests.size();
    }

    [[nodiscard]]
    size_t used() const noexcept
    {
        return capacity() - _freeIndices.size();
    }

    guest<TickT>& alloc()
    {
        if(full())
        {
            throw std::out_of_memory;
        }

        auto idx = _freeIndices.top();
        _freeIndices.pop();

        _isActive[idx] = true;
        return _guests[idx];
    }

    void free(guest<TickT>& guest)
    {
        auto* base = _guests.data();
        auto* ptr = &guest;
        auto idx = static_cast<size_t>(ptr - base);
    
        // Bounds check
        if (ptr < base || idx >= _guests.size())
        {
            throw std::out_of_range("Attempted to free a guest not in allocator.");
        }
    
        // Double-free check
        if (!_isActive[idx])
        {
            throw std::logic_error("Attempted to free a guest that is already free.");
        }
    
        _isActive[idx] = false;
        _freeIndices.push(idx);
    }

    void reset(size_t maxGuests)
    {
        _isActive.resize(maxGuests, false);
        _needs.reserve(maxGuests);
        _guests.reserve(maxGuests);
        _freeIndices.clear();
        for(size_t i = 0; i < maxGuests; i++)
        {
            needs_config<TickT, guest_needs> need;
            _freeIndices.push(i);
            _needs.emplace_back(need);
            _guests.emplace_back(i + 1, "First Last", _needs[i]);
        }
    }

    iterator begin() { return iterator(this, 0); }
    iterator end() { return iterator(this, _guests.size()); }

    const_iterator begin() const { return const_iterator(this, 0); }
    const_iterator end() const { return const_iterator(this, _guests.size()); }

    const_iterator cbegin() const { return const_iterator(this, 0); }
    const_iterator cend() const { return const_iterator(this, _guests.size()); }

    class iterator
    {
    public:
        using value_type = guest<TickT>;
        using reference = value_type&;
        using pointer = value_type*;
        using difference_type = std::ptrdiff_t;
        using iterator_category = std::forward_iterator_tag;

        iterator(guest_allocator* alloc, size_t index)
            : _alloc(alloc), _index(index)
        {
            advance_to_next_valid();
        }

        reference operator*() const { return _alloc->_guests[_index]; }
        pointer operator->() const { return &_alloc->_guests[_index]; }

        iterator& operator++()
        {
            ++_index;
            advance_to_next_valid();
            return *this;
        }

        iterator operator++(int)
        {
            iterator temp = *this;
            ++(*this);
            return temp;
        }

        bool operator==(const iterator& other) const { return _index == other._index; }
        bool operator!=(const iterator& other) const { return !(*this == other); }

    private:
        guest_allocator* _alloc;
        size_t _index;

        void advance_to_next_valid()
        {
            while (_index < _alloc->_guests.size() && !_alloc->_isActive[_index])
            {
                ++_index;
            }
        }
    };

    class const_iterator
    {
    public:
        using value_type = const guest<TickT>;
        using reference = const value_type&;
        using pointer = const value_type*;
        using difference_type = std::ptrdiff_t;
        using iterator_category = std::forward_iterator_tag;

        const_iterator(const guest_allocator* alloc, size_t index)
            : _alloc(alloc), _index(index)
        {
            advance_to_next_valid();
        }

        reference operator*() const { return _alloc->_guests[_index]; }
        pointer operator->() const { return &_alloc->_guests[_index]; }

        const_iterator& operator++()
        {
            ++_index;
            advance_to_next_valid();
            return *this;
        }

        const_iterator operator++(int)
        {
            const_iterator temp = *this;
            ++(*this);
            return temp;
        }

        bool operator==(const const_iterator& other) const { return _index == other._index; }
        bool operator!=(const const_iterator& other) const { return !(*this == other); }

    private:
        const guest_allocator* _alloc;
        size_t _index;

        void advance_to_next_valid()
        {
            while (_index < _alloc->_guests.size() && !_alloc->_isActive[_index])
            {
                ++_index;
            }
        }
    };


    private:
    std::vector<bool> _isActive;
    std::vector<guest<TickT>> _guests;
    std::vector<guest_needs<TickT>> _needs;
    std::priority_queue<size_t, std::vector<size_t>, std::greater<size_t>> _freeIndices;
};