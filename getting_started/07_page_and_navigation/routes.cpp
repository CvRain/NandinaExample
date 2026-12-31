#include "routes.hpp"

#include "pages/home_page.hpp"
#include "pages/login_page.hpp"
#include "pages/profile_page.hpp"
#include "pages/user_detail_page.hpp"

#include <stdexcept>

namespace account_portal {
    using namespace nandina;

    auto build_public_routes() -> app::Routes {
        app::Routes routes{};
        routes
            .add<HomePage>(app::RouteOptions{
                .address = "home",
                .title = "概览首页",
                .nav_group = "常规",
            })
            .add<LoginPage>(app::RouteOptions{
                .address = "auth/login",
                .title = "账号登录",
                .nav_group = "常规",
            });
        return routes;
    }

    auto build_account_routes() -> app::Routes {
        app::Routes routes{};
        routes
            .add<ProfilePage>(app::RouteOptions{
                .address = "account/profile",
                .title = "个人信息",
                .nav_group = "账号中心",
            })
            .add<UserDetailPage>(app::RouteOptions{
                .address = "account/detail",
                .title = "账号详情",
                .nav_group = "账号中心",
                .show_in_nav = false,
            });
        return routes;
    }

    auto build_app_routes() -> app::Routes {
        app::Routes routes{};
        routes.add(build_public_routes()).add(build_account_routes());

        if (const auto valid = routes.validate(); !valid) {
            throw std::logic_error("invalid app routes: " + app::describe(valid.error()));
        }
        return routes;
    }

} // namespace account_portal
