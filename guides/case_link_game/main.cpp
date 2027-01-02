#include <nandina/app/nan_application.hpp>
#include <nandina/foundation/motion/easing.hpp>
#include <nandina/foundation/motion/spec.hpp>
#include <nandina/reactive/reactive.hpp>
#include <nandina/render/draw_context.hpp>
#include <nandina/scene/control.hpp>
#include <nandina/theme/theme_manager.hpp>
#include <nandina/widget/aspect_ratio.hpp>
#include <nandina/widget/badge.hpp>
#include <nandina/widget/button.hpp>
#include <nandina/widget/controls.hpp>
#include <nandina/widget/dialog.hpp>
#include <nandina/widget/label.hpp>
#include <nandina/widget/pointer_area.hpp>
#include <nandina/widget/progress_bar.hpp>
#include <nandina/widget/surface.hpp>
#include <nandina/widget/visual_property.hpp>

#include <algorithm>
#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <queue>
#include <random>
#include <string>
#include <vector>

namespace
{
    using namespace nandina;

    // ─── 1. 纯 C++ 棋盘与“最多两拐点”寻路器（带外圈一圈虚拟空边界） ────
    constexpr int kRows = 6;
    constexpr int kCols = 8;
    constexpr int kPaddedRows = kRows + 2;
    constexpr int kPaddedCols = kCols + 2;
    constexpr int kTotalPairs = (kRows * kCols) / 2;
    constexpr float kRoundSeconds = 90.0F;

    struct GridCoord {
        int r = 0; // 1..kRows 为棋盘内，0 与 kRows+1 为外圈虚拟通路
        int c = 0; // 1..kCols 为棋盘内，0 与 kCols+1 为外圈虚拟通路
        auto operator==(const GridCoord&) const -> bool = default;
    };

    class LinkBoard {
    public:
        LinkBoard() {
            reset();
        }

        void reset() {
            std::vector<int> pool;
            pool.reserve(kRows * kCols);
            for (int pair = 0; pair < kTotalPairs; ++pair) {
                const int kind = (pair % 8) + 1;
                pool.push_back(kind);
                pool.push_back(kind);
            }
            std::mt19937 rng {std::random_device {}()};
            std::ranges::shuffle(pool, rng);

            for (auto& row: cells_) {
                row.fill(0);
            }
            std::size_t idx = 0;
            for (int r = 1; r <= kRows; ++r) {
                for (int c = 1; c <= kCols; ++c) {
                    cells_[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] = pool[idx++];
                }
            }
            remaining_pairs_ = kTotalPairs;
        }

        void shuffle_remaining() {
            std::vector<int> active;
            for (int r = 1; r <= kRows; ++r) {
                for (int c = 1; c <= kCols; ++c) {
                    if (const int v = at(r, c); v != 0) {
                        active.push_back(v);
                    }
                }
            }
            std::mt19937 rng {std::random_device {}()};
            std::ranges::shuffle(active, rng);
            std::size_t idx = 0;
            for (int r = 1; r <= kRows; ++r) {
                for (int c = 1; c <= kCols; ++c) {
                    if (at(r, c) != 0) {
                        cells_[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] =
                            active[idx++];
                    }
                }
            }
        }

        [[nodiscard]] auto at(int r, int c) const -> int {
            return cells_[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)];
        }

        void clear_pair(GridCoord a, GridCoord b) {
            cells_[static_cast<std::size_t>(a.r)][static_cast<std::size_t>(a.c)] = 0;
            cells_[static_cast<std::size_t>(b.r)][static_cast<std::size_t>(b.c)] = 0;
            remaining_pairs_ = std::max(0, remaining_pairs_ - 1);
        }

        [[nodiscard]] auto remaining_pairs() const noexcept -> int {
            return remaining_pairs_;
        }

