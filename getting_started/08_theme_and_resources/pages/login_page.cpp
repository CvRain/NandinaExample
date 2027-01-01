#include "pages/login_page.hpp"

#include "app_store.hpp"
#include "pages/profile_page.hpp"

#include <nandina/foundation/nan_logger.hpp>
#include <nandina/widget/controls.hpp>

#include <string>
#include <string_view>

namespace account_portal {
    using namespace nandina;

    auto LoginPage::build(app::PageContext& context) -> widget::View {
        const auto ui = context.ui();
        const auto nav = context.navigation();
        auto& store = context.store<AppStore>();

        // 页面级局部状态：表单草稿与报错提示归当前页面的 ReactiveScope 持有，离开页面自动销毁。
        auto& username = ui.signal<std::string>("alice");
        auto& password = ui.signal<std::string>("");
        auto& error_message = ui.signal<std::string>("");
        auto& has_error = ui.computed([&error_message] {
            return !error_message.get().empty();
        });

        const auto redirect_target = params().redirect_to;

        auto submit_login = [&store, &username, &password, &error_message, nav, redirect_target] {
            if (!store.sign_in(username.peek(), password.peek())) {
                error_message.set("登录失败：请输入非空用户名，并将密码设为 123456（演示账号）。");
                return;
            }
            error_message.set("");

            // 若由受保护路由重定向而来，则使用运行时 PageKey 跳回目标页；否则进入个人主页。
            if (redirect_target.valid()) {
                if (const auto result = nav.navigate_to(redirect_target); !result) {
                    log::warn("Redirect target failed: {}", app::describe(result.error()));
                    (void)nav.navigate<ProfilePage>();
                }
                return;
            }
            (void)nav.navigate<ProfilePage>();
        };

        auto form_items = ui.column().width(scene::fill).gap(14);
        form_items.children(
            ui.make<widget::Label>("账号登录").typography_role(theme::TypographyRole::title),
            ui.make<widget::Label>("演示账号：alice 或 bob，密码统一为 123456。")
                .typography_role(theme::TypographyRole::caption)
        );

        if (!params().reason.empty()) {
            form_items.children(
                ui.make<widget::Alert>(
                      theme::AlertTone::warning,
                      "访问提示",
                      params().reason
                )
                    .width(scene::fill)
            );
        }

        auto username_field = ui.make<widget::TextField>(username.peek(), "输入用户名（如 alice）")
                                  .width(scene::fill)
                                  .value(username)
                                  .on_change([&username, &error_message](std::string_view text) {
                                      username.set(std::string(text));
                                      error_message.set("");
                                  });

        auto password_field = ui.make<widget::TextField>(password.peek(), "输入密码（123456）")
                                  .width(scene::fill)
                                  .value(password)
                                  .input_purpose(scene::TextInputPurpose::password)
                                  .on_change([&password, &error_message](std::string_view text) {
                                      password.set(std::string(text));
                                      error_message.set("");
                                  })
                                  .on_submit([submit_login](std::string_view) {
                                      submit_login();
                                  });

        auto error_region = ui.when(has_error, [&error_message](widget::BuildContext branch_ui) {
            return branch_ui.make<widget::Alert>(
                                theme::AlertTone::error,
                                "认证未通过",
                                error_message.peek()
            )
                .width(scene::fill);
        });

        auto actions = ui.row(
                             ui.make<widget::Button>("立即登录")
                                 .tone(theme::ButtonTone::primary)
                                 .on_click(submit_login),
                             ui.make<widget::Button>("填充 alice")
                                 .treatment(theme::ButtonTreatment::outlined)
                                 .on_click([&username, &password, &error_message] {
                                     username.set("alice");
                                     password.set("123456");
                                     error_message.set("");
                                 }),
                             ui.make<widget::Button>("填充 bob")
                                 .treatment(theme::ButtonTreatment::outlined)
                                 .on_click([&username, &password, &error_message] {
                                     username.set("bob");
                                     password.set("123456");
                                     error_message.set("");
                                 })
                         )
                           .gap(10);

        form_items.children(
            ui.column(
                  ui.make<widget::Label>("用户名").typography_role(theme::TypographyRole::caption),
                  username_field
            )
                .width(scene::fill)
                .gap(6),
            ui.column(
                  ui.make<widget::Label>("密码").typography_role(theme::TypographyRole::caption),
                  password_field
            )
                .width(scene::fill)
                .gap(6),
            error_region,
            actions
        );

        auto card = ui.make<widget::Card>()
                        .width(scene::fill)
                        .max_width(460)
                        .child(form_items);

        return ui.center(
                     ui.padding(foundation::NanInsets::all(24), card)
                 )
            .width(scene::fill)
            .height(scene::fill)
            .build();
    }

} // namespace account_portal
