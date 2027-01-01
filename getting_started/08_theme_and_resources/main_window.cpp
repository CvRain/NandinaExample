#include "main_window.hpp"

#include "pages/home_page.hpp"
#include "pages/login_page.hpp"
#include "routes.hpp"

#include <nandina/foundation/nan_logger.hpp>
#include <nandina/widget/controls.hpp>

#include <stdexcept>
#include <string>
#include <utility>

namespace account_portal {
    using namespace nandina;

    MainWindow::MainWindow(
        app::NanApplication &app,
        AppStore &store,
        const app::WindowConfig &config
    )
        : NanWindow(app, config),
          store_(store) {
    }

    void MainWindow::on_setup() {
        // 严格顺序：1) 注册并校验路由表 -> 2) 安装常驻外壳 -> 3) 启动初始页面
        auto &router = use_routes(build_app_routes());

        set_shell([this](app::ShellContext &shell) {
            return build_shell(shell);
        });

        if (!router.start<HomePage>()) {
            throw std::runtime_error("08_theme_and_resources: failed to start HomePage");
        }
    }

    auto MainWindow::build_shell(app::ShellContext &shell) -> widget::View {
        const auto ui = shell.ui();
        const auto nav = shell.navigation();
        const auto &routes = shell.routes();
        auto &current_page = shell.current_page();

        // 1. 左侧常驻导航栏：从 shell.routes().nav_sections() 按声明顺序分组生成
        auto nav_list = ui.column().width(scene::fill).gap(6);
        for (const auto &section: routes.nav_sections()) {
            if (!section.group.empty()) {
                nav_list.children(
                    ui.padding(
                        foundation::NanInsets(8.0F, 8.0F, 10.0F, 2.0F),
                        ui.make<widget::Label>(std::string(section.group))
                        .typography_role(theme::TypographyRole::caption)
                    )
                );
            }

            for (const auto *entry: section.entries) {
                const auto target_key = entry->page_key;
                auto &item_tone = ui.computed([&current_page, target_key] {
                    return current_page.get() == target_key
                               ? theme::ButtonTone::primary
                               : theme::ButtonTone::secondary;
                });
                auto &item_treatment = ui.computed([&current_page, target_key] {
                    return current_page.get() == target_key
                               ? theme::ButtonTreatment::filled
                               : theme::ButtonTreatment::ghost;
                });

                nav_list.children(
                    ui.make<widget::Button>(entry->options.title)
                    .width(scene::fill)
                    .text_align(theme::TextAlign::start)
                    .tone(item_tone)
                    .treatment(item_treatment)
                    .on_click([nav, target_key] {
                        if (const auto res = nav.navigate_to(target_key); !res) {
                            log::warn("Navigation failed: {}", app::describe(res.error()));
                        }
                    })
                );
            }
        }

        // 2. 侧边栏底部会话状态区：直接订阅应用级 AppStore
        auto &session_label = ui.computed([&store = store_] {
            return store.logged_in.get()
                       ? (store.display_name.get() + " (" + store.current_role.get() + ")")
                       : std::string("未登录（访客）");
        });
        auto &not_logged_in = ui.computed([&store = store_] {
            return !store.logged_in.get();
        });

        // 3. 主题族选择与亮暗切换（NanApplication 默认已注册全部内置主题族）
        auto &theme_state = ui.theme_state();
        auto &themes = ui.theme_manager();

        const auto families = themes.catalog().paired_families();
        std::vector<std::string> family_labels;
        family_labels.reserve(families.size());
        for (const auto &family: families) {
            family_labels.push_back(family.display_name);
        }

        auto &active_family_index = ui.computed([&theme_state, families]() -> int {
            const auto active = theme_state.active_family();
            if (!active) {
                return -1;
            }
            for (std::size_t i = 0; i < families.size(); ++i) {
                if (families[i].id == *active) {
                    return static_cast<int>(i);
                }
            }
            return -1;
        });

        auto family_select = ui.make<widget::Select>(family_labels)
                .width(scene::fill)
                .configure([&themes, families](widget::Select &select) {
                    select.set_on_change([&themes, families](const int idx) {
                        if (idx >= 0 && idx < static_cast<int>(families.size())) {
                            (void)themes.select_family(families[idx].id);
                        }
                    });
                })
                .build();
        ui.bind(family_select, &widget::Select::set_selected_index, active_family_index);

        auto &dark_now = ui.computed([&theme_state]() {
            return theme_state.is_dark();
        });

        auto light_dark_switch = ui.make<widget::Switch>("暗色模式")
                .checked(dark_now)
                .on_change([&themes](const bool dark) {
                    (void)themes.set_appearance_preference(
                        dark ? theme::ThemePreference::dark : theme::ThemePreference::light
                    );
                });

        auto session_row = ui.row(
                    ui.when(store_.logged_in, [this](widget::BuildContext branch_ui) {
                        return branch_ui.make<widget::Image>()
                            .source(store_.current_avatar)
                            .image_scale(widget::ImageScale::cover)
                            .width(28)
                            .height(28);
                    }),
                    ui.expanded(
                        ui.make<widget::Label>()
                            .text(session_label)
                            .width(scene::fill)
                            .typography_role(theme::TypographyRole::caption)
                    )
                )
                .width(scene::fill)
                .gap(8)
                .cross_alignment(widget::LayoutAlignment::center);

        auto sidebar_footer = ui.column(
                    ui.make<widget::Divider>().width(scene::fill),

                    session_row,

                    family_select,
                    light_dark_switch,

                    ui.make<widget::Button>("退出登录")
                    .width(scene::fill)
                    .treatment(theme::ButtonTreatment::outlined)
                    .disabled(not_logged_in)
                    .on_click([&store = store_, nav] {
                        store.sign_out();
                        (void)nav.navigate<LoginPage>(LoginParams{
                            .reason = "已通过侧边栏退出当前会话。",
                        });
                    })
                )
                .width(scene::fill)
                .gap(8);

        auto sidebar = ui.padding(
                    foundation::NanInsets::all(14.0F),
                    ui.column(
                        ui.make<widget::Label>("Account Portal")
                        .typography_role(theme::TypographyRole::subtitle),
                        ui.make<widget::Label>("第 8 章 · 主题、字体与资源")
                        .typography_role(theme::TypographyRole::caption),
                        ui.make<widget::Divider>().width(scene::fill),
                        ui.expanded(
                            ui.scroll_view(nav_list)
                            .width(scene::fill)
                            .height(scene::fill)
                        ),
                        sidebar_footer
                    )
                    .width(scene::fill)
                    .height(scene::fill)
                    .gap(10)
                )
                .width(220)
                .height(scene::fill);

        // 3. 顶部路由状态栏：实时读取当前路由条目（title 与 address）
        auto &current_title = ui.computed([&routes, &current_page] {
            if (const auto *entry = routes.find(current_page.get()); entry != nullptr) {
                return entry->options.title;
            }
            return std::string("未选择页面");
        });
        auto &current_address = ui.computed([&routes, &current_page] {
            if (const auto *entry = routes.find(current_page.get()); entry != nullptr) {
                return "route://" + entry->options.address;
            }
            return std::string("route://-");
        });

        auto top_bar = ui.padding(
                    foundation::NanInsets::symmetric(24.0F, 12.0F),
                    ui.row(
                        ui.make<widget::Label>()
                        .text(current_title)
                        .typography_role(theme::TypographyRole::subtitle),
                        ui.expanded(),
                        ui.make<widget::Badge>()
                        .text(current_address)
                        .tone(theme::BadgeTone::neutral)
                    )
                    .width(scene::fill)
                    .cross_alignment(widget::LayoutAlignment::center)
                )
                .width(scene::fill);

        // 4. 右侧主内容区：顶栏 + RouterOutlet 承载当前活跃页面
        auto main_area = ui.column(
                    top_bar,
                    ui.make<widget::Divider>().width(scene::fill),
                    ui.expanded(shell.outlet())
                )
                .width(scene::fill)
                .height(scene::fill);

        return ui.row(
                    sidebar,
                    ui.make<widget::Divider>()
                    .orientation(widget::LayoutAxis::vertical)
                    .height(scene::fill),
                    ui.expanded(main_area)
                )
                .width(scene::fill)
                .height(scene::fill)
                .build();
    }
} // namespace account_portal
