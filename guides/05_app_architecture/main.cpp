#include <nandina/app/nan_application.hpp>
#include <nandina/app/nan_router.hpp>
#include <nandina/app/nan_window.hpp>
#include <nandina/foundation/nan_logger.hpp>
#include <nandina/widget/badge.hpp>
#include <nandina/widget/button.hpp>
#include <nandina/widget/card.hpp>
#include <nandina/widget/controls.hpp>
#include <nandina/widget/divider.hpp>
#include <nandina/widget/label.hpp>
#include <nandina/widget/skeleton.hpp>

#include <memory>
#include <string>
#include <vector>

namespace
{
    using namespace nandina;

    // ─── 1. 跨页共享状态（NanStore） ─────────────────────────────────────
    class WorkspaceStore final: public app::NanStore {
    public:
        explicit WorkspaceStore(reactive::Graph& graph):
            workspace_name(graph, "Nandina Studio"),
            visited_count(graph, 0) {}

        reactive::Signal<std::string> workspace_name;
        reactive::Signal<int> visited_count;
    };

    // ─── 2. 强类型路由参数页（不可默认构造，不进侧栏） ────────────────────
    struct ProjectDetailParams {
        int project_id = 0;
        std::string title;
    };

    class OverviewPage;

    class ProjectDetailPage final: public app::Page<ProjectDetailParams> {
    public:
        using Page::Page;

        auto build(app::PageContext& ctx) -> std::shared_ptr<scene::NanNode2D> override;
    };

    // ─── 3. 概览页（演示 defer_section 拆解重页面首帧） ───────────────────
    class OverviewPage final: public app::Page<> {
    public:
        auto build(app::PageContext& ctx) -> std::shared_ptr<scene::NanNode2D> override {
            const auto& ui = ctx.ui();
            const auto nav = ctx.navigation();
            auto& store = ctx.store<WorkspaceStore>();
            auto& summary = ui.computed([&] {
                return store.workspace_name.get() + " · 详情访问次数："
                    + std::to_string(store.visited_count.get());
            });

            // 固定高度占位符：避免延迟节挂载时滚动条跳动
            auto metrics_placeholder =
                ui.make<widget::Skeleton>(widget::SkeletonVariant::rectangle)
                    .width(scene::fill)
                    .height(140.0F)
                    .build();

            (void)ctx.defer_section(
                metrics_placeholder,
                [](app::PageContext& section_ctx) -> std::shared_ptr<scene::NanNode2D> {
                    const auto& section_ui = section_ctx.ui();
                    return section_ui.make<widget::Card>()
                        .width(scene::fill)
                        .height(140.0F)
                        .child(
                            section_ui.column(
                                          section_ui.make<widget::Label>("延迟挂载的指标区")
                                              .typography_role(theme::TypographyRole::subtitle),
                                          section_ui.make<widget::Label>(
                                              "此区块通过 PageContext::defer_section 在首帧后原位替换 Skeleton 占位。"
                                          )
                                              .typography_role(theme::TypographyRole::body)
                                              .color_token(theme::ColorToken::muted_foreground)
                                              .text_wrap(theme::TextWrap::wrap)
                                              .width(scene::fill)
                                      )
                                .width(scene::fill)
                                .gap(8.0F)
                        )
                        .build();
                },
                "metrics-panel"
            );

            return ui.scroll_view(
                         ui.padding(
                             foundation::NanInsets::all(24.0F),
                             ui.column(
                                   ui.make<widget::Label>("工作台概览")
                                       .typography_role(theme::TypographyRole::title),
                                   ui.make<widget::Label>(summary)
                                       .typography_role(theme::TypographyRole::caption)
                                       .color_token(theme::ColorToken::muted_foreground),
                                   ui.row(
                                         ui.make<widget::Button>("打开项目 #101 详情")
                                             .tone(theme::ButtonTone::primary)
                                             .on_click([nav] {
                                                 (void)nav.navigate<ProjectDetailPage>(
                                                     ProjectDetailParams {
                                                         .project_id = 101,
                                                         .title = "桌面客户端重构",
                                                     }
                                                 );
                                             }),
                                         ui.make<widget::Button>("打开项目 #204 详情")
                                             .treatment(theme::ButtonTreatment::outlined)
                                             .on_click([nav] {
                                                 (void)nav.navigate<ProjectDetailPage>(
                                                     ProjectDetailParams {
                                                         .project_id = 204,
                                                         .title = "渲染管线优化",
                                                     }
                                                 );
                                             })
                                     )
                                       .gap(10.0F),
                                   metrics_placeholder
                               )
                                 .width(scene::fill)
                                 .max_width(720.0F)
                                 .gap(14.0F)
                         )
                     )
                .width(scene::fill)
                .height(scene::fill)
                .build();
        }
    };

