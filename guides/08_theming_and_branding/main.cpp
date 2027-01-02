#include <nandina/app/nan_application.hpp>
#include <nandina/app/nan_window.hpp>
#include <nandina/foundation/nan_logger.hpp>
#include <nandina/theme/builtin_themes.hpp>
#include <nandina/theme/contrast_diagnostics.hpp>
#include <nandina/theme/theme_scheme.hpp>
#include <nandina/widget/alert.hpp>
#include <nandina/widget/badge.hpp>
#include <nandina/widget/button.hpp>
#include <nandina/widget/card.hpp>
#include <nandina/widget/controls.hpp>
#include <nandina/widget/divider.hpp>
#include <nandina/widget/label.hpp>
#include <nandina/widget/select.hpp>
#include <nandina/widget/switch.hpp>

#include <array>
#include <memory>
#include <string>
#include <vector>

namespace
{
    using namespace nandina;

    // ─── 1. 代码构建自定义亮/暗成对品牌主题族 ────────────────────────────
    auto register_emerald_brand_family(theme::ThemeManager& themes) -> bool {
        const auto family_id = theme::ThemeFamilyId::parse("app:emerald");
        if (!family_id) {
            return false;
        }

        // 基于默认设计系统派生亮/暗双槽，只覆盖品牌主色与焦点环
        auto light = theme::ThemeSchemeContent::from(
            theme::default_design_system(),
            theme::ColorAppearance::light
        );
        const std::array<theme::SemanticColorOverride, 3> light_overrides {{
            {theme::ColorToken::primary, foundation::NanColor::from_rgb(0.05F, 0.52F, 0.38F)},
            {theme::ColorToken::primary_foreground, foundation::NanColor::from_rgb(1.0F, 1.0F, 1.0F)},
            {theme::ColorToken::ring, foundation::NanColor::from_rgb(0.08F, 0.62F, 0.45F)},
        }};
        if (!theme::apply_semantic_colors(light.palette, light_overrides)) {
            return false;
        }

        auto dark = theme::ThemeSchemeContent::from(
            theme::default_design_system(),
            theme::ColorAppearance::dark
        );
        const std::array<theme::SemanticColorOverride, 3> dark_overrides {{
            {theme::ColorToken::primary, foundation::NanColor::from_rgb(0.24F, 0.80F, 0.60F)},
            {theme::ColorToken::primary_foreground, foundation::NanColor::from_rgb(0.03F, 0.14F, 0.10F)},
            {theme::ColorToken::ring, foundation::NanColor::from_rgb(0.30F, 0.84F, 0.65F)},
        }};
        if (!theme::apply_semantic_colors(dark.palette, dark_overrides)) {
            return false;
        }

        // 开启 enforce 对比度门禁：配色不符合 WCAG AA 时会在提交前被拦截
        themes.set_contrast_policy(theme::ThemeContrastPolicy {
            .mode = theme::ThemeContrastMode::enforce,
        });

        const auto registered = themes.register_family_pair(
            *family_id,
            "Emerald Brand（自定义）",
            std::move(light),
            std::move(dark)
        );
        if (!registered) {
            log::warn("注册品牌主题失败：{}", registered.error().detail);
            return false;
        }
        return true;
    }

