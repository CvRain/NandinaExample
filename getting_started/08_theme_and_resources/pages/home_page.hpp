#pragma once

#include <nandina/app/nan_page.hpp>

namespace account_portal {

    /// 概览首页（无参路由）：展示当前登录状态与快速跳转入口。
    class HomePage final : public nandina::app::Page<> {
    public:
        [[nodiscard]] auto build(nandina::app::PageContext& context)
            -> nandina::widget::View override;
    };

} // namespace account_portal