        /// BFS 寻找最多 2 次转弯（3 条直线段）的连通折线拐点。
        [[nodiscard]] auto find_link_path(GridCoord start, GridCoord goal) const
            -> std::optional<std::vector<GridCoord>> {
            if (start == goal || at(start.r, start.c) == 0
                || at(start.r, start.c) != at(goal.r, goal.c))
            {
                return std::nullopt;
            }

            static constexpr std::array<std::pair<int, int>, 4> kDirs {{{-1, 0}, {1, 0}, {0, -1}, {0, 1}}};
            struct State {
                int r = 0;
                int c = 0;
                int dir = -1;
                int turns = 0;
                std::vector<GridCoord> corners;
            };

            std::array<std::array<std::array<int, 4>, kPaddedCols>, kPaddedRows> best {};
            for (auto& plane: best) {
                for (auto& row: plane) {
                    row.fill(99);
                }
            }

            std::queue<State> q;
            for (int d = 0; d < 4; ++d) {
                q.push(State {start.r, start.c, d, 0, {start}});
                best[static_cast<std::size_t>(start.r)][static_cast<std::size_t>(start.c)]
                    [static_cast<std::size_t>(d)] = 0;
            }

            while (!q.empty()) {
                auto cur = std::move(q.front());
                q.pop();

                for (int nd = 0; nd < 4; ++nd) {
                    const int next_turns = (nd == cur.dir) ? cur.turns : (cur.turns + 1);
                    if (next_turns > 2) {
                        continue;
                    }
                    int nr = cur.r + kDirs[static_cast<std::size_t>(nd)].first;
                    int nc = cur.c + kDirs[static_cast<std::size_t>(nd)].second;
                    while (nr >= 0 && nr < kPaddedRows && nc >= 0 && nc < kPaddedCols) {
                        if (nr == goal.r && nc == goal.c) {
                            auto path = cur.corners;
                            if (nd != cur.dir) {
                                path.push_back(GridCoord {cur.r, cur.c});
                            }
                            path.push_back(goal);
                            return path;
                        }
                        if (at(nr, nc) != 0) {
                            break;
                        }
                        auto& slot = best[static_cast<std::size_t>(nr)][static_cast<std::size_t>(nc)]
                                         [static_cast<std::size_t>(nd)];
                        if (next_turns < slot) {
                            slot = next_turns;
                            auto next_corners = cur.corners;
                            if (nd != cur.dir) {
                                next_corners.push_back(GridCoord {cur.r, cur.c});
                            }
                            q.push(State {nr, nc, nd, next_turns, std::move(next_corners)});
                        }
                        nr += kDirs[static_cast<std::size_t>(nd)].first;
                        nc += kDirs[static_cast<std::size_t>(nd)].second;
                    }
                }
            }
            return std::nullopt;
        }