    auto build_theming_page(const widget::BuildContext& ui) -> std::shared_ptr<scene::NanControl> {
        auto& themes = ui.theme_manager();
        auto& theme_state = ui.theme_state();

        const auto families = themes.catalog().paired_families();
        std::vector<std::string> family_labels;
        for (const auto& f: families) {
            family_labels.push_back(f.display_name);
        }

        auto& active_family_idx = ui.computed([&theme_state, families]() -> int {
            const auto active = theme_state.active_family();
            for (std::size_t i = 0; active && i < families.size(); ++i) {
                if (families[i].id == *active) {
                    return static_cast<int>(i);
                }
            }
            return -1;
        });

        auto& dark_now = ui.computed([&] { return theme_state.is_dark(); });
        auto& contrast_feedback = ui.signal<std::string>(
            "当前对比度门禁模式：ThemeContrastMode::enforce（已通过注册校验）"
        );

        auto family_select =
            ui.make<widget::Select>(family_labels)
                .width(260.0F)
                .configure([&themes, families](widget::Select& s) {
                    s.set_on_change([&themes, families](int idx) {
                        if (idx >= 0 && idx < static_cast<int>(families.size())) {
                            (void)themes.select_family(families[static_cast<std::size_t>(idx)].id);
                        }
                    });
                })
                .build();
        ui.bind(family_select, &widget::Select::set_selected_index, active_family_idx);

        // 实例级配方覆盖（只覆写圆角，亮暗切换后仍自动跟随主题重解析）
        auto pill_button =
            ui.make<widget::Button>("实例级圆角覆写（pill）")
                .tone(theme::ButtonTone::primary)
                .configure([](widget::Button& btn) {
                    btn.set_override(theme::ButtonRecipeRule {
                        .container_radius = theme::ThemeScalar::token(theme::ScalarToken::radius_full),
                    });
                });

        // 演示对比度门禁拒绝低对比度配色（暂存态校验，不会污染当前生效主题）
        auto test_bad_contrast = ui.make<widget::Button>("测试低对比度注册拦截")
            .treatment(theme::ButtonTreatment::outlined)
            .on_click([&themes, &contrast_feedback] {
                const auto bad_id = theme::ThemeSchemeId::parse("app:bad-contrast/light");
                if (!bad_id) {
                    return;
                }
                auto bad = theme::ThemeSchemeContent::from(
                    theme::default_design_system(),
                    theme::ColorAppearance::light
                );
                // 故意把浅灰文字放到白色背景上
                const std::array<theme::SemanticColorOverride, 2> bad_colors {{
                    {theme::ColorToken::background, foundation::NanColor::from_rgb(1.0F, 1.0F, 1.0F)},
                    {theme::ColorToken::foreground, foundation::NanColor::from_rgb(0.85F, 0.85F, 0.85F)},
                }};
                (void)theme::apply_semantic_colors(bad.palette, bad_colors);

                const auto res = themes.register_scheme(theme::ThemeScheme {
                    .id = *bad_id,
                    .display_name = "Bad Contrast",
                    .appearance = theme::ColorAppearance::light,
                    .content = std::make_shared<theme::ThemeSchemeContent>(std::move(bad)),
                });
                if (!res) {
                    contrast_feedback.set("已拦截低对比度主题：" + res.error().detail);
                }
            });

        return ui.padding(
                     foundation::NanInsets::all(24.0F),
                     ui.column(
                           ui.make<widget::Label>("品牌主题定制与对比度把关")
                               .typography_role(theme::TypographyRole::title),
                           ui.row(
                                 family_select,
                                 ui.make<widget::Switch>("暗色模式")
                                     .checked(dark_now)
                                     .on_change([&themes](bool dark) {
                                         (void)themes.set_appearance_preference(
                                             dark ? theme::ThemePreference::dark
                                                  : theme::ThemePreference::light
                                         );
                                     }),
                                 ui.make<widget::Button>("跟随系统")
                                     .treatment(theme::ButtonTreatment::ghost)
                                     .on_click([&themes] {
                                         (void)themes.set_appearance_preference(
                                             theme::ThemePreference::system
                                         );
                                     })
                             )
                               .gap(12.0F)
                               .cross_alignment(widget::LayoutAlignment::center),
                           ui.make<widget::Divider>().width(scene::fill),
                           ui.make<widget::Card>()
                               .width(scene::fill)
                               .child(
                                   ui.column(
                                         ui.make<widget::Label>("品牌语义色预览")
                                             .typography_role(theme::TypographyRole::subtitle),
                                         ui.wrap(
                                               ui.make<widget::Button>("Primary")
                                                   .tone(theme::ButtonTone::primary),
                                               ui.make<widget::Button>("Tonal")
                                                   .tone(theme::ButtonTone::primary)
                                                   .treatment(theme::ButtonTreatment::tonal),
                                               pill_button,
                                               ui.make<widget::Badge>("Brand Badge")
                                                   .tone(theme::BadgeTone::primary),
                                               test_bad_contrast
                                           )
                                             .gap(8.0F),
                                         ui.make<widget::Label>(contrast_feedback)
                                             .typography_role(theme::TypographyRole::caption)
                                             .color_token(theme::ColorToken::muted_foreground)
                                             .text_wrap(theme::TextWrap::wrap)
                                             .width(scene::fill)
                                     )
                                       .width(scene::fill)
                                       .gap(12.0F)
                               )
                       )
                         .width(scene::fill)
                         .max_width(760.0F)
                         .gap(14.0F)
                 )
            .width(scene::fill)
            .height(scene::fill)
            .build();
    }
    class ThemingPage final: public app::Page<> {
    public:
        auto build(app::PageContext& ctx) -> std::shared_ptr<scene::NanNode2D> override {
            return build_theming_page(ctx.ui());
        }
    };
} // namespace

auto main() -> int {
    using namespace nandina;

    app::NanApplication application {app::NanApplicationConfig::for_process(
        "com.example.nandina.guide08"
    )};
    if (register_emerald_brand_family(application.theme_manager())) {
        (void)application.theme_manager().select_family("app:emerald");
    }

    return application.run_page<ThemingPage>(app::WindowConfig {
        .title = "Guide 08 · 品牌主题与对比度门禁",
        .width = 860,
        .height = 540,
    });
}
