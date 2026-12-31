#pragma once

#include <nandina/app/nan_router.hpp>

namespace account_portal {

    /// 公开区路由子表（首页、登录页）。
    [[nodiscard]] auto build_public_routes() -> nandina::app::Routes;

    /// 账号中心路由子表（个人信息页、带参详情页）。
    [[nodiscard]] auto build_account_routes() -> nandina::app::Routes;

    /// 合并所有模块子路由表并提前自检，返回最终不可变路由表。
    [[nodiscard]] auto build_app_routes() -> nandina::app::Routes;

} // namespace account_portal
