#include "pages/home_page.hpp"

#include "app_store.hpp"
#include "pages/login_page.hpp"
#include "pages/profile_page.hpp"

#include <nandina/widget/controls.hpp>

#include <string>

namespace account_portal {
    using namespace nandina;

    auto HomePage::build(app::PageContext& context) -> widget::View {
        const auto ui = context.ui();
        const auto nav = context.navigation();
        auto& store = context.store<AppStore>();

        auto& status_title = ui.computed([&store] {
            return store.logged_in.get()
                       ? ("欢迎回来，" + store.display_name.get())
                       : std::string("当前处于访客模式");
        });

        auto& status_desc = ui.computed([&store] {
            if (store.logged_in.get()) {
                return "当前身份：" + store.current_role.get() + "（累计登录 "
                    + std::to_string(store.login_count.get())
                    + " 次）。你现在可以直接进入个人信息页与带参详情页。";
            }
            return std::string(
                "试试直接点击“查看个人信息”或左侧“个人信息”菜单：受保护路由会拦截未登录访问，"
                "自动重定向到登录页，并在登录成功后把你带回目标页面。"
            );
        });

        auto& badge_text = ui.computed([&store] {
            return store.logged_in.get() ? std::string("已登录") : std::string("未登录");
        });

        auto& badge_tone = ui.computed([&store] {
            return store.logged_in.get() ? theme::BadgeTone::success : theme::BadgeTone::warning;
        });

        auto status_header = ui.row(
                                   ui.make<widget::Label>()
                                       .text(status_title)
                                       .typography_role(theme::TypographyRole::title),
                                   ui.expanded(),
                                   ui.make<widget::Badge>()
                                       .text(badge_text)
                                       .tone(badge_tone)
                               )
                                 .width(scene::fill)
                                 .cross_alignment(widget::LayoutAlignment::center);

        auto status_card = ui.make<widget::Card>()
                               .width(scene::fill)
                               .child(
                                   ui.column(
                                         status_header,
                                         ui.make<widget::Label>()
                                             .text(status_desc)
                                             .width(scene::fill)
                                             .text_wrap(theme::TextWrap::wrap),
                                         ui.row(
                                               ui.make<widget::Button>("查看个人信息")
                                                   .tone(theme::ButtonTone::primary)
                                                   .on_click([nav] {
                                                       (void)nav.navigate<ProfilePage>();
                                                   }),
                                               ui.make<widget::Button>("前往登录页")
                                                   .treatment(theme::ButtonTreatment::outlined)
                                                   .disabled(store.logged_in)
                                                   .on_click([nav] {
                                                       (void)nav.navigate<LoginPage>();
                                                   })
                                         )
                                             .gap(12)
                                   )
                                       .width(scene::fill)
                                       .gap(14)
                               );

        auto guide_card = ui.make<widget::Card>()
                              .width(scene::fill)
                              .child(
                                  ui.column(
                                        ui.make<widget::Label>("本示例演示的路由核心能力")
                                            .typography_role(theme::TypographyRole::subtitle),
                                        ui.make<widget::Label>(
                                              "1. 模块化路由表：public 路由与 account 子路由经 Routes::add() 合并并分组。\n"
                                              "2. 常驻外壳与状态联动：左侧边栏由 shell.routes().nav_sections() 生成，并订阅 shell.current_page() 高亮。\n"
                                              "3. 路由守卫与重定向：未登录访问 ProfilePage 会重定向至 LoginPage，登录完成后自动回跳。\n"
                                              "4. 强类型参数路由：UserDetailPage 不可默认构造，只能通过 navigate<UserDetailPage>(params) 进入。\n"
                                              "5. 渐进分帧加载：ProfilePage 的最近活动区块通过 PageContext::defer_section() 延后挂载。"
                                        )
                                            .width(scene::fill)
                                            .text_wrap(theme::TextWrap::wrap)
                                  )
                                      .width(scene::fill)
                                      .gap(10)
                              );

        auto content = ui.column(status_card, guide_card)
                           .width(scene::fill)
                           .max_width(720)
                           .gap(16);

        return ui.scroll_view(
                     ui.padding(foundation::NanInsets::all(24), content)
                 )
            .width(scene::fill)
            .height(scene::fill)
            .build();
    }

} // namespace account_portal
