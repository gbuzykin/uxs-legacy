#pragma once

#include "uxs/optional.h"
#include "uxs/utility.h"  // IWYU pragma: keep

#include "uxs-legacy/rbtree.h"

#include <memory>

namespace uxs {

namespace detail {

//-----------------------------------------------------------------------------
// Node handle implementation

template<typename Alloc>
using optional_rbtree_node_allocator_t = std::conditional_t<
    std::is_empty<Alloc>::value && std::is_nothrow_default_constructible<Alloc>::value, Alloc, est::optional<Alloc>>;

template<typename NodeTraits, typename Alloc, typename NodeHandle, typename = void>
class rbtree_node_handle_getters
    : protected optional_rbtree_node_allocator_t<
          typename std::allocator_traits<Alloc>::template rebind_alloc<typename NodeTraits::node_t>> {
 private:
    friend NodeHandle;

    using node_traits = NodeTraits;
    using alloc_type = typename std::allocator_traits<Alloc>::template rebind_alloc<typename node_traits::node_t>;
    using optional_alloc_type = optional_rbtree_node_allocator_t<alloc_type>;

    rbtree_node_handle_getters() noexcept = default;
    explicit rbtree_node_handle_getters(const alloc_type& al) noexcept : optional_alloc_type(al) {}

 public:
    using value_type = typename node_traits::value_type;
    value_type& value() const { return node_traits::get_value(static_cast<const NodeHandle*>(this)->node_); }
};

template<typename NodeTraits, typename Alloc, typename NodeHandle>
class rbtree_node_handle_getters<NodeTraits, Alloc, NodeHandle, std::void_t<typename NodeTraits::mapped_type>>
    : protected optional_rbtree_node_allocator_t<
          typename std::allocator_traits<Alloc>::template rebind_alloc<typename NodeTraits::node_t>> {
 private:
    friend NodeHandle;

    using node_traits = NodeTraits;
    using alloc_type = typename std::allocator_traits<Alloc>::template rebind_alloc<typename node_traits::node_t>;
    using optional_alloc_type = optional_rbtree_node_allocator_t<alloc_type>;

    rbtree_node_handle_getters() noexcept = default;
    explicit rbtree_node_handle_getters(const alloc_type& al) noexcept : optional_alloc_type(al) {}

 public:
    using key_type = typename node_traits::key_type;
    using mapped_type = typename node_traits::mapped_type;
    key_type& key() const { return node_traits::get_lref_value(static_cast<const NodeHandle*>(this)->node_).first; }
    mapped_type& mapped() const { return node_traits::get_value(static_cast<const NodeHandle*>(this)->node_).second; }
};

template<typename NodeTraits, typename Alloc>
class rbtree_node_handle : public rbtree_node_handle_getters<NodeTraits, Alloc, rbtree_node_handle<NodeTraits, Alloc>> {
 private:
    using super = rbtree_node_handle_getters<NodeTraits, Alloc, rbtree_node_handle>;
    using node_traits = NodeTraits;
    using alloc_type = typename super::alloc_type;
    using alloc_traits = std::allocator_traits<alloc_type>;
    using optional_alloc_type = optional_rbtree_node_allocator_t<alloc_type>;

 public:
    using allocator_type = Alloc;

    rbtree_node_handle() noexcept = default;
    rbtree_node_handle(rbtree_node_handle&& other) noexcept
        : super(std::move(static_cast<super&>(other))), node_(other.node_) {
        other.node_ = nullptr;
    }

    rbtree_node_handle& operator=(rbtree_node_handle&& other) noexcept {
        assert(std::addressof(other) != this);
        if (std::addressof(other) == this) { return *this; }
        if (node_ != nullptr) { tidy(); }
        super::operator=(std::move(static_cast<super&>(other)));
        node_ = other.node_;
        other.node_ = nullptr;
        return *this;
    }

    ~rbtree_node_handle() {
        if (node_ != nullptr) { tidy(); }
    }

    allocator_type get_allocator() const noexcept {
        return allocator_type(const_cast<rbtree_node_handle&>(*this).get_alloc());
    }

    bool empty() const noexcept { return node_ == nullptr; }
    explicit operator bool() const noexcept { return node_ != nullptr; }

    void swap(rbtree_node_handle& other) noexcept {
        if (std::addressof(other) == this) { return; }
        std::swap(static_cast<optional_alloc_type&>(*this), static_cast<optional_alloc_type&>(other));
        std::swap(node_, other.node_);
    }

 private:
    rbtree_node_t* node_ = nullptr;

    template<typename, typename, typename, typename>
    friend class rbtree_node_handle_getters;
    template<typename, typename, typename>
    friend class rbtree_base;
    template<typename, typename, typename>
    friend class rbtree_unique;
    template<typename, typename, typename>
    friend class rbtree_multi;

    explicit rbtree_node_handle(const alloc_type& al) noexcept : super(al) {}
    rbtree_node_handle(const alloc_type& al, rbtree_node_t* node) noexcept : super(al), node_(node) {}

    void tidy() {
        alloc_traits::destroy(get_alloc(), std::addressof(node_traits::get_value(node_)));
        alloc_traits::deallocate(get_alloc(), static_cast<typename node_traits::node_t*>(node_), 1);
    }

    alloc_type& get_alloc() { return get_alloc_dispatch(std::is_same<optional_alloc_type, alloc_type>()); }

    template<typename Alloc_ = Alloc>
    alloc_type& get_alloc_dispatch(std::true_type) {
        return *this;
    }

    template<typename Alloc_ = Alloc>
    alloc_type& get_alloc_dispatch(std::false_type) {
        return *static_cast<optional_alloc_type&>(*this);
    }
};

}  // namespace detail

}  // namespace uxs

namespace std {
template<typename NodeTraits, typename Alloc>
void swap(uxs::detail::rbtree_node_handle<NodeTraits, Alloc>& nh1,
          uxs::detail::rbtree_node_handle<NodeTraits, Alloc>& nh2) noexcept(noexcept(nh1.swap(nh2))) {
    nh1.swap(nh2);
}
}  // namespace std
