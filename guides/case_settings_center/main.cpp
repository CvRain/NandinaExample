#include <nandina/app/nan_application.hpp>
#include <nandina/app/nan_window.hpp>
#include <nandina/reactive/reactive.hpp>
#include <nandina/theme/builtin_themes.hpp>
#include <nandina/widget/alert_dialog.hpp>
#include <nandina/widget/badge.hpp>
#include <nandina/widget/button.hpp>
#include <nandina/widget/card.hpp>
#include <nandina/widget/controls.hpp>
#include <nandina/widget/divider.hpp>
#include <nandina/widget/label.hpp>
#include <nandina/widget/radio_button.hpp>
#include <nandina/widget/radio_group.hpp>
#include <nandina/widget/select.hpp>
#include <nandina/widget/slider.hpp>
#include <nandina/widget/switch.hpp>

#include <cmath>
#include <functional>
#include <iomanip>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    using namespace nandina;

    struct AppSettings {
        int family_index = 0; // 0..3
        int appearance_mode = 0; // 0=system, 1=light, 2=dark
        float text_scale = 1.0F; // 0.85..1.40 step 0.05
        bool reduced_motion = false;
        bool auto_save = true;
        bool launch_minimized = false;

        auto operator==(const AppSettings& other) const -> bool {
            return family_index == other.family_index && appearance_mode == other.appearance_mode
                && std::abs(text_scale - other.text_scale) < 0.001F
                && reduced_motion == other.reduced_motion && auto_save == other.auto_save
                && launch_minimized == other.launch_minimized;
        }
    };

    auto to_preference(int mode) -> theme::ThemePreference {
        if (mode == 1) {
            return theme::ThemePreference::light;
        }
        if (mode == 2) {
            return theme::ThemePreference::dark;
        }
        return theme::ThemePreference::system;
    }

    auto format_scale(float scale) -> std::string {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << scale << "x";
        return oss.str();
    }

    auto build_settings_page(const widget::BuildContext& ui) -> std::shared_ptr<scene::NanControl> {
        auto& themes = ui.theme_manager();
        const auto families = themes.catalog().paired_families();
        std::vector<std::string> family_labels;
        for (const auto& f: families) {
            family_labels.push_back(f.display_name);
        }

        // 已提交快照 vs 当前草稿信号
        auto& committed = ui.signal<AppSettings>(AppSettings {});
        auto& family_idx = ui.signal<int>(0);
        auto& appearance_mode = ui.signal<int>(0);
        auto& text_scale = ui.signal<float>(1.0F);
        auto& reduced_motion = ui.signal<bool>(false);
        auto& auto_save = ui.signal<bool>(true);
        auto& launch_minimized = ui.signal<bool>(false);

        auto& active_section = ui.signal<int>(0); // 0=外观, 1=辅助功能, 2=通用
        auto& status_note = ui.signal<std::string>("所有设置已保存");

        auto& draft = ui.computed([&] {
            return AppSettings {
                .family_index = family_idx.get(),
                .appearance_mode = appearance_mode.get(),
                .text_scale = text_scale.get(),
                .reduced_motion = reduced_motion.get(),
                .auto_save = auto_save.get(),
                .launch_minimized = launch_minimized.get(),
            };
        });
        auto& is_dirty = ui.computed([&] { return !(draft.get() == committed.get()); });
        auto& scale_text = ui.computed([&] {
            return "全局文字缩放：" + format_scale(text_scale.get());
        });

        // 将某份设置快照应用到实时 ThemeManager
        auto apply_to_theme = [&themes, families](const AppSettings& s) {
            if (s.family_index >= 0 && s.family_index < static_cast<int>(families.size())) {
                (void)themes.select_family(
                    families[static_cast<std::size_t>(s.family_index)].id,
                    to_preference(s.appearance_mode)
                );
            }
            themes.set_text_scaling(s.text_scale);
            themes.set_motion_preference(
                s.reduced_motion ? theme::MotionPreference::reduced : theme::MotionPreference::full
            );
        };

        auto restore_committed = [&, apply_to_theme]() {
            const auto saved = committed.peek();
            reactive::batch(ui.graph(), [&] {
                family_idx.set(saved.family_index);
                appearance_mode.set(saved.appearance_mode);
                text_scale.set(saved.text_scale);
                reduced_motion.set(saved.reduced_motion);
                auto_save.set(saved.auto_save);
                launch_minimized.set(saved.launch_minimized);
            });
            apply_to_theme(saved);
            status_note.set("已放弃未保存的改动并恢复预览");
        };

        auto save_changes = [&]() {
            committed.set(draft.peek());
            status_note.set("已保存配置快照");
        };

        // 未保存拦截弹窗（AlertDialog：禁止按 Escape / 点遮罩跳过）
        auto pending_action = std::make_shared<std::function<void()>>();
        auto unsaved_dialog =
            ui.make<widget::AlertDialog>(
                  "放弃未保存的更改？",
                  "当前分组有尚未保存的配置改动。放弃将回滚实时外观预览。"
              )
                .configure([&, pending_action, restore_committed](widget::AlertDialog& a) {
                    a.set_confirm_text("放弃并切换");
                    a.set_cancel_text("继续编辑");
                    a.set_confirm_tone(theme::ButtonTone::danger);
                    a.set_on_confirm([pending_action, restore_committed] {
                        restore_committed();
                        if (*pending_action) {
                            auto fn = std::move(*pending_action);
                            *pending_action = {};
                            fn();
                        }
                    });
                })
                .build();
        auto unsaved_weak = std::weak_ptr<widget::AlertDialog>(unsaved_dialog);

        auto switch_section = [&, pending_action, unsaved_weak](int target) {
            if (active_section.peek() == target) {
                return;
            }
            if (!is_dirty.peek()) {
                active_section.set(target);
                return;
            }
            *pending_action = [&active_section, target] { active_section.set(target); };
            if (const auto d = unsaved_weak.lock()) {
                d->open();
            }
        };

        // ─── 左侧分组导航 ──────────────────────────────────────────────────
        const std::vector<std::string> sections {"外观与主题", "排版与无障碍", "通用行为"};
        auto nav_col = ui.column().width(scene::fill).gap(6.0F).build();
        for (int i = 0; i < static_cast<int>(sections.size()); ++i) {
            auto btn = ui.make<widget::Button>(sections[static_cast<std::size_t>(i)])
                           .width(scene::fill)
                           .text_align(theme::TextAlign::start)
                           .on_click([switch_section, i] { switch_section(i); })
                           .build();
            auto& treatment = ui.computed([&active_section, i] {
                return active_section.get() == i ? theme::ButtonTreatment::tonal
                                                 : theme::ButtonTreatment::ghost;
            });
            ui.bind(btn, &widget::Button::set_treatment, treatment);
            nav_col->add(std::move(btn));
        }

        // ─── 右侧分组设置面板 ──────────────────────────────────────────────
        auto family_select =
            ui.make<widget::Select>(family_labels)
                .width(260.0F)
                .configure([&, families](widget::Select& s) {
                    s.set_selected_index(family_idx.peek());
                    s.set_on_change([&, families](int idx) {
                        family_idx.set(idx);
                        if (idx >= 0 && idx < static_cast<int>(families.size())) {
                            (void)themes.select_family(families[static_cast<std::size_t>(idx)].id);
                        }
                    });
                })
                .build();
        ui.bind(family_select, &widget::Select::set_selected_index, family_idx);

        auto mode_group = widget::RadioGroup::create();
        ui.connect(mode_group->selection_changed(), [&](int idx) {
            appearance_mode.set(idx);
            (void)themes.set_appearance_preference(to_preference(idx));
        });
        auto appearance_radios = ui.row(
                                       ui.make<widget::RadioButton>("跟随系统", mode_group)
                                           .checked(true),
                                       ui.make<widget::RadioButton>("浅色", mode_group),
                                       ui.make<widget::RadioButton>("深色", mode_group)
                                   )
                                     .gap(16.0F);

        auto scale_slider =
            ui.make<widget::Slider>(text_scale, "文字缩放", 0.85F, 1.40F, 0.05F)
                .width(scene::fill)
                .configure([&themes](widget::Slider& s) {
                    s.set_on_change([&themes](float v) {
                        // 按 0.05 离散步长更新，避免像素级拖动反复重排
                        const float snapped = std::round(v * 20.0F) / 20.0F;
                        themes.set_text_scaling(snapped);
                    });
                });

        auto& is_sec0 = ui.computed([&] { return active_section.get() == 0; });
        auto& is_sec1 = ui.computed([&] { return active_section.get() == 1; });
        auto& is_sec2 = ui.computed([&] { return active_section.get() == 2; });

        auto right_body = ui.column(
                              ui.when(
                                  is_sec0,
                                  [&](widget::BuildContext b) {
                                      return b.make<widget::Card>()
                                          .width(scene::fill)
                                          .child(
                                              b.column(
                                                   b.make<widget::Label>("外观与主题（实时预览）")
                                                       .typography_role(
                                                           theme::TypographyRole::subtitle
                                                       ),
                                                   b.make<widget::Label>("主题族")
                                                       .typography_role(theme::TypographyRole::label),
                                                   family_select,
                                                   b.make<widget::Label>("明暗模式")
                                                       .typography_role(theme::TypographyRole::label),
                                                   appearance_radios
                                               )
                                                  .width(scene::fill)
                                                  .gap(12.0F)
                                          );
                                  }
                              ),
                              ui.when(
                                  is_sec1,
                                  [&](widget::BuildContext b) {
                                      return b.make<widget::Card>()
                                          .width(scene::fill)
                                          .child(
                                              b.column(
                                                   b.make<widget::Label>("排版与无障碍")
                                                       .typography_role(
                                                           theme::TypographyRole::subtitle
                                                       ),
                                                   b.make<widget::Label>(scale_text)
                                                       .typography_role(theme::TypographyRole::label),
                                                   scale_slider,
                                                   b.make<widget::Switch>("启用减弱动效")
                                                       .checked(reduced_motion)
                                                       .on_change([&](bool v) {
                                                           reduced_motion.set(v);
                                                           themes.set_motion_preference(
                                                               v ? theme::MotionPreference::reduced
                                                                 : theme::MotionPreference::full
                                                           );
                                                       })
                                               )
                                                  .width(scene::fill)
                                                  .gap(12.0F)
                                          );
                                  }
                              ),
                              ui.when(
                                  is_sec2,
                                  [&](widget::BuildContext b) {
                                      return b.make<widget::Card>()
                                          .width(scene::fill)
                                          .child(
                                              b.column(
                                                   b.make<widget::Label>("通用行为")
                                                       .typography_role(
                                                           theme::TypographyRole::subtitle
                                                       ),
                                                   b.make<widget::Switch>(
                                                       auto_save,
                                                       "编辑文档时自动保存草稿"
                                                   ),
                                                   b.make<widget::Switch>(
                                                       launch_minimized,
                                                       "启动后最小化到托盘"
                                                   )
                                               )
                                                  .width(scene::fill)
                                                  .gap(12.0F)
                                          );
                                  }
                              )
                          )
                              .width(scene::fill)
                              .max_width(680.0F)
                              .gap(14.0F);

        return ui.column(
                     // 顶部标题与脏状态操作栏
                     ui.padding(
                         foundation::NanInsets::symmetric(20.0F, 14.0F),
                         ui.row(
                               ui.make<widget::Label>("应用设置中心")
                                   .typography_role(theme::TypographyRole::title),
                               ui.when(
                                   is_dirty,
                                   [](widget::BuildContext b) {
                                       return b.make<widget::Badge>("未保存")
                                           .tone(theme::BadgeTone::warning);
                                   }
                               ),
                               ui.make<widget::Label>(status_note)
                                   .typography_role(theme::TypographyRole::caption)
                                   .color_token(theme::ColorToken::muted_foreground),
                               ui.expanded(),
                               ui.make<widget::Button>("重置")
                                   .treatment(theme::ButtonTreatment::outlined)
                                   .disabled(ui.computed([&] { return !is_dirty.get(); }))
                                   .on_click(restore_committed),
                               ui.make<widget::Button>("保存更改")
                                   .tone(theme::ButtonTone::primary)
                                   .disabled(ui.computed([&] { return !is_dirty.get(); }))
                                   .on_click(save_changes)
                           )
                             .width(scene::fill)
                             .gap(10.0F)
                             .cross_alignment(widget::LayoutAlignment::center)
                     ),
                     ui.make<widget::Divider>().width(scene::fill),
                     ui.expanded(
                         ui.row(
                               ui.padding(foundation::NanInsets::all(12.0F), nav_col)
                                   .width(190.0F)
                                   .height(scene::fill),
                               ui.make<widget::Divider>()
                                   .orientation(widget::LayoutAxis::vertical)
                                   .height(scene::fill),
                               ui.expanded(
                                   ui.scroll_view(
                                         ui.padding(foundation::NanInsets::all(20.0F), right_body)
                                     )
                                       .width(scene::fill)
                                       .height(scene::fill)
                               )
                           )
                             .width(scene::fill)
                             .height(scene::fill)
                     ),
                     unsaved_dialog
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
            .id = "com.example.nandina.case_settings_center",
            .window = {
                .title = "案例 3 · 桌面应用设置中心",
                .width = 920,
                .height = 600,
            },
        },
        build_settings_page
    );
}
