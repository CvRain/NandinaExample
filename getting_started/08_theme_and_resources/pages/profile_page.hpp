#pragma once

#include <nandina/app/nan_page.hpp>

namespace account_portal {

    /// 个人信息页（受保护路由）：未登录时自动重定向到 LoginPage；
    /// 已登录时展示账号档案，并用 PageContext::defer_section() 渐进挂载下半区活动记录。
    class ProfilePage final : public nandina::app::Page<> {
    public:
        [[nodiscard]] auto build(nandina::app::PageContext& context)
            -> nandina::widget::View override;
    };

} // namespace account_portal
