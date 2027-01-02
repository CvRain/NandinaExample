#include <nandina/app/nan_application.hpp>
#include <nandina/foundation/input.hpp>
#include <nandina/reactive/event.hpp>
#include <nandina/render/draw_context.hpp>
#include <nandina/scene/control.hpp>
#include <nandina/scene/input_event.hpp>
#include <nandina/semantics/semantics.hpp>
#include <nandina/theme/design_system.hpp>
#include <nandina/theme/theme_manager.hpp>
#include <nandina/widget/button.hpp>
#include <nandina/widget/card.hpp>
#include <nandina/widget/controls.hpp>
#include <nandina/widget/label.hpp>
#include <nandina/widget/switch.hpp>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <functional>
#include <memory>
#include <string>

namespace custom_demo
{
    using namespace nandina;

    /// 主题感知、支持指针/键盘/无障碍语义的自定义分段评分控件。
    class StepGauge final: public scene::NanControl {
    public:
        explicit StepGauge(int max_steps = 5, int value = 3):
            max_steps_(std::max(1, max_steps)),
            value_(std::clamp(value, 0, std::max(1, max_steps))),
            system_(theme::default_design_system_shared()) {}

        [[nodiscard]] static auto create(int max_steps = 5, int value = 3)
            -> std::shared_ptr<StepGauge> {
            return std::make_shared<StepGauge>(max_steps, value);
        }

        void set_value(int next) {
            const int clamped = std::clamp(next, 0, max_steps_);
            if (clamped == value_) {
                return;
            }
            value_ = clamped;
            mark_paint_dirty();
            mark_semantics_dirty();
        }

        [[nodiscard]] auto value() const noexcept -> int {
            return value_;
        }

        [[nodiscard]] auto max_steps() const noexcept -> int {
            return max_steps_;
        }

        void set_on_change(std::function<void(int)> callback) {
            on_change_ = std::move(callback);
        }

        [[nodiscard]] auto value_changed() const noexcept -> const reactive::Event<int>& {
            return value_changed_;
        }

        [[nodiscard]] auto is_focusable() const -> bool override {
            return true;
        }

        // ─── 1. 接入 ThemeManager（共享不可变快照，不按值拷贝 DesignSystem）───
        void on_theme_changed(const theme::ThemeManager& manager) override {
            system_ = manager.design_system_shared();
            appearance_ = manager.appearance();
            reduced_motion_ = manager.reduced_motion();
            mark_paint_dirty();
        }

        void on_theme_motion_changed(const theme::ThemeManager& manager) override {
            reduced_motion_ = manager.reduced_motion();
        }

        void on_theme_context_removed() override {
            system_ = theme::default_design_system_shared();
            appearance_ = theme::ColorAppearance::light;
            reduced_motion_ = false;
            mark_paint_dirty();
        }

        // ─── 2. 测量、自绘与输入 ────────────────────────────────────────────
        auto on_measure(foundation::NanLayoutConstraints constraints)
            -> foundation::NanSize override {
            const float step_w = 28.0F;
            const float gap = 8.0F;
            const float desired_w =
                static_cast<float>(max_steps_) * step_w + static_cast<float>(max_steps_ - 1) * gap
                + 16.0F;
            const float desired_h = 36.0F;
            return constraints.constrain(foundation::NanSize {desired_w, desired_h});
        }

        void on_draw(render::DrawContext& ctx) override {
            const auto& palette = system_->palette(appearance_);
            const float alpha = ctx.opacity();
            const auto local = local_rect();
            const auto origin = ctx.world_transform().transform_point(
                foundation::NanPoint {local.get_x(), local.get_y()}
            );

            // 焦点环（聚焦态绘制）
            if (focused_) {
                const auto ring_rect = foundation::NanRect::from_xywh(
                    origin.get_x(),
                    origin.get_y(),
                    local.get_width(),
                    local.get_height()
                );
                ctx.device().draw_rounded_rect_outline(
                    ring_rect,
                    8.0F,
                    2.0F,
                    palette.ring.with_alpha(palette.ring.alpha() * alpha)
                );
            }

            const float pad_x = 8.0F;
            const float gap = 8.0F;
            const float total_w = std::max(0.0F, local.get_width() - pad_x * 2.0F);
            const float cell_w =
                (total_w - gap * static_cast<float>(max_steps_ - 1)) / static_cast<float>(max_steps_);
            const float bar_h = 18.0F;
            const float bar_y = origin.get_y() + (local.get_height() - bar_h) * 0.5F;

            for (int i = 0; i < max_steps_; ++i) {
                const float x = origin.get_x() + pad_x + static_cast<float>(i) * (cell_w + gap);
                const bool filled = (i < value_);
                const auto fill = filled ? palette.primary : palette.muted;
                ctx.device().draw_rounded_rect(
                    foundation::NanRect::from_xywh(x, bar_y, std::max(4.0F, cell_w), bar_h),
                    5.0F,
                    fill.with_alpha(fill.alpha() * alpha)
                );
            }
        }