    auto ProjectDetailPage::build(app::PageContext& ctx) -> std::shared_ptr<scene::NanNode2D> {
        const auto& ui = ctx.ui();
        const auto nav = ctx.navigation(); // 回调中按值捕获 nav，绝不捕获 ctx&
        auto& store = ctx.store<WorkspaceStore>();
        store.visited_count.set(store.visited_count.peek() + 1);

        const auto& p = params();
        return ui.padding(
                     foundation::NanInsets::all(24.0F),
                     ui.column(
                           ui.row(
                                 ui.make<widget::Button>("← 返回项目列表")
                                     .treatment(theme::ButtonTreatment::outlined)
                                     .on_click([nav] { (void)nav.navigate<OverviewPage>(); }),
                                 ui.expanded(),
                                 ui.make<widget::Badge>("ID #" + std::to_string(p.project_id))
                                     .tone(theme::BadgeTone::primary)
                             )
                               .width(scene::fill)
                               .cross_alignment(widget::LayoutAlignment::center),
                           ui.make<widget::Card>()
                               .width(scene::fill)
                               .child(
                                   ui.column(
                                         ui.make<widget::Label>(p.title)
                                             .typography_role(theme::TypographyRole::title),
                                         ui.make<widget::Label>(
                                             "此页面继承 app::Page<ProjectDetailParams>，"
                                             "通过 nav.navigate<ProjectDetailPage>(params) 强类型传参进入。"
                                         )
                                             .typography_role(theme::TypographyRole::body)
                                             .color_token(theme::ColorToken::muted_foreground)
                                             .text_wrap(theme::TextWrap::wrap)
                                             .width(scene::fill)
                                     )
                                       .width(scene::fill)
                                       .gap(8.0F)
                               )
                       )
                         .width(scene::fill)
                         .max_width(720.0F)
                         .gap(16.0F)
                 )
            .width(scene::fill)
            .height(scene::fill)
            .build();
    }

    class ActivityPage final: public app::Page<> {
    public:
        auto build(app::PageContext& ctx) -> std::shared_ptr<scene::NanNode2D> override {
            const auto& ui = ctx.ui();
            return ui.padding(
                         foundation::NanInsets::all(24.0F),
                         ui.column(
                               ui.make<widget::Label>("动态日志")
                                   .typography_role(theme::TypographyRole::title),
                               ui.make<widget::Label>("此页面归属「工作区」导航分组。")
                                   .color_token(theme::ColorToken::muted_foreground)
                           )
                             .gap(8.0F)
                     )
                .width(scene::fill)
                .height(scene::fill)
                .build();
        }
    };

    class PreferencesPage final: public app::Page<> {
    public:
        auto build(app::PageContext& ctx) -> std::shared_ptr<scene::NanNode2D> override {
            const auto& ui = ctx.ui();
            auto& store = ctx.store<WorkspaceStore>();
            return ui.padding(
                         foundation::NanInsets::all(24.0F),
                         ui.column(
                               ui.make<widget::Label>("偏好设置")
                                   .typography_role(theme::TypographyRole::title),
                               ui.make<widget::Button>("切换工作区名称")
                                   .treatment(theme::ButtonTreatment::outlined)
                                   .on_click([&store] {
                                       store.workspace_name.set(
                                           store.workspace_name.peek() == "Nandina Studio"
                                               ? "Nandina Release Lab"
                                               : "Nandina Studio"
                                       );
                                   })
                           )
                             .gap(12.0F)
                     )
                .width(scene::fill)
                .height(scene::fill)
                .build();
        }
    };

