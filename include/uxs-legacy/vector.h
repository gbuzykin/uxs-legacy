#pragma once

#include "uxs/dynarray.h"
#include "uxs/memory.h"  // IWYU pragma: keep

namespace uxs {

template<typename Ty, typename Alloc = std::allocator<Ty>>
class vector : public detail::dynarray_base<Ty, Alloc> {
 private:
    using alloc_type = typename detail::dynarray_base<Ty, Alloc>::alloc_type;
    using alloc_traits = typename detail::dynarray_base<Ty, Alloc>::alloc_traits;
    using inplace_buffer_t = typename detail::dynarray_base<Ty, Alloc>::inplace_buffer_t;

 public:
    using size_type = typename detail::dynarray_base<Ty, Alloc>::size_type;

    vector() noexcept(std::is_nothrow_default_constructible<Alloc>::value)
        : detail::dynarray_base<Ty, Alloc>(inplace_buffer_t{}) {}

    explicit vector(const Alloc& al) noexcept : detail::dynarray_base<Ty, Alloc>(al, inplace_buffer_t{}) {}

    explicit vector(size_type count, const Alloc& al = Alloc()) : vector(al) { this->init_append(count); }

    vector(size_type count, const Ty& val, const Alloc& al = Alloc()) : vector(al) { this->init_append(count, val); }

    vector(std::initializer_list<Ty> init_list, const Alloc& al = Alloc())
        : vector(init_list.begin(), init_list.end(), al) {}

    template<typename InputIt, typename = std::enable_if_t<est::is_input_iterator<InputIt>::value>>
    vector(InputIt first, InputIt last, const Alloc& al = Alloc()) : vector(al) {
        this->init_append(first, last);
    }

    vector(const vector& other)
        : vector(other.begin(), other.end(), alloc_traits::select_on_container_copy_construction(other)) {}

    vector(const vector& other, const Alloc& al) : vector(other.begin(), other.end(), al) {}

    vector(vector&& other) noexcept
        : detail::dynarray_base<Ty, Alloc>(std::move(static_cast<alloc_type&>(other)), inplace_buffer_t{}) {
        this->move_allocated_data(other, inplace_buffer_t{});
    }

    vector(vector&& other, const Alloc& al) noexcept(alloc_traits::is_always_equal::value) : vector(al) {
        move_init_dispatch(std::move(other), typename alloc_traits::is_always_equal());
    }

    vector& operator=(const vector& other) {
        if (&other == this) { return *this; }
        this->copy_assign_dispatch(other,
                                   std::bool_constant<(alloc_traits::propagate_on_container_copy_assignment::value &&
                                                       !alloc_traits::is_always_equal::value)>());
        return *this;
    }

    vector& operator=(vector&& other) noexcept(alloc_traits::propagate_on_container_move_assignment::value ||
                                               alloc_traits::is_always_equal::value) {
        if (&other == this) { return *this; }
        this->move_assign_dispatch(std::move(other),
                                   std::bool_constant<(alloc_traits::propagate_on_container_move_assignment::value ||
                                                       alloc_traits::is_always_equal::value)>());
        return *this;
    }

    void swap(vector& other) noexcept {
        if (&other == this) { return; }
        swap_dispatch(other, std::bool_constant<(alloc_traits::propagate_on_container_swap::value ||
                                                 alloc_traits::is_always_equal::value)>());
    }

    vector& operator=(std::initializer_list<Ty> init_list) {
        this->assign(init_list.begin(), init_list.end());
        return *this;
    }

    void shrink_to_fit() {
        if (!this->empty()) {
            const size_type min_capacity = detail::dynarray_base<Ty, Alloc>::eval_min_capacity(this->size());
            if (this->capacity() == min_capacity) { return; }
            this->relocate(min_capacity);
        } else {
            this->reset(inplace_buffer_t{});
        }
    }

 private:
    bool is_same_alloc(const alloc_type& al) { return static_cast<alloc_type&>(*this) == al; }