        auto on_input(scene::InputEvent& event) -> bool override {
            if (event.type() == scene::EventType::focus_enter) {
                focused_ = true;
                mark_paint_dirty();
                mark_semantics_dirty();
                return false;
            }
            if (event.type() == scene::EventType::focus_leave) {
                focused_ = false;
                mark_paint_dirty();
                mark_semantics_dirty();
                return false;
            }
            if (event.type() == scene::EventType::mouse_button) {
                const auto& mouse = static_cast<const scene::MouseButtonEvent&>(event);
                if (mouse.button() == scene::MouseButtonEvent::Button::left && mouse.is_pressed()) {
                    (void)request_focus();
                    const auto local = to_local(mouse.screen_pos());
                    const float ratio =
                        std::clamp(local.get_x() / std::max(1.0F, size().get_width()), 0.0F, 1.0F);
                    const int picked = std::clamp(
                        static_cast<int>(std::ceil(ratio * static_cast<float>(max_steps_))),
                        1,
                        max_steps_
                    );
                    commit_user_value(picked);
                    return true;
                }
            }
            if (event.type() == scene::EventType::key) {
                const auto& key = static_cast<const scene::KeyEvent&>(event);
                if (!key.is_press_or_repeat()) {
                    return false;
                }
                if (key.logical_key() == foundation::LogicalKey::right
                    || key.logical_key() == foundation::LogicalKey::up)
                {
                    commit_user_value(value_ + 1);
                    return true;
                }
                if (key.logical_key() == foundation::LogicalKey::left
                    || key.logical_key() == foundation::LogicalKey::down)
                {
                    commit_user_value(value_ - 1);
                    return true;
                }
                if (key.logical_key() == foundation::LogicalKey::home) {
                    commit_user_value(0);
                    return true;
                }
                if (key.logical_key() == foundation::LogicalKey::end) {
                    commit_user_value(max_steps_);
                    return true;
                }
            }
            return false;
        }

        // ─── 3. 无障碍语义声明与动作执行一一对应 ────────────────────────────
        [[nodiscard]] auto semantics_properties() const -> semantics::Properties override {
            semantics::Properties props;
            props.role = semantics::Role::slider;
            props.label = "满意度评分";
            props.value = std::to_string(value_) + " / " + std::to_string(max_steps_);
            props.state.focusable = true;
            props.state.focused = focused_;
            props.actions = semantics::Action::focus | semantics::Action::increment
                | semantics::Action::decrement | semantics::Action::set_value;
            return props;
        }

        auto on_semantics_action(const semantics::ActionRequest& request) -> bool override {
            if (request.action == semantics::Action::focus) {
                request_focus();
                return true;
            }
            if (request.action == semantics::Action::increment) {
                commit_user_value(value_ + 1);
                return true;
            }
            if (request.action == semantics::Action::decrement) {
                commit_user_value(value_ - 1);
                return true;
            }
            if (request.action == semantics::Action::set_value) {
                int parsed = 0;
                const auto* begin = request.value.data();
                const auto* end = begin + request.value.size();
                if (std::from_chars(begin, end, parsed).ec == std::errc {}) {
                    commit_user_value(parsed);
                    return true;
                }
            }
            return false;
        }

