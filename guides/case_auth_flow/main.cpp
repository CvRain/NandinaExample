#include <nandina/app/nan_application.hpp>
#include <nandina/app/nan_router.hpp>
#include <nandina/app/nan_window.hpp>
#include <nandina/reactive/reactive.hpp>
#include <nandina/widget/alert.hpp>
#include <nandina/widget/badge.hpp>
#include <nandina/widget/button.hpp>
#include <nandina/widget/card.hpp>
#include <nandina/widget/checkbox.hpp>
#include <nandina/widget/controls.hpp>
#include <nandina/widget/label.hpp>
#include <nandina/widget/spinner.hpp>
#include <nandina/widget/tabs.hpp>
#include <nandina/widget/text_field.hpp>

#include <chrono>
#include <exception>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace
{
    using namespace nandina;

    // ─── 1. 跨页会话状态（只存非敏感账号信息，不存明文密码） ─────────────
    class AuthStore final: public app::NanStore {
    public:
        explicit AuthStore(reactive::Graph& graph):
            logged_in(graph, false),
            email(graph, ""),
            display_name(graph, "") {}

        void set_session(std::string user_email, std::string name) {
            email.set(std::move(user_email));
            display_name.set(std::move(name));
            logged_in.set(true);
        }

        void sign_out() {
            logged_in.set(false);
            email.set("");
            display_name.set("");
        }

        reactive::Signal<bool> logged_in;
        reactive::Signal<std::string> email;
        reactive::Signal<std::string> display_name;
    };

    auto check_email(std::string_view v) -> std::string {
        const auto at = v.find('@');
        const auto dot = v.find('.', at == std::string_view::npos ? 0 : at);
        if (v.empty()) {
            return "请输入邮箱";
        }
        if (at == std::string_view::npos || dot == std::string_view::npos || at == 0
            || dot + 1 >= v.size())
        {
            return "请输入有效邮箱（如 demo@nandina.dev）";
        }
        return {};
    }

    class DashboardPage;

    // ─── 2. 登录 / 注册卡片页 ──────────────────────────────────────────────
    class AuthPage final: public app::Page<> {
    public:
        auto build(app::PageContext& ctx) -> std::shared_ptr<scene::NanNode2D> override;
    };

    // ─── 3. 登录成功后的工作区首页 ─────────────────────────────────────────
    class DashboardPage final: public app::Page<> {
    public:
        auto build(app::PageContext& ctx) -> std::shared_ptr<scene::NanNode2D> override {
            const auto& ui = ctx.ui();
            const auto nav = ctx.navigation();
            auto& auth = ctx.store<AuthStore>();

            auto& welcome = ui.computed([&] {
                return "欢迎回来，" + auth.display_name.get() + "（" + auth.email.get() + "）";
            });

            return ui.center(
                         ui.make<widget::Card>()
                             .width(scene::fill)
                             .max_width(480.0F)
                             .child(
                                 ui.column(
                                       ui.make<widget::Badge>("已登录")
                                           .tone(theme::BadgeTone::success),
                                       ui.make<widget::Label>("工作区首页")
                                           .typography_role(theme::TypographyRole::title),
                                       ui.make<widget::Label>(welcome)
                                           .typography_role(theme::TypographyRole::body)
                                           .color_token(theme::ColorToken::muted_foreground)
                                           .text_wrap(theme::TextWrap::wrap)
                                           .width(scene::fill),
                                       ui.row(
                                             ui.expanded(),
                                             ui.make<widget::Button>("退出登录")
                                                 .tone(theme::ButtonTone::danger)
                                                 .treatment(theme::ButtonTreatment::outlined)
                                                 .on_click([&auth, nav] {
                                                     auth.sign_out();
                                                     (void)nav.navigate<AuthPage>();
                                                 })
                                         )
                                           .width(scene::fill)
                                   )
                                     .width(scene::fill)
                                     .gap(14.0F)
                             )
                     )
                .width(scene::fill)
                .height(scene::fill)
                .build();
        }
    };

    auto AuthPage::build(app::PageContext& ctx) -> std::shared_ptr<scene::NanNode2D> {
        const auto& ui = ctx.ui();
        const auto nav = ctx.navigation(); // 回调中按值捕获 nav，绝不捕获 ctx&
        auto& auth = ctx.store<AuthStore>();
        auto& async = ctx.async_scope();

        auto& mode = ui.signal<int>(0); // 0 = 登录, 1 = 注册
        auto& email = ui.signal<std::string>("demo@nandina.dev");
        auto& password = ui.signal<std::string>("12345678");
        auto& confirm_pwd = ui.signal<std::string>("");
        auto& agreed = ui.signal<bool>(true);
        auto& touched = ui.signal<bool>(false);
        auto& submitting = ui.signal<bool>(false);
        auto& server_error = ui.signal<std::string>("");

        auto& is_register = ui.computed([&] { return mode.get() == 1; });
        auto& email_err = ui.computed([&] {
            return touched.get() ? check_email(email.get()) : std::string {};
        });
        auto& pwd_err = ui.computed([&] {
            if (!touched.get()) {
                return std::string {};
            }
            return password.get().size() < 6 ? std::string {"密码至少需要 6 位"} : std::string {};
        });
        auto& confirm_err = ui.computed([&] {
            if (!touched.get() || !is_register.get()) {
                return std::string {};
            }
            return confirm_pwd.get() != password.get() ? std::string {"两次输入的密码不一致"}
                                                       : std::string {};
        });
        auto& has_server_error = ui.computed([&] { return !server_error.get().empty(); });
        auto& submit_label = ui.computed([&] {
            if (submitting.get()) {
                return is_register.get() ? std::string {"正在创建账号…"} : std::string {"正在登录…"};
            }
            return is_register.get() ? std::string {"创建账号"} : std::string {"立即登录"};
        });

        auto email_field = ui.make<widget::TextField>(email, "name@example.com")
                               .width(scene::fill)
                               .configure([](widget::TextField& f) {
                                   f.set_input_purpose(scene::TextInputPurpose::email);
                               })
                               .build();
        auto pwd_field = ui.make<widget::TextField>(password, "请输入密码")
                             .width(scene::fill)
                             .configure([](widget::TextField& f) {
                                 f.set_input_purpose(scene::TextInputPurpose::password);
                             })
                             .build();
        auto confirm_field = ui.make<widget::TextField>(confirm_pwd, "再次输入密码")
                                 .width(scene::fill)
                                 .configure([](widget::TextField& f) {
                                     f.set_input_purpose(scene::TextInputPurpose::password);
                                 })
                                 .build();

        ui.bind(
            email_field,
            &widget::TextField::set_invalid,
            ui.computed([&] { return !email_err.get().empty(); })
        );
        ui.bind(
            pwd_field,
            &widget::TextField::set_invalid,
            ui.computed([&] { return !pwd_err.get().empty(); })
        );
        ui.bind(
            confirm_field,
            &widget::TextField::set_invalid,
            ui.computed([&] { return !confirm_err.get().empty(); })
        );

        auto submit = [&,
                       nav,
                       weak_email = std::weak_ptr<widget::TextField>(email_field),
                       weak_pwd = std::weak_ptr<widget::TextField>(pwd_field)]() {
            if (submitting.peek()) {
                return;
            }
            touched.set(true);
            server_error.set("");

            const auto e = email.peek();
            const auto p = password.peek();
            const bool reg = (mode.peek() == 1);

            if (!check_email(e).empty()) {
                if (const auto f = weak_email.lock()) {
                    f->request_focus();
                }
                return;
            }
            if (p.size() < 6) {
                if (const auto f = weak_pwd.lock()) {
                    f->request_focus();
                }
                return;
            }
            if (reg && (confirm_pwd.peek() != p || !agreed.peek())) {
                if (!agreed.peek()) {
                    server_error.set("请先勾选同意服务条款");
                }
                return;
            }

            submitting.set(true);
            async.run(
                [e, p, reg](app::CancellationToken token) -> std::string {
                    for (int i = 0; i < 6; ++i) {
                        if (token.stop_requested()) {
                            return {};
                        }
                        std::this_thread::sleep_for(std::chrono::milliseconds(60));
                    }
                    if (!reg && p != "12345678") {
                        throw std::runtime_error("演示账号密码错误（提示：使用 12345678 登录）");
                    }
                    const auto at = e.find('@');
                    return at == std::string::npos ? e : e.substr(0, at);
                },
                [&, nav, e](std::expected<std::string, std::exception_ptr> outcome) {
                    submitting.set(false);
                    if (!outcome) {
                        try {
                            std::rethrow_exception(outcome.error());
                        } catch (const std::exception& ex) {
                            server_error.set(ex.what());
                        } catch (...) {
                            server_error.set("认证服务暂时不可用");
                        }
                        return;
                    }
                    auth.set_session(e, *outcome);
                    (void)nav.navigate<DashboardPage>();
                }
            );
        };

        pwd_field->set_on_submit([submit](std::string_view) { submit(); });
        confirm_field->set_on_submit([submit](std::string_view) { submit(); });

        auto tabs = ui.make<widget::Tabs>(std::vector<std::string> {"登录", "注册"})
                        .width(scene::fill)
                        .configure([&](widget::Tabs& t) {
                            t.set_on_change([&](int next) {
                                reactive::batch(ui.graph(), [&] {
                                    mode.set(next);
                                    server_error.set("");
                                    confirm_pwd.set("");
                                    touched.set(false);
                                });
                            });
                        });

        return ui.center(
                     ui.make<widget::Card>()
                         .width(scene::fill)
                         .max_width(420.0F)
                         .child(
                             ui.column(
                                   ui.make<widget::Label>("Nandina Cloud")
                                       .typography_role(theme::TypographyRole::title),
                                   ui.make<widget::Label>("演示密码：12345678，也可切换至注册标签体验")
                                       .typography_role(theme::TypographyRole::caption)
                                       .color_token(theme::ColorToken::muted_foreground),
                                   tabs,
                                   ui.when(
                                       has_server_error,
                                       [&server_error](widget::BuildContext b) {
                                           return b.make<widget::Alert>(
                                                       theme::AlertTone::error,
                                                       "操作未完成",
                                                       server_error.peek()
                                                   )
                                               .width(scene::fill);
                                       }
                                   ),
                                   ui.column(
                                         ui.make<widget::Label>("邮箱")
                                             .typography_role(theme::TypographyRole::label),
                                         email_field,
                                         ui.when(
                                             ui.computed([&] { return !email_err.get().empty(); }),
                                             [&email_err](widget::BuildContext b) {
                                                 return b.make<widget::Label>(email_err)
                                                     .typography_role(theme::TypographyRole::caption)
                                                     .color_token(theme::ColorToken::destructive);
                                             }
                                         )
                                     )
                                       .width(scene::fill)
                                       .gap(6.0F),
                                   ui.column(
                                         ui.make<widget::Label>("密码")
                                             .typography_role(theme::TypographyRole::label),
                                         pwd_field,
                                         ui.when(
                                             ui.computed([&] { return !pwd_err.get().empty(); }),
                                             [&pwd_err](widget::BuildContext b) {
                                                 return b.make<widget::Label>(pwd_err)
                                                     .typography_role(theme::TypographyRole::caption)
                                                     .color_token(theme::ColorToken::destructive);
                                             }
                                         )
                                     )
                                       .width(scene::fill)
                                       .gap(6.0F),
                                   ui.when(
                                       is_register,
                                       [&](widget::BuildContext b) {
                                           return b.column(
                                                       b.make<widget::Label>("确认密码")
                                                           .typography_role(
                                                               theme::TypographyRole::label
                                                           ),
                                                       confirm_field,
                                                       b.when(
                                                           b.computed([&] {
                                                               return !confirm_err.get().empty();
                                                           }),
                                                           [&confirm_err](widget::BuildContext eb) {
                                                               return eb.make<widget::Label>(
                                                                            confirm_err
                                                                        )
                                                                   .typography_role(
                                                                       theme::TypographyRole::caption
                                                                   )
                                                                   .color_token(
                                                                       theme::ColorToken::destructive
                                                                   );
                                                           }
                                                       )
                                                   )
                                               .width(scene::fill)
                                               .gap(6.0F);
                                       }
                                   ),
                                   ui.make<widget::Checkbox>(
                                       agreed,
                                       "保持登录状态并同意服务条款"
                                   ),
                                   ui.row(
                                         ui.when(
                                             submitting,
                                             [](widget::BuildContext b) {
                                                 return b.make<widget::Spinner>();
                                             }
                                         ),
                                         ui.expanded(
                                             ui.make<widget::Button>(submit_label)
                                                 .tone(theme::ButtonTone::primary)
                                                 .width(scene::fill)
                                                 .disabled(submitting)
                                                 .on_click(submit)
                                         )
                                     )
                                       .width(scene::fill)
                                       .gap(10.0F)
                                       .cross_alignment(widget::LayoutAlignment::center)
                               )
                                 .width(scene::fill)
                                 .gap(12.0F)
                         )
                 )
            .width(scene::fill)
            .height(scene::fill)
            .build();
    }

    class AuthWindow final: public app::NanWindow {
    public:
        using NanWindow::NanWindow;

    protected:
        void on_setup() override {
            app::Routes routes {};
            routes
                .add<AuthPage>(app::RouteOptions {.address = "auth", .title = "登录 / 注册"})
                .add<DashboardPage>(
                    app::RouteOptions {.address = "dashboard", .title = "工作区首页"}
                );
            auto& router = use_routes(std::move(routes));
            (void)router.start<AuthPage>();
        }
    };
} // namespace

auto main() -> int {
    using namespace nandina;

    app::NanApplication app {app::NanApplicationConfig::for_process(
        "com.example.nandina.case_auth_flow"
    )};
    (void)app.use_store<AuthStore>();

    AuthWindow window {
        app,
        app::WindowConfig {
            .title = "案例 1 · 用户登录与注册页",
            .width = 760,
            .height = 640,
        },
    };
    return app.run(window);
}
