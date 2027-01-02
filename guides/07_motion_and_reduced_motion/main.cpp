#include <nandina/app/nan_application.hpp>
#include <nandina/foundation/motion/easing.hpp>
#include <nandina/foundation/motion/spec.hpp>
#include <nandina/widget/animation_authoring.hpp>
#include <nandina/widget/badge.hpp>
#include <nandina/widget/button.hpp>
#include <nandina/widget/card.hpp>
#include <nandina/widget/controls.hpp>
#include <nandina/widget/label.hpp>
#include <nandina/widget/spinner.hpp>
#include <nandina/widget/switch.hpp>
#include <nandina/widget/visual_property.hpp>

#include <memory>
#include <string>

namespace
{
    using namespace nandina;

    auto build_motion_page(const widget::BuildContext& ui) -> std::shared_ptr<scene::NanControl> {
        auto& themes = ui.theme_manager();
        auto& theme_state = ui.theme_state();

        auto& highlighted = ui.signal<bool>(false);
        auto& reduced_now = ui.computed([&] { return theme_state.reduced_motion(); });
        auto& status_badge = ui.computed([&] {
            return reduced_now.get() ? std::string {"减弱动效：已开启（动画即时收敛）"}
                                     : std::string {"减弱动效：完整动效"};
        });

        // 1. 声明式属性过渡：.behavior (Tween) + .spring (仅限浮点标量路径)
        auto morph_box =
            ui.surface(
                  ui.make<widget::Label>("声明式 .behavior(opacity) + .spring(container.radius)")
                      .typography_role(theme::TypographyRole::label)
              )
                .width(scene::fill)
                .height(84.0F)
                .configure([](widget::Surface& s) {
                    s.set_padding(foundation::NanInsets::all(16.0F));
                    s.set_box_style(theme::BoxStyle {
                        .fill = theme::ThemeColor::token(theme::ColorToken::secondary),
                        .border = theme::ThemeColor::token(theme::ColorToken::border),
                        .border_width = theme::ThemeScalar::token(theme::ScalarToken::border_thin),
                        .radius = theme::ThemeScalar::literal(8.0F),
                    });
                })
                .behavior(
                    widget::visual::opacity,
                    motion::tween(0.24F).easing(motion::ease_out)
                )
                .spring(
                    widget::visual::container.radius,
                    motion::spring().stiffness(280.0F).damping(22.0F)
                )
                .build();

        auto morph_weak = std::weak_ptr<widget::Surface>(morph_box);

        // 2. 组合动画组：parallel(opacity + translate + scale)
        auto hero_card_builder =
            ui.make<widget::Card>()
                .width(scene::fill)
                .child(
                    ui.row(
                          ui.make<widget::Spinner>(),
                          ui.column(
                                ui.make<widget::Label>("组合动画卡片（NanAnimation::play）")
                                    .typography_role(theme::TypographyRole::subtitle),
                                ui.make<widget::Label>(
                                    "开启减弱动效时，在途动画立刻收敛到终态且 Spinner 自动停止逐帧旋转。"
                                )
                                    .typography_role(theme::TypographyRole::caption)
                                    .color_token(theme::ColorToken::muted_foreground)
                                    .text_wrap(theme::TextWrap::wrap)
                                    .width(scene::fill)
                            )
                              .width(scene::fill)
                              .gap(4.0F)
                      )
                        .width(scene::fill)
                        .gap(12.0F)
                        .cross_alignment(widget::LayoutAlignment::center)
                );

        auto entrance_anim = hero_card_builder.group(widget::authoring::parallel(
            widget::authoring::keyframes(
                widget::visual::opacity,
                {
                    {.time = 0.0F, .value = 0.2F},
                    {.time = 0.30F, .value = 1.0F},
                }
            ),
            widget::authoring::keyframes(
                widget::visual::translate,
                {
                    {.time = 0.0F, .value = foundation::NanPoint {0.0F, 18.0F}},
                    {.time = 0.30F, .value = foundation::NanPoint {0.0F, 0.0F}},
                }
            ),
            widget::authoring::keyframes(
                widget::visual::scale,
                {
                    {.time = 0.0F, .value = foundation::NanPoint {0.96F, 0.96F}},
                    {.time = 0.30F, .value = foundation::NanPoint {1.0F, 1.0F}},
                }
            )
        ));
        auto hero_card = hero_card_builder.build();

        return ui.padding(
                     foundation::NanInsets::all(24.0F),
                     ui.column(
                           ui.row(
                                 ui.make<widget::Label>("过渡动画与减弱动效偏好")
                                     .typography_role(theme::TypographyRole::title),
                                 ui.expanded(),
                                 ui.make<widget::Badge>()
                                     .text(status_badge)
                                     .tone(theme::BadgeTone::neutral)
                             )
                               .width(scene::fill)
                               .cross_alignment(widget::LayoutAlignment::center),
                           ui.make<widget::Switch>("启用减弱动效（MotionPreference::reduced）")
                               .checked(reduced_now)
                               .on_change([&themes](bool reduced) {
                                   themes.set_motion_preference(
                                       reduced ? theme::MotionPreference::reduced
                                               : theme::MotionPreference::full
                                   );
                               }),
                           ui.row(
                                 ui.make<widget::Button>("切换透明度与圆角弹簧")
                                     .tone(theme::ButtonTone::primary)
                                     .on_click([&, morph_weak] {
                                         const bool next = !highlighted.peek();
                                         highlighted.set(next);
                                         if (const auto box = morph_weak.lock()) {
                                             widget::property::write(
                                                 *box,
                                                 widget::visual::opacity,
                                                 next ? 0.65F : 1.0F
                                             );
                                             widget::property::write(
                                                 *box,
                                                 widget::visual::container.radius,
                                                 next ? 24.0F : 8.0F
                                             );
                                         }
                                     }),
                                 ui.make<widget::Button>("重放入场动画组")
                                     .treatment(theme::ButtonTreatment::outlined)
                                     .on_click([entrance_anim] { (void)entrance_anim.play(); })
                             )
                               .gap(10.0F),
                           morph_box,
                           hero_card
                       )
                         .width(scene::fill)
                         .max_width(720.0F)
                         .gap(16.0F)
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
            .id = "com.example.nandina.guide07",
            .window = {
                .title = "Guide 07 · 过渡动画与减弱动效",
                .width = 800,
                .height = 520,
            },
        },
        build_motion_page
    );
}