    private:
        void commit_user_value(int next) {
            const int clamped = std::clamp(next, 0, max_steps_);
            if (clamped == value_) {
                return;
            }
            value_ = clamped;
            mark_paint_dirty();
            mark_semantics_dirty();

            // owner-release 安全：回调内若销毁自身节点也不会悬垂
            auto keep_alive = shared_from_this();
            auto cb = on_change_;
            if (cb) {
                cb(clamped);
            }
            value_changed_.emit(clamped);
        }

        int max_steps_ = 5;
        int value_ = 3;
        bool focused_ = false;
        std::shared_ptr<const theme::DesignSystem> system_;
        theme::ColorAppearance appearance_ = theme::ColorAppearance::light;
        bool reduced_motion_ = false;
        std::function<void(int)> on_change_;
        reactive::Event<int> value_changed_;
    };
} // namespace custom_demo

// ─── 4. 特化 ComponentTraits<T> 接入 ui.make<StepGauge>(...) DSL ──────────
namespace nandina::widget
{
    template<>
    struct ComponentTraits<custom_demo::StepGauge> {
        [[nodiscard]] static auto make(const BuildContext&, int max_steps = 5, int value = 3)
            -> authoring::NodeBuilder<custom_demo::StepGauge> {
            return authoring::make<custom_demo::StepGauge>(max_steps, value);
        }

        [[nodiscard]] static auto
        make(const BuildContext& ui, reactive::Signal<int>& value, int max_steps = 5)
            -> authoring::NodeBuilder<custom_demo::StepGauge> {
            auto builder = authoring::make<custom_demo::StepGauge>(max_steps, value.get());
            const auto node = builder.build();
            ui.bind(node, &custom_demo::StepGauge::set_value, value);
            ui.connect(node->value_changed(), [&value](int next) {
                if (value.peek() != next) {
                    value.set(next);
                }
            });
            return builder;
        }
    };
} // namespace nandina::widget

auto main() -> int {
    using namespace nandina;

    return app::run(
        app::RunConfig {
            .id = "com.example.nandina.guide10",
            .window = {
                .title = "Guide 10 · 自定义组件（StepGauge）",
                .width = 640,
                .height = 380,
            },
        },
        [](const widget::BuildContext& ui) {
            auto& score = ui.signal<int>(3);
            auto& score_text = ui.computed([&] {
                return "当前评分：" + std::to_string(score.get()) + " / 5（支持点击与方向键调节）";
            });
            auto& themes = ui.theme_manager();
            auto& dark_now = ui.computed([&] { return ui.theme_state().is_dark(); });

            return ui.padding(
                         foundation::NanInsets::all(24.0F),
                         ui.column(
                               ui.make<widget::Label>("自定义组件 StepGauge")
                                   .typography_role(theme::TypographyRole::title),
                               ui.make<widget::Card>()
                                   .width(scene::fill)
                                   .child(
                                       ui.column(
                                             ui.make<custom_demo::StepGauge>(score, 5)
                                                 .width(240.0F),
                                             ui.make<widget::Label>(score_text)
                                                 .typography_role(theme::TypographyRole::caption)
                                                 .color_token(theme::ColorToken::muted_foreground),
                                             ui.row(
                                                   ui.make<widget::Button>("归零")
                                                       .treatment(theme::ButtonTreatment::outlined)
                                                       .on_click([&] { score.set(0); }),
                                                   ui.make<widget::Button>("满分")
                                                       .tone(theme::ButtonTone::primary)
                                                       .on_click([&] { score.set(5); }),
                                                   ui.expanded(),
                                                   ui.make<widget::Switch>("暗色模式")
                                                       .checked(dark_now)
                                                       .on_change([&themes](bool dark) {
                                                           (void)themes.set_appearance_preference(
                                                               dark ? theme::ThemePreference::dark
                                                                    : theme::ThemePreference::light
                                                           );
                                                       })
                                               )
                                                 .width(scene::fill)
                                                 .gap(8.0F)
                                                 .cross_alignment(widget::LayoutAlignment::center)
                                         )
                                           .width(scene::fill)
                                           .gap(12.0F)
                                   )
                           )
                             .width(scene::fill)
                             .gap(14.0F)
                     )
                .width(scene::fill)
                .height(scene::fill)
                .build();
        }
    );
}
