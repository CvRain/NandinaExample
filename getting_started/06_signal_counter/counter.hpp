#pragma once

#include <nandina/reactive/batch.hpp>
#include <nandina/widget/controls.hpp>

#include <algorithm>
#include <format>
#include <memory>

namespace signal_counter {
    namespace widget = nandina::widget;
    inline constexpr int goal = 10;

    struct Controls {
        std::shared_ptr<widget::Label> readout;
        std::shared_ptr<widget::ProgressBar> progress;
        std::shared_ptr<widget::Button> add;
        std::shared_ptr<widget::Button> switch_step;
        std::shared_ptr<widget::Button> reset;
    };

    inline auto make_controls(const widget::BuildContext& ui, auto report) -> Controls {
        // 信号和派生值由页面作用域持有，回调不保存临时 BuildContext 的引用。
        auto& count = ui.signal_value(0);
        auto& step = ui.signal_value(1);
        auto& text = ui.computed([&count] {
            return std::format("Count: {} / {}", count.get(), goal);
        });
        auto& fraction = ui.computed([&count] { return static_cast<float>(count.get()) / goal; });
        auto& full = ui.computed([&count] { return count.get() == goal; });
        auto& add_text = ui.computed([&step] { return std::format("Add {}", step.get()); });

        // 界面用绑定更新。Effect 把初始状态和每次提交的结果交给入口处的日志回调。
        (void)ui.effect([&count, &step, report] { report(count.get(), step.get()); });

        const auto readout = ui.make<widget::Label>()
                                 .typography_role(nandina::theme::TypographyRole::heading)
                                 .bind_text(text)
                                 .build();
        const auto progress = ui.make<widget::ProgressBar>().width(widget::authoring::fill).build();
        progress->set_label("Count");
        ui.bind(progress, &widget::ProgressBar::set_value, fraction);

        const auto add = ui.make<widget::Button>()
                             .on_click([&count, &step] {
                                 // 事件只需要读出此刻的步长，无需跟踪依赖。
                                 count.update([delta = step.peek()](int& value) {
                                     value = std::min(value + delta, goal);
                                 });
                             })
                             .build();
        ui.bind(add, &widget::Button::set_text, add_text);
        ui.bind(add, &widget::Button::set_disabled, full);

        const auto switch_step = ui.make<widget::Button>("Switch step")
                                     .treatment(nandina::theme::ButtonTreatment::outlined)
                                     .on_click([&step] { step.set(step.peek() == 1 ? 5 : 1); })
                                     .build();
        const auto reset = ui.make<widget::Button>("Reset")
                               .treatment(nandina::theme::ButtonTreatment::outlined)
                               .on_click([&graph = ui.graph(), &count, &step] {
                                   // 一次提交两项修改，避免观察到计数已清零、步长仍为 5 的中间态。
                                   nandina::reactive::batch(graph, [&] {
                                       count.set(0);
                                       step.set(1);
                                   });
                               })
                               .build();
        return {readout, progress, add, switch_step, reset};
    }
}
