#pragma once

#include <nandina/app/nan_page.hpp>

#include <string>

namespace account_portal {

    /// 登录页参数：可默认构造，既能从侧边栏直接点进，也能承接受保护页重定向携带的提示与回跳目标。
    struct LoginParams {
        std::string reason;
        nandina::app::PageKey redirect_to = {};
    };

    class LoginPage final : public nandina::app::Page<LoginParams> {
    public:
        using Page::Page;

        [[nodiscard]] auto build(nandina::app::PageContext& context)
            -> nandina::widget::View override;
    };

} // namespace account_portal
