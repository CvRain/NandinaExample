#include <nandina/app/nan_application.hpp>
#include <nandina/app/nan_page.hpp>
#include <nandina/reactive/reactive.hpp>
#include <nandina/widget/alert.hpp>
#include <nandina/widget/badge.hpp>
#include <nandina/widget/button.hpp>
#include <nandina/widget/card.hpp>
#include <nandina/widget/controls.hpp>
#include <nandina/widget/empty_state.hpp>
#include <nandina/widget/label.hpp>
#include <nandina/widget/progress_bar.hpp>
#include <nandina/widget/skeleton.hpp>
#include <nandina/widget/spinner.hpp>

#include <chrono>
#include <exception>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace
{
    using namespace nandina;

    enum class LoadState { idle, loading, ready, empty, error };
    enum class DemoScenario { success, empty_result, failure };

    class AsyncLoaderPage final: public app::Page<> {
    public:
        auto build(app::PageContext& ctx) -> std::shared_ptr<scene::NanNode2D> override {
            const auto& ui = ctx.ui();
            auto& async = ctx.async_scope();
            auto& dispatcher = ctx.dispatcher();

            auto& state = ui.signal<LoadState>(LoadState::idle);
            auto& progress = ui.signal<float>(0.0F);
            auto& items = ui.signal<std::vector<std::string>>();
            auto& error_message = ui.signal<std::string>("");
            auto& scenario = ui.signal<DemoScenario>(DemoScenario::success);

            auto& is_loading = ui.computed([&] { return state.get() == LoadState::loading; });
            auto& is_ready = ui.computed([&] { return state.get() == LoadState::ready; });
            auto& is_empty = ui.computed([&] { return state.get() == LoadState::empty; });
            auto& is_error = ui.computed([&] { return state.get() == LoadState::error; });
            auto& progress_text = ui.computed([&] {
                return "正在后台加载：" + std::to_string(static_cast<int>(progress.get() * 100.0F))
                    + "%";
            });

            // 作用域存活令牌：用于节流进度汇报回 UI 线程时防页面销毁悬垂
            auto scope_lifetime = ui.scope().lifetime();

            auto start_load = [&, scope_lifetime](DemoScenario target_scenario) {
                scenario.set(target_scenario);
                reactive::batch(ui.graph(), [&] {
                    state.set(LoadState::loading);
                    progress.set(0.0F);
                    error_message.set("");
                });

                async.run(
                    [target_scenario, &dispatcher, &progress, scope_lifetime](
                        app::CancellationToken token
                    ) -> std::vector<std::string> {
                        // 后台线程：分步模拟耗时任务，按步长节流回报进度并检查取消令牌
                        constexpr int kSteps = 10;
                        for (int step = 1; step <= kSteps; ++step) {
                            if (token.stop_requested()) {
                                return {};
                            }
                            std::this_thread::sleep_for(std::chrono::milliseconds(80));
                            const float ratio = static_cast<float>(step) / static_cast<float>(kSteps);
                            (void)dispatcher.post([scope_lifetime, &progress, ratio] {
                                if (!scope_lifetime.expired()) {
                                    progress.set(ratio);
                                }
                            });
                        }

                        if (target_scenario == DemoScenario::failure) {
                            throw std::runtime_error("模拟网络超时：无法连接远程索引服务");
                        }
                        if (target_scenario == DemoScenario::empty_result) {
                            return {};
                        }
                        return {
                            "构建产物 #1042 · Linux x86_64 Release",
                            "构建产物 #1043 · Windows MSVC x64 Release",
                            "构建产物 #1044 · 文档静态快照",
                        };
                    },
                    [&](std::expected<std::vector<std::string>, std::exception_ptr> outcome) {
                        // UI 线程回调：AsyncScope 保证页面离开或新一轮覆盖后不会进入此处
                        if (!outcome) {
                            try {
                                std::rethrow_exception(outcome.error());
                            } catch (const std::exception& ex) {
                                error_message.set(ex.what());
                            } catch (...) {
                                error_message.set("发生未知后台错误");
                            }
                            state.set(LoadState::error);
                            return;
                        }
                        if (outcome->empty()) {
                            items.set({});
                            state.set(LoadState::empty);
                            return;
                        }
                        items.set(std::move(*outcome));
                        state.set(LoadState::ready);
                    }
                );
            };

            auto cancel_load = [&] {
                async.clear();
                state.set(LoadState::idle);
                progress.set(0.0F);
            };

            auto toolbar =
                ui.wrap(
                      ui.make<widget::Button>("模拟成功加载")
                          .tone(theme::ButtonTone::primary)
                          .on_click([start_load] { start_load(DemoScenario::success); }),
                      ui.make<widget::Button>("模拟空结果")
                          .treatment(theme::ButtonTreatment::outlined)
                          .on_click([start_load] { start_load(DemoScenario::empty_result); }),
                      ui.make<widget::Button>("模拟网络错误")
                          .tone(theme::ButtonTone::danger)
                          .treatment(theme::ButtonTreatment::tonal)
                          .on_click([start_load] { start_load(DemoScenario::failure); }),
                      ui.make<widget::Button>("取消当前任务")
                          .treatment(theme::ButtonTreatment::ghost)
                          .disabled(ui.computed([&] { return !is_loading.get(); }))
                          .on_click(cancel_load)
                  )
                    .width(scene::fill)
                    .gap(8.0F);

            auto loading_view = ui.when(is_loading, [&](widget::BuildContext b) {
                return b.make<widget::Card>()
                    .width(scene::fill)
                    .child(
                        b.column(
                             b.row(
                                  b.make<widget::Spinner>(),
                                  b.make<widget::Label>(progress_text)
                                      .typography_role(theme::TypographyRole::label)
                              )
                                 .gap(10.0F)
                                 .cross_alignment(widget::LayoutAlignment::center),
                             b.make<widget::ProgressBar>(progress).width(scene::fill),
                             b.make<widget::Skeleton>(widget::SkeletonVariant::text, 3)
                                 .width(scene::fill)
                         )
                            .width(scene::fill)
                            .gap(12.0F)
                    );
            });

            auto ready_view = ui.when(is_ready, [&](widget::BuildContext b) {
                return b.make<widget::Card>()
                    .width(scene::fill)
                    .child(
                        b.column(
                             b.make<widget::Label>("加载结果")
                                 .typography_role(theme::TypographyRole::subtitle),
                             b.for_each(
                                 items,
                                 [](const std::string& row) { return row; },
                                 [](widget::BuildContext item_ui, const std::string& row) {
                                     return item_ui.make<widget::Label>("• " + row)
                                         .width(scene::fill);
                                 }
                             )
                         )
                            .width(scene::fill)
                            .gap(8.0F)
                    );
            });

            auto empty_view = ui.when(is_empty, [&](widget::BuildContext b) {
                return b.make<widget::EmptyState>(
                            "没有找到符合条件的构建记录",
                            "尝试切换筛选条件或点击下方按钮重新拉取。"
                        )
                    .width(scene::fill)
                    .configure([start_load](widget::EmptyState& es) {
                        es.set_action(
                            widget::Button::create("重新拉取示例数据")
                        );
                    });
            });

            auto error_view = ui.when(is_error, [&](widget::BuildContext b) {
                return b.column(
                            b.make<widget::Alert>(
                                 theme::AlertTone::error,
                                 "拉取失败",
                                 error_message.peek()
                             )
                                .width(scene::fill),
                            b.row(
                                 b.make<widget::Button>("重试")
                                     .tone(theme::ButtonTone::primary)
                                     .on_click([start_load, &scenario] {
                                         start_load(scenario.peek());
                                     })
                             )
                        )
                    .width(scene::fill)
                    .gap(10.0F);
            });

            return ui.padding(
                         foundation::NanInsets::all(24.0F),
                         ui.column(
                               ui.make<widget::Label>("异步后台任务与四态加载反馈")
                                   .typography_role(theme::TypographyRole::title),
                               ui.make<widget::Label>(
                                   "后台线程轮询 CancellationToken，经 UiDispatcher 节流回报进度，页面离场自动取消。"
                               )
                                   .typography_role(theme::TypographyRole::caption)
                                   .color_token(theme::ColorToken::muted_foreground),
                               toolbar,
                               loading_view,
                               ready_view,
                               empty_view,
                               error_view
                           )
                             .width(scene::fill)
                             .max_width(720.0F)
                             .gap(14.0F)
                     )
                .width(scene::fill)
                .height(scene::fill)
                .build();
        }
    };
} // namespace

auto main() -> int {
    using namespace nandina;

    return app::run<AsyncLoaderPage>(app::RunConfig {
        .id = "com.example.nandina.guide06",
        .window = {
            .title = "Guide 06 · 异步任务与加载反馈",
            .width = 820,
            .height = 560,
        },
    });
}
