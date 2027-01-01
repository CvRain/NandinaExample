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
                                        ui.make<widget::Label>("本示例演示的主题、图片与字体能力")
                                            .typography_role(theme::TypographyRole::subtitle),
                                        ui.make<widget::Label>(
                                              "1. 亮暗外观与内置主题族：侧边栏通过 ThemeManager 实时切换亮/暗外观与 4 套内置主题族。\n"
                                              "2. 本地目录资源挂载：启动时调用 app.mount_directory(assets_dir, \"assets\") 暴露 res://assets/... 资源。\n"
                                              "3. 用户差异化图片头像：分别使用 alice 与 bob 登录（密码 123456），查看各自不同的本地图片头像。\n"
                                              "4. 本地自定义字体族：注册 assets/fonts/jetbrains-mono-regular.ttf，在账号标识与权限清单中局部生效，中文自动回退系统字体。"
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
