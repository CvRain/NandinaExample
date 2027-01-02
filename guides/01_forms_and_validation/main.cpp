#include <nandina/app/nan_application.hpp>
#include <nandina/reactive/reactive.hpp>
#include <nandina/widget/alert.hpp>
#include <nandina/widget/button.hpp>
#include <nandina/widget/card.hpp>
#include <nandina/widget/checkbox.hpp>
#include <nandina/widget/combobox.hpp>
#include <nandina/widget/controls.hpp>
#include <nandina/widget/divider.hpp>
#include <nandina/widget/label.hpp>
#include <nandina/widget/radio_button.hpp>
#include <nandina/widget/radio_group.hpp>
#include <nandina/widget/select.hpp>
#include <nandina/widget/switch.hpp>
#include <nandina/widget/text_area.hpp>
#include <nandina/widget/text_field.hpp>

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace
{
    using namespace nandina;

    auto validate_username(std::string_view value) -> std::string {
        if (value.empty()) {
            return "请输入用户名";
        }
        if (value.size() < 3) {
            return "用户名至少需要 3 个字符";
        }
        return {};
    }

    auto validate_email(std::string_view value) -> std::string {
        if (value.empty()) {
            return "请输入邮箱地址";
        }
        const auto at = value.find('@');
        const auto dot = value.find('.', at == std::string_view::npos ? 0 : at);
        if (at == std::string_view::npos || dot == std::string_view::npos || at == 0
            || dot + 1 >= value.size())
        {
            return "邮箱格式无效（示例：alice@example.com）";
        }
        return {};
    }

    auto validate_password(std::string_view value) -> std::string {
        if (value.size() < 8) {
            return "密码长度至少需要 8 位";
        }
        return {};
    }

    auto build_form_page(const widget::BuildContext& ui) -> std::shared_ptr<scene::NanControl> {
        // 1. 原始表单草稿信号（页面作用域托管）
        auto& username = ui.signal<std::string>("");
        auto& email = ui.signal<std::string>("");
        auto& password = ui.signal<std::string>("");
        auto& bio = ui.signal<std::string>("");
        auto& role_index = ui.signal<int>(0);
        auto& department = ui.signal<std::string>("engineering");
        auto& plan_index = ui.signal<int>(0);
        auto& notify_email = ui.signal<bool>(true);
        auto& agreed = ui.signal<bool>(false);

        // 2. 交互门控标记：避免刚打开空表单就满屏标红
        auto& username_touched = ui.signal<bool>(false);
        auto& email_touched = ui.signal<bool>(false);
        auto& password_touched = ui.signal<bool>(false);
        auto& submitted = ui.signal<bool>(false);
        auto& submit_banner = ui.signal<std::string>("");

        // 3. 派生校验规则（Computed 自动追踪，绝不手写同步）
        auto& username_err = ui.computed([&] {
            return (username_touched.get() || submitted.get())
                ? validate_username(username.get())
                : std::string {};
        });
        auto& email_err = ui.computed([&] {
            return (email_touched.get() || submitted.get())
                ? validate_email(email.get())
                : std::string {};
        });
        auto& password_err = ui.computed([&] {
            return (password_touched.get() || submitted.get())
                ? validate_password(password.get())
                : std::string {};
        });
        auto& agree_err = ui.computed([&] {
            return (submitted.get() && !agreed.get())
                ? std::string {"请先阅读并勾选服务条款"}
                : std::string {};
        });

        auto& username_invalid = ui.computed([&] { return !username_err.get().empty(); });
        auto& email_invalid = ui.computed([&] { return !email_err.get().empty(); });
        auto& password_invalid = ui.computed([&] { return !password_err.get().empty(); });
        auto& has_banner = ui.computed([&] { return !submit_banner.get().empty(); });

        // 4. 输入控件与弱引用（用于校验失败后定位首个非法字段）
        auto username_field =
            ui.make<widget::TextField>("", "例如：alice")
                .width(scene::fill)
                .on_change([&](std::string_view v) {
                    username_touched.set(true);
                    username.set(std::string(v));
                })
                .build();
        auto email_field =
            ui.make<widget::TextField>("", "alice@example.com")
                .width(scene::fill)
                .configure([](widget::TextField& f) {
                    f.set_input_purpose(scene::TextInputPurpose::email);
                })
                .on_change([&](std::string_view v) {
                    email_touched.set(true);
                    email.set(std::string(v));
                })
                .build();
        auto password_field =
            ui.make<widget::TextField>("", "至少 8 位字符")
                .width(scene::fill)
                .configure([](widget::TextField& f) {
                    f.set_input_purpose(scene::TextInputPurpose::password);
                })
                .on_change([&](std::string_view v) {
                    password_touched.set(true);
                    password.set(std::string(v));
                })
                .build();
        auto invite_code =
            ui.make<widget::TextField>("NANDINA-1.0", "")
                .width(scene::fill)
                .configure([](widget::TextField& f) { f.set_read_only(true); })
                .build();

        ui.bind(username_field, &widget::TextField::set_invalid, username_invalid);
        ui.bind(email_field, &widget::TextField::set_invalid, email_invalid);
        ui.bind(password_field, &widget::TextField::set_invalid, password_invalid);

        // 5. 复用同一份提交函数（按钮点击 + 文本框回车共用）
        auto submit = [&,
                       weak_user = std::weak_ptr<widget::TextField>(username_field),
                       weak_email = std::weak_ptr<widget::TextField>(email_field),
                       weak_pwd = std::weak_ptr<widget::TextField>(password_field)]() {
            submitted.set(true);

            if (!validate_username(username.peek()).empty()) {
                submit_banner.set("");
                if (const auto field = weak_user.lock()) {
                    (void)field->request_focus();
                }
                return;
            }
            if (!validate_email(email.peek()).empty()) {
                submit_banner.set("");
                if (const auto field = weak_email.lock()) {
                    (void)field->request_focus();
                }
                return;
            }
            if (!validate_password(password.peek()).empty()) {
                submit_banner.set("");
                if (const auto field = weak_pwd.lock()) {
                    (void)field->request_focus();
                }
                return;
            }
            if (!agreed.peek()) {
                submit_banner.set("");
                return;
            }

            submit_banner.set(
                "已提交：@" + username.peek() + "（" + email.peek() + "），部门=" + department.peek()
            );
        };

        username_field->set_on_submit([submit](std::string_view) { submit(); });
        email_field->set_on_submit([submit](std::string_view) { submit(); });
        password_field->set_on_submit([submit](std::string_view) { submit(); });

        // 6. 其他表单控件：Select / Combobox / RadioGroup / TextArea / Switch / Checkbox
        const std::vector<std::string> roles {"研发工程师", "产品经理", "设计师", "测试工程师"};
        auto role_select =
            ui.make<widget::Select>(roles)
                .width(scene::fill)
                .configure([&](widget::Select& s) {
                    s.set_selected_index(role_index.peek());
                    s.set_on_change([&](int idx) { role_index.set(idx); });
                })
                .build();
        ui.bind(role_select, &widget::Select::set_selected_index, role_index);

        const std::vector<widget::MenuItem> departments {
            {.id = "engineering", .label = "基础架构研发部"},
            {.id = "desktop", .label = "桌面客户端组"},
            {.id = "design", .label = "交互与视觉设计部"},
            {.id = "qa", .label = "质量保障与自动化组"},
        };
        auto dept_combo =
            ui.make<widget::Combobox>(departments, "基础架构研发部", "输入关键词筛选部门…")
                .width(scene::fill)
                .configure([&](widget::Combobox& c) {
                    (void)c.set_selected_id("engineering");
                    c.set_on_change([&](std::string_view, std::string_view id) {
                        if (!id.empty()) {
                            department.set(std::string(id));
                        }
                    });
                })
                .build();

        auto plan_group = widget::RadioGroup::create();
        ui.connect(plan_group->selection_changed(), [&](int idx) { plan_index.set(idx); });
        auto plan_row = ui.row(
                              ui.make<widget::RadioButton>("个人版（免费）", plan_group)
                                  .checked(true),
                              ui.make<widget::RadioButton>("团队版", plan_group),
                              ui.make<widget::RadioButton>("企业版", plan_group)
                          )
                            .gap(16.0F);

        auto bio_area =
            ui.make<widget::TextArea>("", "介绍一下你正在构建的桌面应用（可选）")
                .width(scene::fill)
                .height(88.0F)
                .on_change([&](std::string_view v) { bio.set(std::string(v)); })
                .build();

        auto notify_switch =
            ui.make<widget::Switch>("接收版本更新与安全通知邮件")
                .checked(notify_email)
                .on_change([&](bool v) { notify_email.set(v); });

        auto agree_checkbox =
            ui.make<widget::Checkbox>("我已阅读并同意《开发者服务条款》")
                .checked(agreed)
                .on_change([&](bool v) { agreed.set(v); });

        auto reset_form = [&,
                           weak_user = std::weak_ptr<widget::TextField>(username_field),
                           weak_email = std::weak_ptr<widget::TextField>(email_field),
                           weak_pwd = std::weak_ptr<widget::TextField>(password_field),
                           weak_bio = std::weak_ptr<widget::TextArea>(bio_area)]() {
            reactive::batch(ui.graph(), [&] {
                username.set("");
                email.set("");
                password.set("");
                bio.set("");
                role_index.set(0);
                department.set("engineering");
                notify_email.set(true);
                agreed.set(false);
                username_touched.set(false);
                email_touched.set(false);
                password_touched.set(false);
                submitted.set(false);
                submit_banner.set("");
            });
            if (const auto f = weak_user.lock()) {
                f->set_value("");
            }
            if (const auto f = weak_email.lock()) {
                f->set_value("");
            }
            if (const auto f = weak_pwd.lock()) {
                f->set_value("");
            }
            if (const auto a = weak_bio.lock()) {
                a->set_value("");
            }
        };

        // 辅助字段块：标题 + 控件 + 错误提示
        auto field_block =
            [&](std::string title,
                std::shared_ptr<scene::NanControl> control,
                reactive::Computed<std::string>& error_source) {
                auto& has_err = ui.computed([&error_source] { return !error_source.get().empty(); });
                return ui.column(
                             ui.make<widget::Label>(std::move(title))
                                 .typography_role(theme::TypographyRole::label),
                             std::move(control),
                             ui.when(
                                 has_err,
                                 [&error_source](widget::BuildContext b) {
                                     return b.make<widget::Label>(error_source)
                                         .typography_role(theme::TypographyRole::caption)
                                         .color_token(theme::ColorToken::destructive);
                                 }
                             )
                         )
                    .width(scene::fill)
                    .gap(6.0F);
            };

        auto form_card =
            ui.make<widget::Card>()
                .width(scene::fill)
                .max_width(640.0F)
                .child(
                    ui.column(
                          ui.make<widget::Label>("创建开发者账号")
                              .typography_role(theme::TypographyRole::title),
                          ui.make<widget::Label>(
                              "演示 Signal 草稿、Computed 校验、回车提交与首个非法字段自动聚焦。"
                          )
                              .typography_role(theme::TypographyRole::caption)
                              .color_token(theme::ColorToken::muted_foreground),
                          ui.when(
                              has_banner,
                              [&submit_banner](widget::BuildContext b) {
                                  return b.make<widget::Alert>(
                                              theme::AlertTone::success,
                                              "提交成功",
                                              submit_banner.peek()
                                          )
                                      .width(scene::fill);
                              }
                          ),
                          field_block("用户名 *", username_field, username_err),
                          field_block("工作邮箱 *", email_field, email_err),
                          field_block("登录密码 *", password_field, password_err),
                          ui.column(
                                ui.make<widget::Label>("邀请码（只读，允许选中复制）")
                                    .typography_role(theme::TypographyRole::label),
                                invite_code
                            )
                              .width(scene::fill)
                              .gap(6.0F),
                          ui.row(
                                ui.expanded(
                                    ui.column(
                                          ui.make<widget::Label>("角色")
                                              .typography_role(theme::TypographyRole::label),
                                          role_select
                                      )
                                        .width(scene::fill)
                                        .gap(6.0F)
                                ),
                                ui.expanded(
                                    ui.column(
                                          ui.make<widget::Label>("所属部门（可输入过滤）")
                                              .typography_role(theme::TypographyRole::label),
                                          dept_combo
                                      )
                                        .width(scene::fill)
                                        .gap(6.0F)
                                )
                            )
                              .width(scene::fill)
                              .gap(12.0F),
                          ui.column(
                                ui.make<widget::Label>("订阅方案")
                                    .typography_role(theme::TypographyRole::label),
                                plan_row
                            )
                              .width(scene::fill)
                              .gap(6.0F),
                          ui.column(
                                ui.make<widget::Label>("项目简介")
                                    .typography_role(theme::TypographyRole::label),
                                bio_area
                            )
                              .width(scene::fill)
                              .gap(6.0F),
                          ui.make<widget::Divider>().width(scene::fill),
                          notify_switch,
                          ui.column(
                                agree_checkbox,
                                ui.when(
                                    ui.computed([&] { return !agree_err.get().empty(); }),
                                    [&agree_err](widget::BuildContext b) {
                                        return b.make<widget::Label>(agree_err)
                                            .typography_role(theme::TypographyRole::caption)
                                            .color_token(theme::ColorToken::destructive);
                                    }
                                )
                            )
                              .width(scene::fill)
                              .gap(4.0F),
                          ui.row(
                                ui.expanded(),
                                ui.make<widget::Button>("重置")
                                    .treatment(theme::ButtonTreatment::outlined)
                                    .on_click(reset_form),
                                ui.make<widget::Button>("提交注册")
                                    .tone(theme::ButtonTone::primary)
                                    .on_click(submit)
                            )
                              .width(scene::fill)
                              .gap(8.0F)
                      )
                        .width(scene::fill)
                        .gap(14.0F)
                );

        return ui.scroll_view(
                     ui.padding(
                         foundation::NanInsets::all(24.0F),
                         ui.column(form_card)
                             .width(scene::fill)
                             .cross_alignment(widget::LayoutAlignment::center)
                     )
                 )
            .width(scene::fill)
            .height(scene::fill)
            .build();
    }
} // namespace

auto main() -> int {
    using namespace nandina;

    return app::run(
        app::RunConfig {
            .id = "com.example.nandina.guide01",
            .window = {
                .title = "Guide 01 · 响应式表单与实时校验",
                .width = 760,
                .height = 760,
            },
        },
        build_form_page
    );
}
