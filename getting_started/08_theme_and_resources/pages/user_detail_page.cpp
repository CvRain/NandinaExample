#include "pages/user_detail_page.hpp"

#include "app_store.hpp"
#include "pages/login_page.hpp"
#include "pages/profile_page.hpp"

#include <nandina/resource/resource.hpp>
#include <nandina/widget/controls.hpp>

#include <string>
#include <utility>

namespace account_portal {
    using namespace nandina;

    UserDetailPage::UserDetailPage(UserDetailParams params)
        : Page<UserDetailParams>(std::move(params)) {}

    auto UserDetailPage::build(app::PageContext& context) -> widget::View {
        const auto ui = context.ui();
        const auto nav = context.navigation();
        auto& store = context.store<AppStore>();

        if (!store.logged_in.peek()) {
            (void)nav.navigate<LoginPage>(LoginParams{
                .reason = "会话已失效，请重新登录。",
                .redirect_to = app::page_key<ProfilePage>(),
            });
            return ui.center(
                         ui.make<widget::Label>("正在重定向到登录页...")
                             .typography_role(theme::TypographyRole::caption)
                     )
                .width(scene::fill)
                .height(scene::fill)
                .build();
        }

        const auto& p = params();
        const auto profile = store.profile_snapshot();
        const bool is_permissions = (p.section == "permissions");
        const auto mono_font = resource::ResourceKey(std::string(kDemoMonoFontFamily));

        auto detail_list = ui.column().width(scene::fill).gap(8);
        if (is_permissions) {
            detail_list.children(
                ui.make<widget::Label>("已授予的能力清单")
                    .typography_role(theme::TypographyRole::subtitle)
            );
            for (const auto& perm : profile.permissions) {
                detail_list.children(
                    ui.make<widget::Label>("• " + perm)
                        .width(scene::fill)
                        .text_wrap(theme::TextWrap::wrap)
                        .font_family(mono_font)
                );
            }
        } else {
            detail_list.children(
                ui.make<widget::Label>("会话与安全摘要")
                    .typography_role(theme::TypographyRole::subtitle),
                ui.make<widget::Label>("• 账号名：@" + p.username).width(scene::fill),
                ui.make<widget::Label>("• 角色权限：" + p.role).width(scene::fill),
                ui.make<widget::Label>("• 认证方式：本地演示会话（AppStore 跨页托管）")
                    .width(scene::fill),
                ui.make<widget::Label>("• 路由类型：强类型参数页（show_in_nav = false，不可默认构造）")
                    .width(scene::fill)
            );
        }

        auto card = ui.make<widget::Card>()
                        .width(scene::fill)
                        .child(
                            ui.column(
                                  ui.row(
                                        ui.make<widget::Label>(
                                              is_permissions ? "账号详情 · 权限清单" : "账号详情 · 安全摘要"
                                        )
                                            .typography_role(theme::TypographyRole::title),
                                        ui.expanded(),
                                        ui.make<widget::Badge>("section=" + p.section)
                                            .tone(theme::BadgeTone::info)
                                  )
                                      .width(scene::fill)
                                      .cross_alignment(widget::LayoutAlignment::center),
                                  ui.make<widget::Label>(
                                        "通过 UserDetailParams 传入：username=" + p.username
                                        + "，role=" + p.role
                                  )
                                      .typography_role(theme::TypographyRole::caption)
                                      .font_family(mono_font),
                                  ui.make<widget::Divider>().width(scene::fill),
                                  detail_list,
                                  ui.row(
                                        ui.make<widget::Button>("返回个人信息")
                                            .tone(theme::ButtonTone::primary)
                                            .on_click([nav] {
                                                (void)nav.navigate<ProfilePage>();
                                            }),
                                        ui.make<widget::Button>(
                                              is_permissions ? "切换到安全摘要" : "切换到权限清单"
                                        )
                                            .treatment(theme::ButtonTreatment::outlined)
                                            .on_click([nav, is_permissions, p] {
                                                (void)nav.navigate<UserDetailPage>(UserDetailParams{
                                                    .section = is_permissions ? "security"
                                                                              : "permissions",
                                                    .username = p.username,
                                                    .role = p.role,
                                                });
                                            })
                                  )
                                      .gap(12)
                            )
                                .width(scene::fill)
                                .gap(14)
                        );

        auto content = ui.column(card).width(scene::fill).max_width(720);
        return ui.scroll_view(
                     ui.padding(foundation::NanInsets::all(24), content)
                 )
            .width(scene::fill)
            .height(scene::fill)
            .build();
    }

} // namespace account_portal
