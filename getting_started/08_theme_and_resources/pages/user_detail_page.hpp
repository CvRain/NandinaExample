#pragma once

#include <nandina/app/nan_page.hpp>

#include <string>

namespace account_portal {

    /// 强类型路由参数：从 ProfilePage 向下传递，不依赖字符串路径解析。
    struct UserDetailParams {
        std::string section;
        std::string username;
        std::string role;
    };

    /// 需要参数的详情页：刻意禁用默认构造，让框架在编译期把 RouteEntry::activate 置空，
    /// 防止侧边栏或表驱动 navigate_to() 在无参情况下误入。
    class UserDetailPage final : public nandina::app::Page<UserDetailParams> {
    public:
        UserDetailPage() = delete;
        explicit UserDetailPage(UserDetailParams params);

        [[nodiscard]] auto build(nandina::app::PageContext& context)
            -> nandina::widget::View override;
    };

} // namespace account_portal