    private:
        std::array<std::array<int, kPaddedCols>, kPaddedRows> cells_ {};
        int remaining_pairs_ = kTotalPairs;
    };

    // ─── 2. 自定义折线绘制 + 倒计时驱动覆盖层（指针穿透） ──────────────────
    class LinkPathOverlay final: public scene::NanControl {
    public:
        LinkPathOverlay(): system_(theme::default_design_system_shared()) {}

        /// 覆盖在棋盘上方但完全不拦截鼠标点击。
        [[nodiscard]] auto contains_point(foundation::NanPoint) const -> bool override {
            return false;
        }

        void set_on_tick(std::function<void(float)> cb) {
            on_tick_ = std::move(cb);
        }

        void set_active(bool active) {
            active_ = active;
            if (active_) {
                request_next_frame();
            }
        }

        void show_path(std::vector<GridCoord> corners) {
            path_ = std::move(corners);
            path_ttl_ = 0.28F;
            mark_paint_dirty();
            request_next_frame();
        }

        void on_theme_changed(const theme::ThemeManager& manager) override {
            system_ = manager.design_system_shared();
            appearance_ = manager.appearance();
            mark_paint_dirty();
        }

        void on_process(float dt) override {
            bool keep_running = false;
            if (active_ && on_tick_) {
                on_tick_(dt);
                keep_running = active_;
            }
            if (path_ttl_ > 0.0F) {
                path_ttl_ = std::max(0.0F, path_ttl_ - dt);
                if (path_ttl_ <= 0.0F) {
                    path_.clear();
                }
                mark_paint_dirty();
                if (path_ttl_ > 0.0F) {
                    keep_running = true;
                }
            }
            // 仅活跃期请求下一帧；暂停/结算后自动恢复 FrameMode::on_demand 低功耗休眠
            if (keep_running) {
                request_next_frame();
            }
        }

        void on_draw(render::DrawContext& ctx) override {
            if (path_.size() < 2) {
                return;
            }
            const auto local = local_rect();
            const float pad = 16.0F;
            const float inner_w = std::max(1.0F, local.get_width() - pad * 2.0F);
            const float inner_h = std::max(1.0F, local.get_height() - pad * 2.0F);
            const float cell_w = inner_w / static_cast<float>(kCols);
            const float cell_h = inner_h / static_cast<float>(kRows);

            auto map_point = [&](GridCoord g) {
                const float lx = pad + (static_cast<float>(g.c) - 0.5F) * cell_w;
                const float ly = pad + (static_cast<float>(g.r) - 0.5F) * cell_h;
                return ctx.world_transform().transform_point(foundation::NanPoint {lx, ly});
            };

            const float fade = std::clamp(path_ttl_ / 0.28F, 0.0F, 1.0F);
            const auto color = system_->palette(appearance_).primary.with_alpha(fade * ctx.opacity());
            for (std::size_t i = 0; i + 1 < path_.size(); ++i) {
                ctx.device().draw_line(map_point(path_[i]), map_point(path_[i + 1]), 4.0F, color);
            }
        }

    private:
        std::shared_ptr<const theme::DesignSystem> system_;
        theme::ColorAppearance appearance_ = theme::ColorAppearance::light;
        std::vector<GridCoord> path_;
        float path_ttl_ = 0.0F;
        bool active_ = false;
        std::function<void(float)> on_tick_;
    };

    auto tile_symbol(int kind) -> std::string {
        static constexpr std::array<const char*, 9> kSymbols {
            "", "A", "B", "C", "D", "E", "F", "G", "H"
        };
        return (kind >= 1 && kind <= 8) ? kSymbols[static_cast<std::size_t>(kind)] : "";
    }

    auto tile_color(int kind) -> foundation::NanColor {
        static constexpr std::array<std::uint32_t, 9> kHex {
            0x000000, 0xE11D48, 0xD97706, 0x059669, 0x0284C7,
            0x7C3AED, 0xDB2777, 0x0D9488, 0x4F46E5
        };
        return foundation::NanColor::from_hex(
            (kind >= 1 && kind <= 8) ? kHex[static_cast<std::size_t>(kind)] : 0x64748B
        );
    }

    auto build_link_game_page(const widget::BuildContext& ui)
        -> std::shared_ptr<scene::NanControl> {
        auto board = std::make_shared<LinkBoard>();
        auto& score = ui.signal<int>(0);
        auto& combo = ui.signal<int>(0);
        auto& remaining = ui.signal<int>(kTotalPairs);
        auto& time_left = ui.signal<float>(kRoundSeconds);
        auto& selected = ui.signal<std::optional<GridCoord>>(std::nullopt);
        auto& playing = ui.signal<bool>(true);
        auto& result_title = ui.signal<std::string>("");
        auto& result_body = ui.signal<std::string>("");
        auto& board_version = ui.signal<int>(0);

        auto& progress = ui.computed([&] {
            return std::clamp(time_left.get() / kRoundSeconds, 0.0F, 1.0F);
        });
        auto& score_text = ui.computed([&] { return "得分：" + std::to_string(score.get()); });
        auto& combo_text = ui.computed([&] { return "连击 x" + std::to_string(combo.get()); });
        auto& pairs_text = ui.computed([&] {
            return "剩余对数：" + std::to_string(remaining.get());
        });

        auto overlay = std::make_shared<LinkPathOverlay>();
        overlay->set_width(scene::fill);
        overlay->set_height(scene::fill);

        // 结算弹窗
        auto result_dialog = ui.make<widget::Dialog>().build();
        auto result_dialog_weak = std::weak_ptr<widget::Dialog>(result_dialog);
        auto overlay_weak = std::weak_ptr<LinkPathOverlay>(overlay);

        // 固定槽位数组：消除棋子绝不从 Grid 移除，避免整盘重排错位
        struct TileSlot {
            std::shared_ptr<widget::Surface> surface;
            std::shared_ptr<widget::Label> label;
        };
        auto slots = std::make_shared<std::vector<TileSlot>>();
        slots->reserve(kRows * kCols);

        auto sync_all_slots = [board, slots, &selected, &ui]() {
            const auto sel = selected.peek();
            for (int r = 1; r <= kRows; ++r) {
                for (int c = 1; c <= kCols; ++c) {
                    const auto idx = static_cast<std::size_t>((r - 1) * kCols + (c - 1));
                    const int kind = board->at(r, c);
                    auto& slot = (*slots)[idx];
                    const bool is_sel = sel.has_value() && sel->r == r && sel->c == c;
                    if (kind == 0) {
                        slot.label->set_text("");
                        widget::property::write(*slot.surface, widget::visual::opacity, 0.0F);
                        widget::property::write(
                            *slot.surface,
                            widget::visual::scale,
                            foundation::NanPoint {0.72F, 0.72F}
                        );
                    } else {
                        slot.label->set_text(tile_symbol(kind));
                        slot.surface->set_box_style(theme::BoxStyle {
                            .fill = theme::ThemeColor::literal(
                                tile_color(kind).with_alpha(is_sel ? 0.34F : 0.16F)
                            ),
                            .border = is_sel
                                ? theme::ThemeColor::token(theme::ColorToken::ring)
                                : theme::ThemeColor::literal(tile_color(kind).with_alpha(0.55F)),
                            .border_width = theme::ThemeScalar::literal(is_sel ? 2.5F : 1.5F),
                            .radius = theme::ThemeScalar::token(theme::ScalarToken::radius_md),
                        });
                        widget::property::write(*slot.surface, widget::visual::opacity, 1.0F);
                        widget::property::write(
                            *slot.surface,
                            widget::visual::scale,
                            foundation::NanPoint {1.0F, 1.0F}
                        );
                    }
                }
            }
            (void)ui;
        };

        auto restart_game = [&, board, overlay_weak, result_dialog_weak, sync_all_slots]() {
            board->reset();
            reactive::batch(ui.graph(), [&] {
                score.set(0);
                combo.set(0);
                remaining.set(kTotalPairs);
                time_left.set(kRoundSeconds);
                selected.set(std::nullopt);
                playing.set(true);
                board_version.set(board_version.peek() + 1);
            });
            sync_all_slots();
            if (const auto d = result_dialog_weak.lock()) {
                d->close();
            }
            if (const auto o = overlay_weak.lock()) {
                o->set_active(true);
            }
        };

        result_dialog->set_title("对局结束");
        result_dialog->set_content(
            ui.column(
                  ui.make<widget::Label>(result_title)
                      .typography_role(theme::TypographyRole::subtitle),
                  ui.make<widget::Label>(result_body)
                      .typography_role(theme::TypographyRole::body)
                      .color_token(theme::ColorToken::muted_foreground)
              )
                .gap(8.0F)
                .build()
        );
        result_dialog->set_footer(
            ui.row(
                  ui.expanded(),
                  ui.make<widget::Button>("再来一局")
                      .tone(theme::ButtonTone::primary)
                      .on_click(restart_game)
              )
                .width(scene::fill)
                .build()
        );

        auto finish_game = [&, overlay_weak, result_dialog_weak](bool won) {
            playing.set(false);
            if (const auto o = overlay_weak.lock()) {
                o->set_active(false);
            }
            result_title.set(won ? "恭喜通关！" : "时间到！");
            result_body.set(
                "最终得分：" + std::to_string(score.peek()) + " · 剩余时间："
                + std::to_string(static_cast<int>(time_left.peek())) + "s"
            );
            if (const auto d = result_dialog_weak.lock()) {
                d->open();
            }
        };

        overlay->set_on_tick([&, finish_game](float dt) {
            if (!playing.peek()) {
                return;
            }
            const float next = std::max(0.0F, time_left.peek() - dt);
            time_left.set(next);
            if (next <= 0.0F) {
                finish_game(false);
            }
        });
        overlay->set_active(true);

        // 构建 6×8 棋盘网格
        auto grid = ui.grid(kCols).width(scene::fill).height(scene::fill).gap(6.0F).build();
        for (int r = 1; r <= kRows; ++r) {
            for (int c = 1; c <= kCols; ++c) {
                auto label = ui.make<widget::Label>("")
                                 .typography_role(theme::TypographyRole::subtitle)
                                 .build();
                auto tile_surface =
                    ui.surface(ui.center(label).width(scene::fill).height(scene::fill))
                        .width(scene::fill)
                        .height(scene::fill)
                        .behavior(widget::visual::opacity, motion::tween(0.18F).easing(motion::ease_out))
                        .behavior(widget::visual::scale, motion::tween(0.18F).easing(motion::ease_out))
                        .build();
                slots->push_back(TileSlot {tile_surface, label});

                auto cell_area =
                    ui.make<widget::PointerArea>()
                        .width(scene::fill)
                        .height(scene::fill)
                        .child(tile_surface)
                        .configure([&, r, c, board, overlay_weak, sync_all_slots, finish_game](
                                       widget::PointerArea& area
                                   ) {
                            area.set_on_pointer_down(
                                [&, r, c, board, overlay_weak, sync_all_slots, finish_game](
                                    const scene::MouseButtonEvent& ev
                                ) {
                                    if (ev.button() != scene::MouseButtonEvent::Button::left
                                        || !playing.peek() || board->at(r, c) == 0)
                                    {
                                        return;
                                    }
                                    const GridCoord clicked {r, c};
                                    const auto prev = selected.peek();
                                    if (!prev) {
                                        selected.set(clicked);
                                        sync_all_slots();
                                        return;
                                    }
                                    if (*prev == clicked) {
                                        selected.set(std::nullopt);
                                        sync_all_slots();
                                        return;
                                    }
                                    if (auto path = board->find_link_path(*prev, clicked)) {
                                        board->clear_pair(*prev, clicked);
                                        const int next_combo = combo.peek() + 1;
                                        reactive::batch(ui.graph(), [&] {
                                            selected.set(std::nullopt);
                                            combo.set(next_combo);
                                            score.set(score.peek() + 100 + next_combo * 20);
                                            remaining.set(board->remaining_pairs());
                                        });
                                        if (const auto o = overlay_weak.lock()) {
                                            o->show_path(std::move(*path));
                                        }
                                        sync_all_slots();
                                        if (board->remaining_pairs() == 0) {
                                            finish_game(true);
                                        }
                                    } else {
                                        combo.set(0);
                                        selected.set(clicked);
                                        sync_all_slots();
                                    }
                                }
                            );
                        });
                grid->add(cell_area.build());
            }
        }
        sync_all_slots();

        // 棋盘外留 16px 内边距，确保外圈折线连线不被裁切
        auto stage =
            ui.center(
                  ui.aspect_ratio(
                        static_cast<float>(kCols) / static_cast<float>(kRows),
                        ui.stack(
                              ui.padding(foundation::NanInsets::all(16.0F), grid)
                                  .width(scene::fill)
                                  .height(scene::fill),
                              overlay
                          )
                            .width(scene::fill)
                            .height(scene::fill)
                    )
                      .width(scene::fill)
                      .height(scene::fill)
              )
                .width(scene::fill)
                .height(scene::fill);

        auto progress_bar = ui.make<widget::ProgressBar>().width(scene::fill).build();
        ui.bind(progress_bar, &widget::ProgressBar::set_value, progress);

        return ui.padding(
                     foundation::NanInsets::all(20.0F),
                     ui.column(
                           ui.row(
                                 ui.make<widget::Label>("连连看")
                                     .typography_role(theme::TypographyRole::title),
                                 ui.make<widget::Badge>()
                                     .text(score_text)
                                     .tone(theme::BadgeTone::primary),
                                 ui.make<widget::Badge>()
                                     .text(combo_text)
                                     .tone(theme::BadgeTone::success),
                                 ui.make<widget::Label>(pairs_text)
                                     .typography_role(theme::TypographyRole::caption)
                                     .color_token(theme::ColorToken::muted_foreground),
                                 ui.expanded(),
                                 ui.make<widget::Button>("洗牌")
                                     .treatment(theme::ButtonTreatment::outlined)
                                     .on_click([&, board, sync_all_slots] {
                                         if (!playing.peek()) {
                                             return;
                                         }
                                         board->shuffle_remaining();
                                         selected.set(std::nullopt);
                                         sync_all_slots();
                                     }),
                                 ui.make<widget::Button>("重开")
                                     .tone(theme::ButtonTone::primary)
                                     .on_click(restart_game)
                             )
                               .width(scene::fill)
                               .gap(10.0F)
                               .cross_alignment(widget::LayoutAlignment::center),
                           progress_bar,
                           ui.expanded(stage),
                           result_dialog
                       )
                         .width(scene::fill)
                         .height(scene::fill)
                         .gap(12.0F)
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
            .id = "com.example.nandina.case_link_game",
            .window = {
                .title = "案例 2 · 连连看小游戏",
                .width = 860,
                .height = 680,
            },
        },
        build_link_game_page
    );
}