    // ─── 4. 模块化子路由拆分 ──────────────────────────────────────────────
    auto workspace_routes() -> app::Routes {
        app::Routes routes {};
        routes
            .add<OverviewPage>(app::RouteOptions {
                .address = "workspace/overview",
                .title = "工作台概览",
                .nav_group = "工作区",
            })
            .add<ActivityPage>(app::RouteOptions {
                .address = "workspace/activity",
                .title = "动态日志",
                .nav_group = "工作区",
            })
            .add<ProjectDetailPage>(app::RouteOptions {
                .address = "workspace/project-detail",
                .title = "项目详情",
                .show_in_nav = false, // 需传参，不展示在侧栏
            });
        return routes;
    }

    auto system_routes() -> app::Routes {
        app::Routes routes {};
        routes.add<PreferencesPage>(app::RouteOptions {
            .address = "system/preferences",
            .title = "偏好设置",
            .nav_group = "系统",
        });
        return routes;
    }

    // ─── 5. 自定义窗口：注册合并路由、常驻外壳与耗时观测 ─────────────────
    class AppWindow final: public app::NanWindow {
    public:
        using NanWindow::NanWindow;

    protected:
        void on_setup() override {
            app::Routes routes;
            routes.add(workspace_routes());
            routes.add(system_routes());

            auto& router = use_routes(std::move(routes));
            router.set_page_timing_sink([](const app::PageTimingEvent& event) {
                log::info("{}", app::format_page_timing(event));
            });

            set_shell([](app::ShellContext& shell) {
                const auto& ui = shell.ui();
                const auto nav = shell.navigation();
                auto& current_page = shell.current_page();

                auto sidebar_col = ui.column().width(scene::fill).gap(6.0F).build();
                for (const auto& section: shell.routes().nav_sections()) {
                    if (!section.group.empty()) {
                        sidebar_col->add(
                            ui.make<widget::Label>(std::string(section.group))
                                .typography_role(theme::TypographyRole::caption)
                                .color_token(theme::ColorToken::muted_foreground)
                                .build()
                        );
                    }
                    for (const auto* entry: section.entries) {
                        const auto target_key = entry->page_key;
                        auto btn =
                            ui.make<widget::Button>(entry->options.title)
                                .width(scene::fill)
                                .text_align(theme::TextAlign::start)
                                .on_click([nav, target_key] {
                                    (void)nav.navigate_to(target_key);
                                })
                                .build();
                        auto& treatment = ui.computed([&current_page, target_key] {
                            return current_page.get() == target_key
                                ? theme::ButtonTreatment::tonal
                                : theme::ButtonTreatment::ghost;
                        });
                        ui.bind(btn, &widget::Button::set_treatment, treatment);
                        sidebar_col->add(std::move(btn));
                    }
                    sidebar_col->add(ui.make<widget::Divider>().width(scene::fill).build());
                }

                auto sidebar =
                    ui.surface(
                          ui.padding(foundation::NanInsets::all(12.0F), sidebar_col)
                              .width(scene::fill)
                              .height(scene::fill)
                      )
                        .width(200.0F)
                        .height(scene::fill)
                        .configure([](widget::Surface& s) {
                            s.set_padding(foundation::NanInsets::all(0.0F));
                            s.set_box_style(theme::BoxStyle {
                                .fill = theme::ThemeColor::token(theme::ColorToken::muted),
                                .border = theme::ThemeColor::token(theme::ColorToken::border),
                                .border_width =
                                    theme::ThemeScalar::token(theme::ScalarToken::border_thin),
                                .radius = theme::ThemeScalar::literal(0.0F),
                            });
                        });

                return ui.row(sidebar, ui.expanded(shell.outlet()))
                    .width(scene::fill)
                    .height(scene::fill)
                    .build();
            });

            (void)router.start<OverviewPage>();
        }
    };
} // namespace

auto main() -> int {
    using namespace nandina;

    app::NanApplication application {app::NanApplicationConfig::for_process(
        "com.example.nandina.guide05"
    )};
    (void)application.use_store<WorkspaceStore>();

    AppWindow window {
        application,
        app::WindowConfig {
            .title = "Guide 05 · 多页面应用与状态分层",
            .width = 960,
            .height = 640,
        },
    };
    return application.run(window);
}
