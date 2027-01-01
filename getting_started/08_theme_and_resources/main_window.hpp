#pragma once

#include "app_store.hpp"

#include <nandina/app/nan_application.hpp>
#include <nandina/app/nan_window.hpp>

namespace account_portal {

    /// 主窗口：负责按 use_routes -> set_shell -> start 顺序组装路由与常驻导航外壳。
    class MainWindow : public nandina::app::NanWindow {
    public:
        MainWindow(
            nandina::app::NanApplication& app,
            AppStore& store,
            const nandina::app::WindowConfig& config
        );

    protected:
        void on_setup() override;

    private:
        [[nodiscard]] auto build_shell(nandina::app::ShellContext& shell) -> nandina::widget::View;

        AppStore& store_;
    };

} // namespace account_portal
