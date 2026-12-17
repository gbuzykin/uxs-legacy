#pragma once

#include "rbtree_multi.h"

#include "uxs/memory.h"  // IWYU pragma: keep

#include <algorithm>
#include <functional>

namespace uxs {

//-----------------------------------------------------------------------------
// Multiset front-end

template<typename Key, typename Comp, typename Alloc>
class set;

template<typename Key, typename Comp = std::less<Key>, typename Alloc = std::allocator<Key>>
class multiset : public detail::rbtree_multi<detail::set_node_traits<Key>, Alloc, Comp> {
 private:
    using node_traits = detail::set_node_traits<Key>;
    using super = detail::rbtree_multi<node_traits, Alloc, Comp>;
    using alloc_traits = typename super::alloc_traits;
    using alloc_type = typename super::alloc_type;

 public:
    using allocator_type = typename super::allocator_type;
    using value_type = typename super::value_type;
    using key_compare = typename super::key_compare;
    using value_compare = typename super::key_compare;

    multiset() noexcept(noexcept(super())) : super() {}
    explicit multiset(const Alloc& al) noexcept(noexcept(super(al))) : super(al) {}
    explicit multiset(const key_compare& comp, const Alloc& al = Alloc()) : super(comp, al) {}

    multiset(std::initializer_list<value_type> init_list, const Alloc& al) : super(al) {
        try {
            this->insert_impl(init_list.begin(), init_list.end());
        } catch (...) {
            this->tidy();
            throw;
        }
    }

    multiset(std::initializer_list<value_type> init_list, const Comp& comp = Comp(), const Alloc& al = Alloc())
        : super(comp, al) {
        try {
            this->insert_impl(init_list.begin(), init_list.end());
        } catch (...) {
            this->tidy();
            throw;
        }
    }

    multiset& operator=(std::initializer_list<value_type> init_list) {
        this->assign_range(init_list.begin(), init_list.end());
        return *this;
    }

    template<typename InputIt, typename = std::enable_if_t<est::is_input_iterator<InputIt>::value>>
    multiset(InputIt first, InputIt last, const Alloc& al) : super(al) {
        try {
            this->insert_impl(first, last);
        } catch (...) {
            this->tidy();
            throw;
        }
    }

    template<typename InputIt, typename = std::enable_if_t<est::is_input_iterator<InputIt>::value>>
    multiset(InputIt first, InputIt last, const Comp& comp = Comp(), const Alloc& al = Alloc()) : super(comp, al) {
        try {
            this->insert_impl(first, last);
        } catch (...) {
            this->tidy();
            throw;
        }
    }

    multiset(const multiset& other, const Alloc& al) : super(other, al) {}
    multiset(multiset&& other, const Alloc& al) noexcept(noexcept(super(std::move(other), al)))
        : super(std::move(other), al) {}

    void swap(multiset& other) noexcept(std::is_nothrow_swappable<key_compare>::value) {
        if (std::addressof(other) == this) { return; }
        this->swap_impl(other, typename alloc_traits::propagate_on_container_swap());
    }

    value_compare value_comp() const { return this->get_compare(); }

    template<typename Comp2>
    void merge(set<Key, Comp2, Alloc>& other) {
        this->merge_impl(std::move(other));
    }
    template<typename Comp2>
    void merge(set<Key, Comp2, Alloc>&& other) {
        this->merge_impl(std::move(other));
    }
    template<typename Comp2>
    void merge(multiset<Key, Comp2, Alloc>& other) {
        this->merge_impl(std::move(other));
    }
    template<typename Comp2>
    void merge(multiset<Key, Comp2, Alloc>&& other) {
        this->merge_impl(std::move(other));
    }
};

#if __cplusplus >= 201703L
template<typename InputIt, typename Comp = std::less<typename std::iterator_traits<InputIt>::value_type>,
         typename Alloc = std::allocator<typename std::iterator_traits<InputIt>::value_type>,
         typename = std::enable_if_t<!est::is_allocator<Comp>::value>,
         typename = std::enable_if_t<est::is_allocator<Alloc>::value>>
multiset(InputIt, InputIt, Comp = Comp(), Alloc = Alloc())
    -> multiset<typename std::iterator_traits<InputIt>::value_type, Comp, Alloc>;
template<typename Key, typename Comp = std::less<Key>, typename Alloc = std::allocator<Key>,
         typename = std::enable_if_t<!est::is_allocator<Comp>::value>,
         typename = std::enable_if_t<est::is_allocator<Alloc>::value>>
multiset(std::initializer_list<Key>, Comp = Comp(), Alloc = Alloc()) -> multiset<Key, Comp, Alloc>;
template<typename InputIt, typename Alloc, typename = std::enable_if_t<est::is_allocator<Alloc>::value>>
multiset(InputIt, InputIt, Alloc) -> multiset<typename std::iterator_traits<InputIt>::value_type,
                                              std::less<typename std::iterator_traits<InputIt>::value_type>, Alloc>;
template<typename Key, typename Alloc, typename = std::enable_if_t<est::is_allocator<Alloc>::value>>
multiset(std::initializer_list<Key>, Alloc) -> multiset<Key, std::less<Key>, Alloc>;
#endif  // __cplusplus >= 201703L

template<typename Key, typename Comp, typename Alloc>
bool operator==(const multiset<Key, Comp, Alloc>& lhs, const multiset<Key, Comp, Alloc>& rhs) {
    if (lhs.size() != rhs.size()) { return false; }
    return std::equal(lhs.begin(), lhs.end(), rhs.begin());
}

template<typename Key, typename Comp, typename Alloc>
bool operator<(const multiset<Key, Comp, Alloc>& lhs, const multiset<Key, Comp, Alloc>& rhs) {
    return std::lexicographical_compare(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template<typename Key, typename Comp, typename Alloc>
bool operator!=(const multiset<Key, Comp, Alloc>& lhs, const multiset<Key, Comp, Alloc>& rhs) {
    return !(lhs == rhs);
}
template<typename Key, typename Comp, typename Alloc>
bool operator<=(const multiset<Key, Comp, Alloc>& lhs, const multiset<Key, Comp, Alloc>& rhs) {
    return !(rhs < lhs);
}
template<typename Key, typename Comp, typename Alloc>
bool operator>(const multiset<Key, Comp, Alloc>& lhs, const multiset<Key, Comp, Alloc>& rhs) {
    return rhs < lhs;
}
template<typename Key, typename Comp, typename Alloc>
bool operator>=(const multiset<Key, Comp, Alloc>& lhs, const multiset<Key, Comp, Alloc>& rhs) {
    return !(lhs < rhs);
}

}  // namespace uxs

namespace std {
template<typename Key, typename Comp, typename Alloc>
void swap(uxs::multiset<Key, Comp, Alloc>& s1, uxs::multiset<Key, Comp, Alloc>& s2) noexcept(noexcept(s1.swap(s2))) {
    s1.swap(s2);
}
}  // namespace std
