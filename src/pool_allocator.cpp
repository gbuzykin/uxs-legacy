#include "uxs-legacy/impl/pool_allocator_impl.h"  // IWYU pragma: keep

namespace uxs {
namespace detail {
UXS_LEGACY_EXPORT pool<std::allocator<void>> g_global_pool;  // NOLINT(bugprone-throwing-static-initialization)
template class pool<std::allocator<void>>;
}  // namespace detail
}  // namespace uxs