    void move_init_dispatch(vector&& other, std::true_type /* always equal allocators */) noexcept {
        this->move_allocated_data(other, inplace_buffer_t{});
    }

    void move_init_dispatch(vector&& other, std::false_type /* always equal allocators */) {
        if (is_same_alloc(other)) {
            this->move_allocated_data(other, inplace_buffer_t{});
        } else {
            this->init_append(std::make_move_iterator(other.begin()), std::make_move_iterator(other.end()));
        }
    }

    void copy_assign_dispatch(const vector& other, std::true_type /* propagate allocator */) {
        if (is_same_alloc(other)) {
            this->assign(other.begin(), other.end());
        } else {
            this->reset(inplace_buffer_t{});
            alloc_type::operator=(static_cast<const alloc_type&>(other));
            this->init_append(other.begin(), other.end());
        }
    }

    void copy_assign_dispatch(const vector& other, std::false_type /* propagate allocator */) {
        this->assign(other.begin(), other.end());
    }

    void move_assign_dispatch(vector&& other, std::true_type /* propagate allocator */) noexcept {
        this->reset(inplace_buffer_t{});
        alloc_type::operator=(std::move(static_cast<alloc_type&>(other)));
        this->move_allocated_data(other, inplace_buffer_t{});
    }

    void move_assign_dispatch(vector&& other, std::false_type /* propagate allocator */) {
        if (is_same_alloc(other)) {
            move_assign_dispatch(std::move(other), std::true_type());
        } else {
            this->assign(std::make_move_iterator(other.begin()), std::make_move_iterator(other.end()));
        }
    }

    void swap_dispatch(vector& other, std::true_type /* propagate allocator */) noexcept {
        std::swap(static_cast<alloc_type&>(*this), static_cast<alloc_type&>(other));
        this->swap_allocated_data(other);
    }

    void swap_dispatch(vector& other, std::false_type /* propagate allocator */) noexcept {
        this->swap_allocated_data(other);
    }
};

#if __cplusplus >= 201703L
template<typename InputIt, typename Alloc = std::allocator<typename std::iterator_traits<InputIt>::value_type>,
         typename = std::enable_if_t<est::is_allocator<Alloc>::value>>
vector(InputIt, InputIt, Alloc = Alloc()) -> vector<typename std::iterator_traits<InputIt>::value_type, Alloc>;
#endif  // __cplusplus >= 201703L

template<typename Ty, typename Alloc>
bool operator==(const vector<Ty, Alloc>& lhs, const vector<Ty, Alloc>& rhs) {
    if (lhs.size() != rhs.size()) { return false; }
    return std::equal(lhs.begin(), lhs.end(), rhs.begin());
}

template<typename Ty, typename Alloc>
bool operator<(const vector<Ty, Alloc>& lhs, const vector<Ty, Alloc>& rhs) {
    return std::lexicographical_compare(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template<typename Ty, typename Alloc>
bool operator!=(const vector<Ty, Alloc>& lhs, const vector<Ty, Alloc>& rhs) {
    return !(lhs == rhs);
}
template<typename Ty, typename Alloc>
bool operator<=(const vector<Ty, Alloc>& lhs, const vector<Ty, Alloc>& rhs) {
    return !(rhs < lhs);
}
template<typename Ty, typename Alloc>
bool operator>(const vector<Ty, Alloc>& lhs, const vector<Ty, Alloc>& rhs) {
    return rhs < lhs;
}
template<typename Ty, typename Alloc>
bool operator>=(const vector<Ty, Alloc>& lhs, const vector<Ty, Alloc>& rhs) {
    return !(lhs < rhs);
}

}  // namespace uxs

namespace std {
template<typename Ty, typename Alloc>
void swap(uxs::vector<Ty, Alloc>& v1, uxs::vector<Ty, Alloc>& v2) noexcept(noexcept(v1.swap(v2))) {
    v1.swap(v2);
}
}  // namespace std
