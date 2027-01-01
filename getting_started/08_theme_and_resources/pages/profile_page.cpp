#include "pages/profile_page.hpp"

#include "app_store.hpp"
#include "pages/login_page.hpp"
#include "pages/user_detail_page.hpp"

#include <nandina/resource/resource.hpp>
#include <nandina/widget/controls.hpp>

#include <string>

namespace account_portal {
    using namespace nandina;

    auto ProfilePage::build(app::PageContext& context) -> widget::View {
        const auto ui = context.ui();
        const auto nav = context.navigation();
        auto& store = context.store<AppStore>();

        // 路由守卫与重定向：未登录时立即提交异步导航跳转到 LoginPage，
        // 并把当前页面键作为 redirect_to 传过去，登录成功后自动回跳。
        if (!store.logged_in.peek()) {
            (void)nav.navigate<LoginPage>(LoginParams{
                .reason = "个人信息页需要登录后才能查看，已自动重定向到登录页。",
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

        const auto profile = store.profile_snapshot();
        const auto mono_font = resource::ResourceKey(std::string(kDemoMonoFontFamily));

        // 用户头像：由本地挂载的 assets/ 目录加载，alice 与 bob 显示不同图片。
        auto avatar_frame =
            ui.surface()
                .width(72)
                .height(72)
                .configure([](widget::Surface& box) {
                    box.set_padding(foundation::NanInsets::all(0.0F));
                    box.set_box_style(theme::BoxStyle{
                        .fill = theme::ThemeColor::token(theme::ColorToken::muted),
                        .border = theme::ThemeColor::token(theme::ColorToken::border),
                        .border_width = theme::ThemeScalar::token(theme::ScalarToken::border_thin),
                        .radius = theme::ThemeScalar::token(theme::ScalarToken::radius_md),
                    });
                })
                .child(
                    ui.make<widget::Image>()
                        .source(store.current_avatar)
                        .image_scale(widget::ImageScale::cover)
                        .width(scene::fill)
                        .height(scene::fill)
                );

        auto header_row = ui.row(
                                std::move(avatar_frame),
                                ui.column(
                                      ui.row(
                                            ui.make<widget::Label>(profile.display_name)
                                                .typography_role(theme::TypographyRole::title),
                                            ui.make<widget::Badge>(profile.role)
                                                .tone(theme::BadgeTone::primary)
                                      )
                                          .gap(10)
                                          .cross_alignment(widget::LayoutAlignment::center),
                                      // 使用注册的本地等宽字体展示账号标识与邮箱
                                      ui.make<widget::Label>(
                                            "@" + profile.username + "  ·  " + profile.email
                                      )
                                          .typography_role(theme::TypographyRole::caption)
                                          .font_family(mono_font),
                                      ui.make<widget::Label>("avatar: " + profile.avatar_uri)
                                          .typography_role(theme::TypographyRole::caption)
                                          .font_family(mono_font)
                                )
                                    .gap(4)
                            )
                              .width(scene::fill)
                              .gap(14)
                              .cross_alignment(widget::LayoutAlignment::center);

        auto profile_actions = ui.row(
                                     ui.make<widget::Button>("查看权限详情（带参路由）")
                                         .tone(theme::ButtonTone::primary)
                                         .on_click([nav, profile] {
                                             (void)nav.navigate<UserDetailPage>(UserDetailParams{
                                                 .section = "permissions",
                                                 .username = profile.username,
                                                 .role = profile.role,
                                             });
                                         }),
                                     ui.make<widget::Button>("查看安全摘要（带参路由）")
                                         .treatment(theme::ButtonTreatment::outlined)
                                         .on_click([nav, profile] {
                                             (void)nav.navigate<UserDetailPage>(UserDetailParams{
                                                 .section = "security",
                                                 .username = profile.username,
                                                 .role = profile.role,
                                             });
                                         }),
                                     ui.expanded(),
                                     ui.make<widget::Button>("退出登录")
                                         .tone(theme::ButtonTone::danger)
                                         .treatment(theme::ButtonTreatment::outlined)
                                         .on_click([&store, nav] {
                                             store.sign_out();
                                             (void)nav.navigate<LoginPage>(LoginParams{
                                                 .reason = "已安全退出账号，如需查看个人信息请重新登录。",
                                             });
                                         })
                                 )
                                   .width(scene::fill)
                                   .gap(10)
                                   .cross_alignment(widget::LayoutAlignment::center);

        auto summary_card = ui.make<widget::Card>()
                                .width(scene::fill)
                                .child(
                                    ui.column(
                                          header_row,
                                          ui.make<widget::Divider>().width(scene::fill),
                                          ui.make<widget::Label>(profile.bio)
                                              .width(scene::fill)
                                              .text_wrap(theme::TextWrap::wrap),
                                          profile_actions
                                    )
                                        .width(scene::fill)
                                        .gap(14)
                                );

        // 渐进加载策略：下半区“最近活动”先挂固定高度骨架占位，首帧立即可见；
        // 下一帧由 NanRouter 自动原位替换成真实内容。若离开页面，排队任务自动丢弃。
        auto activity_placeholder = ui.make<widget::Card>()
                                        .width(scene::fill)
                                        .height(168)
                                        .child(
                                            ui.column(
                                                  ui.make<widget::Label>("正在加载最近活动...")
                                                      .typography_role(theme::TypographyRole::caption),
                                                  ui.make<widget::Skeleton>(
                                                        widget::SkeletonVariant::text,
                                                        3
                                                  )
                                                      .width(scene::fill)
                                            )
                                                .width(scene::fill)
                                                .gap(10)
                                        )
                                        .build();

        auto activity_section = std::static_pointer_cast<scene::NanControl>(
            context.defer_section(
                std::move(activity_placeholder),
                [activities = profile.recent_activities,
                 login_times = store.login_count.peek()](app::PageContext& deferred_ctx) {
                    const auto section_ui = deferred_ctx.ui();
                    auto list = section_ui.column().width(scene::fill).gap(8);
                    list.children(
                        section_ui.make<widget::Label>(
                                      "最近活动（累计登录 " + std::to_string(login_times) + " 次）"
                        )
                            .typography_role(theme::TypographyRole::subtitle)
                    );
                    for (const auto& item : activities) {
                        list.children(
                            section_ui.make<widget::Label>("• " + item)
                                .width(scene::fill)
                                .text_wrap(theme::TextWrap::wrap)
                        );
                    }
                    return section_ui.make<widget::Card>()
                        .width(scene::fill)
                        .child(list)
                        .build();
                },
                "profile.activity"
            )
        );

        auto content = ui.column(summary_card, activity_section)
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
