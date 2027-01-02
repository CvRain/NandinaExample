#include <nandina/app/nan_application.hpp>
#include <nandina/reactive/reactive.hpp>
#include <nandina/widget/badge.hpp>
#include <nandina/widget/button.hpp>
#include <nandina/widget/chip.hpp>
#include <nandina/widget/command_palette.hpp>
#include <nandina/widget/controls.hpp>
#include <nandina/widget/data_table.hpp>
#include <nandina/widget/empty_state.hpp>
#include <nandina/widget/label.hpp>
#include <nandina/widget/select.hpp>
#include <nandina/widget/sheet.hpp>
#include <nandina/widget/text_area.hpp>
#include <nandina/widget/text_field.hpp>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace
{
    using namespace nandina;

    struct TaskItem {
        std::uint64_t id = 0;
        std::string title;
        std::string status; // "todo" | "doing" | "done"
        std::string priority; // "P0" | "P1" | "P2"
        std::string due_date;
        std::string notes;
    };

    auto contains_icase(std::string_view haystack, std::string_view needle) -> bool {
        if (needle.empty()) {
            return true;
        }
        auto lower = [](unsigned char c) { return static_cast<char>(std::tolower(c)); };
        std::string h(haystack.size(), '\0');
        std::string n(needle.size(), '\0');
        std::ranges::transform(haystack, h.begin(), lower);
        std::ranges::transform(needle, n.begin(), lower);
        return h.find(n) != std::string::npos;
    }

    // ─── 1. 支持过滤、原地编辑与新增的任务行模型 ─────────────────────────
    class TaskRowModel final: public widget::TypedRowModelBase<TaskRowModel> {
    public:
        TaskRowModel() {
            const char* statuses[] = {"todo", "doing", "done"};
            const char* priorities[] = {"P0", "P1", "P2"};
            all_.reserve(120);
            for (std::uint64_t i = 1; i <= 120; ++i) {
                all_.push_back(TaskItem {
                    .id = 5000 + i,
                    .title = "桌面端需求 #" + std::to_string(i) + "：完善组件交互与文档",
                    .status = statuses[i % 3],
                    .priority = priorities[i % 3],
                    .due_date = "2027-01-" + std::string(i % 28 + 1 < 10 ? "0" : "")
                        + std::to_string(i % 28 + 1),
                    .notes = "可通过右侧 Sheet 抽屉修改任务标题、状态和备注。",
                });
            }
            rebuild_filter();
        }

        [[nodiscard]] auto row_count() const noexcept -> std::size_t override {
            return visible_.size();
        }

        [[nodiscard]] auto row_id(const std::size_t row) const -> widget::RowId override {
            return widget::RowId {all_.at(visible_.at(row)).id};
        }

        [[nodiscard]] auto at(const std::size_t row) const -> const TaskItem& {
            return all_.at(visible_.at(row));
        }

        [[nodiscard]] auto find_by_id(widget::RowId id) const -> const TaskItem* {
            for (const auto& item: all_) {
                if (item.id == id.value) {
                    return &item;
                }
            }
            return nullptr;
        }

        void set_filter(std::string query, std::string status_filter) {
            query_ = std::move(query);
            status_filter_ = std::move(status_filter);
            rebuild_filter();
            notify_reset();
        }

        /// 原地更新单条任务：若仍满足筛选条件则仅发 notify_data_changed，否则 notify_reset。
        void update_task(
            widget::RowId id,
            std::string title,
            std::string status,
            std::string notes
        ) {
            for (auto& item: all_) {
                if (item.id == id.value) {
                    item.title = std::move(title);
                    item.status = std::move(status);
                    item.notes = std::move(notes);
                    break;
                }
            }
            for (std::size_t row = 0; row < visible_.size(); ++row) {
                const auto& item = all_.at(visible_[row]);
                if (item.id == id.value) {
                    if (matches(item)) {
                        notify_data_changed(widget::RowRange {row, row + 1});
                        return;
                    }
                    break;
                }
            }
            rebuild_filter();
            notify_reset();
        }

        auto add_task(std::string title) -> widget::RowId {
            const auto next_id = all_.empty() ? 5001ULL : (all_.back().id + 1ULL);
            all_.insert(
                all_.begin(),
                TaskItem {
                    .id = next_id,
                    .title = std::move(title),
                    .status = "todo",
                    .priority = "P1",
                    .due_date = "2027-01-15",
                    .notes = "新建任务草稿",
                }
            );
            rebuild_filter();
            notify_reset();
            return widget::RowId {next_id};
        }

    private:
        [[nodiscard]] auto matches(const TaskItem& item) const -> bool {
            if (!status_filter_.empty() && item.status != status_filter_) {
                return false;
            }
            return contains_icase(item.title, query_);
        }

        void rebuild_filter() {
            visible_.clear();
            for (std::size_t i = 0; i < all_.size(); ++i) {
                if (matches(all_[i])) {
                    visible_.push_back(i);
                }
            }
        }

        std::vector<TaskItem> all_;
        std::vector<std::size_t> visible_;
        std::string query_;
        std::string status_filter_;
    };

    // ─── 2. 状态徽章列委托 ─────────────────────────────────────────────────
    class TaskStatusCell final: public widget::Surface {
    public:
        explicit TaskStatusCell(const widget::BuildContext& ui): Surface(ui.theme()) {
            set_width(scene::fill);
            set_height(scene::fill);
            set_padding(foundation::NanInsets::symmetric(8.0F, 0.0F));
            badge_ = ui.make<widget::Badge>("").build();
            set_child(
                ui.row(badge_)
                    .width(scene::fill)
                    .height(scene::fill)
                    .cross_alignment(widget::LayoutAlignment::center)
                    .build()
            );
        }

        void apply(const std::string& status, const widget::ItemState& state) {
            set_box_style(theme::BoxStyle {
                .fill = state.selected
                    ? theme::ThemeColor::token(theme::ColorToken::accent)
                    : theme::ThemeColor::transparent(theme::ColorToken::background),
                .border = state.current
                    ? theme::ThemeColor::token(theme::ColorToken::ring)
                    : theme::ThemeColor::transparent(theme::ColorToken::border),
                .border_width = state.current
                    ? theme::ThemeScalar::token(theme::ScalarToken::border_thin)
                    : theme::ThemeScalar::literal(0.0F),
                .radius = theme::ThemeScalar::literal(0.0F),
            });
            if (status == "done") {
                badge_->set_text("已完成");
                badge_->set_tone(theme::BadgeTone::success);
            } else if (status == "doing") {
                badge_->set_text("进行中");
                badge_->set_tone(theme::BadgeTone::primary);
            } else {
                badge_->set_text("待办");
                badge_->set_tone(theme::BadgeTone::neutral);
            }
        }

    private:
        std::shared_ptr<widget::Badge> badge_;
    };

    class TaskStatusDelegate final: public widget::TypedItemDelegate<TaskRowModel> {
    protected:
        auto create_typed(
            const widget::BuildContext& ui,
            const TaskRowModel& model,
            const widget::ItemBinding& binding
        ) -> std::shared_ptr<scene::NanControl> override {
            auto cell = std::make_shared<TaskStatusCell>(ui);
            cell->apply(model.at(binding.model_row).status, binding.state);
            return cell;
        }

        void update_typed(
            scene::NanControl& control,
            const TaskRowModel& model,
            const widget::ItemBinding& binding
        ) override {
            static_cast<TaskStatusCell&>(control).apply(
                model.at(binding.model_row).status,
                binding.state
            );
        }
    };

    auto build_workbench_page(const widget::BuildContext& ui)
        -> std::shared_ptr<scene::NanControl> {
        auto model = std::make_shared<TaskRowModel>();

        auto& query = ui.signal<std::string>("");
        auto& status_filter = ui.signal<std::string>(""); // "" = 全部
        auto& visible_count = ui.signal<std::size_t>(model->row_count());

        auto& editing_id = ui.signal<std::optional<widget::RowId>>(std::nullopt);
        auto& draft_title = ui.signal<std::string>("");
        auto& draft_status_idx = ui.signal<int>(0);
        auto& draft_notes = ui.signal<std::string>("");

        auto& is_empty = ui.computed([&] { return visible_count.get() == 0; });
        auto& count_label = ui.computed([&] {
            return "当前匹配 " + std::to_string(visible_count.get()) + " 条任务";
        });

        auto apply_filter = [&, model]() {
            model->set_filter(query.peek(), status_filter.peek());
            visible_count.set(model->row_count());
        };

        // ─── 3. 右侧详情编辑抽屉 Sheet ────────────────────────────────────
        const std::vector<std::string> status_values {"todo", "doing", "done"};
        const std::vector<std::string> status_labels {"待办", "进行中", "已完成"};

        auto sheet = ui.make<widget::Sheet>(widget::SheetSide::right, "编辑任务详情").build();
        auto sheet_weak = std::weak_ptr<widget::Sheet>(sheet);
        sheet->set_extent(400.0F);
        sheet->set_content(
            ui.column(
                  ui.make<widget::Label>("任务标题").typography_role(theme::TypographyRole::label),
                  ui.make<widget::TextField>(draft_title, "输入任务标题").width(scene::fill),
                  ui.make<widget::Label>("当前状态").typography_role(theme::TypographyRole::label),
                  ui.make<widget::Select>(draft_status_idx, status_labels).width(scene::fill),
                  ui.make<widget::Label>("备注说明").typography_role(theme::TypographyRole::label),
                  ui.make<widget::TextArea>(draft_notes, "补充任务背景…")
                      .width(scene::fill)
                      .height(120.0F)
              )
                .width(scene::fill)
                .gap(10.0F)
                .build()
        );
        sheet->set_footer(
            ui.row(
                  ui.expanded(),
                  ui.make<widget::Button>("取消")
                      .treatment(theme::ButtonTreatment::outlined)
                      .on_click([sheet_weak] {
                          if (const auto s = sheet_weak.lock()) {
                              s->close();
                          }
                      }),
                  ui.make<widget::Button>("保存修改")
                      .tone(theme::ButtonTone::primary)
                      .on_click([&, model, status_values, sheet_weak] {
                          if (const auto id = editing_id.peek()) {
                              const int idx = std::clamp(draft_status_idx.peek(), 0, 2);
                              model->update_task(
                                  *id,
                                  draft_title.peek(),
                                  status_values[static_cast<std::size_t>(idx)],
                                  draft_notes.peek()
                              );
                              visible_count.set(model->row_count());
                          }
                          if (const auto s = sheet_weak.lock()) {
                              s->close();
                          }
                      })
              )
                .width(scene::fill)
                .gap(8.0F)
                .build()
        );

        auto open_editor = [&, model, status_values, sheet_weak](widget::RowId id) {
            const auto* task = model->find_by_id(id);
            if (!task) {
                return;
            }
            int idx = 0;
            for (int i = 0; i < 3; ++i) {
                if (status_values[static_cast<std::size_t>(i)] == task->status) {
                    idx = i;
                }
            }
            reactive::batch(ui.graph(), [&] {
                editing_id.set(id);
                draft_title.set(task->title);
                draft_status_idx.set(idx);
                draft_notes.set(task->notes);
            });
            if (const auto s = sheet_weak.lock()) {
                s->open();
            }
        };

        // ─── 4. 虚拟化 DataTable（排序 + 徽章委托 + 整行选择联动 Sheet） ──
        auto title_col = widget::text_column<TaskRowModel>(
            widget::ColumnId {"title"},
            "任务标题",
            [](const TaskRowModel& m, std::size_t r) { return m.at(r).title; },
            widget::TableColumn {.flex = 3.0F}
        );
        widget::set_local_sort<TaskRowModel>(
            title_col,
            [](const TaskRowModel& m, std::size_t a, std::size_t b) {
                return m.at(a).title <=> m.at(b).title;
            }
        );

        auto status_col = widget::custom_column(
            widget::ColumnId {"status"},
            "状态",
            widget::TableColumn {.width = 110.0F},
            std::make_shared<TaskStatusDelegate>()
        );

        auto prio_col = widget::text_column<TaskRowModel>(
            widget::ColumnId {"priority"},
            "优先级",
            [](const TaskRowModel& m, std::size_t r) { return m.at(r).priority; },
            widget::TableColumn {.width = 90.0F}
        );
        widget::set_local_sort<TaskRowModel>(
            prio_col,
            [](const TaskRowModel& m, std::size_t a, std::size_t b) {
                return m.at(a).priority <=> m.at(b).priority;
            }
        );

        auto due_col = widget::text_column<TaskRowModel>(
            widget::ColumnId {"due"},
            "截止日期",
            [](const TaskRowModel& m, std::size_t r) { return m.at(r).due_date; },
            widget::TableColumn {.width = 120.0F}
        );
        widget::set_local_sort<TaskRowModel>(
            due_col,
            [](const TaskRowModel& m, std::size_t a, std::size_t b) {
                return m.at(a).due_date <=> m.at(b).due_date;
            }
        );

        auto table = widget::DataTable::create(
            ui,
            {title_col, status_col, prio_col, due_col},
            widget::SelectionMode::single,
            widget::SelectionBehavior::rows
        );
        table->set_width(scene::fill);
        table->set_height(scene::fill);
        table->set_model(model);
        auto table_weak = std::weak_ptr<widget::DataTable>(table);
        table->set_on_selection_changed([table_weak, open_editor] {
            if (const auto t = table_weak.lock()) {
                const auto rows = t->selected_rows();
                if (!rows.empty()) {
                    open_editor(rows.front());
                }
            }
        });

        // ─── 5. CommandPalette 快捷指令面板 ───────────────────────────────
        const std::vector<widget::MenuItem> commands {
            {.id = "grp_task", .label = "任务操作", .kind = widget::MenuItemKind::label},
            {.id = "new_task", .label = "新建任务并打开详情编辑", .shortcut = "Ctrl+N"},
            {.id = "filter_all", .label = "筛选：显示全部任务"},
            {.id = "filter_doing", .label = "筛选：只看进行中"},
            {.id = "filter_done", .label = "筛选：只看已完成"},
            {.id = "sep", .kind = widget::MenuItemKind::separator},
            {.id = "grp_ui", .label = "界面", .kind = widget::MenuItemKind::label},
            {.id = "toggle_dark", .label = "切换亮色 / 暗色模式"},
        };
        auto palette = ui.make<widget::CommandPalette>(commands, "搜索工作台命令…").build();
        palette->set_on_select([&, model, apply_filter, open_editor](std::string_view id) {
            if (id == "new_task") {
                const auto created = model->add_task("新任务（来自命令面板）");
                visible_count.set(model->row_count());
                open_editor(created);
            } else if (id == "filter_all") {
                status_filter.set("");
                apply_filter();
            } else if (id == "filter_doing") {
                status_filter.set("doing");
                apply_filter();
            } else if (id == "filter_done") {
                status_filter.set("done");
                apply_filter();
            } else if (id == "toggle_dark") {
                (void)ui.theme_manager().toggle_appearance();
            }
        });
        auto palette_weak = std::weak_ptr<widget::CommandPalette>(palette);

        auto make_filter_btn = [&](std::string label, std::string value) {
            auto btn = ui.make<widget::Button>(std::move(label))
                           .on_click([&, value, apply_filter] {
                               status_filter.set(value);
                               apply_filter();
                           })
                           .build();
            auto& treatment = ui.computed([&status_filter, value] {
                return status_filter.get() == value ? theme::ButtonTreatment::tonal
                                                    : theme::ButtonTreatment::ghost;
            });
            ui.bind(btn, &widget::Button::set_treatment, treatment);
            return btn;
        };

        auto& has_status_filter = ui.computed([&] { return !status_filter.get().empty(); });
        auto& active_filter_chip_text = ui.computed([&] {
            const auto& f = status_filter.get();
            if (f == "todo") {
                return std::string {"状态：待办"};
            }
            if (f == "doing") {
                return std::string {"状态：进行中"};
            }
            if (f == "done") {
                return std::string {"状态：已完成"};
            }
            return std::string {};
        });

        return ui.padding(
                     foundation::NanInsets::all(20.0F),
                     ui.column(
                           ui.row(
                                 ui.make<widget::Label>("任务管理工作台")
                                     .typography_role(theme::TypographyRole::title),
                                 ui.make<widget::Label>(count_label)
                                     .typography_role(theme::TypographyRole::caption)
                                     .color_token(theme::ColorToken::muted_foreground),
                                 ui.expanded(),
                                 ui.make<widget::Button>("命令面板")
                                     .treatment(theme::ButtonTreatment::outlined)
                                     .on_click([palette_weak] {
                                         if (const auto p = palette_weak.lock()) {
                                             p->open();
                                         }
                                     }),
                                 ui.make<widget::Button>("+ 新建任务")
                                     .tone(theme::ButtonTone::primary)
                                     .on_click([&, model, open_editor] {
                                         const auto id = model->add_task("新建工作台任务");
                                         visible_count.set(model->row_count());
                                         open_editor(id);
                                     })
                             )
                               .width(scene::fill)
                               .gap(10.0F)
                               .cross_alignment(widget::LayoutAlignment::center),
                           ui.row(
                                 ui.make<widget::TextField>(query, "搜索任务标题关键词…")
                                     .width(280.0F)
                                     .on_change([&, apply_filter](std::string_view v) {
                                         query.set(std::string(v));
                                         apply_filter();
                                     }),
                                 ui.wrap(
                                       make_filter_btn("全部", ""),
                                       make_filter_btn("待办", "todo"),
                                       make_filter_btn("进行中", "doing"),
                                       make_filter_btn("已完成", "done")
                                   )
                                     .gap(6.0F),
                                 ui.when(
                                     has_status_filter,
                                     [&, apply_filter](widget::BuildContext b) {
                                         return b.make<widget::Chip>(
                                                     active_filter_chip_text.peek(),
                                                     true
                                                 )
                                             .configure([&, apply_filter](widget::Chip& chip) {
                                                 chip.set_on_remove([&, apply_filter] {
                                                     status_filter.set("");
                                                     apply_filter();
                                                 });
                                             });
                                     }
                                 ),
                                 ui.expanded(),
                                 ui.make<widget::Button>("重置筛选")
                                     .treatment(theme::ButtonTreatment::ghost)
                                     .on_click([&, apply_filter] {
                                         reactive::batch(ui.graph(), [&] {
                                             query.set("");
                                             status_filter.set("");
                                         });
                                         apply_filter();
                                     })
                             )
                               .width(scene::fill)
                               .gap(10.0F)
                               .cross_alignment(widget::LayoutAlignment::center),
                           ui.expanded(
                               ui.when(
                                   is_empty,
                                   [&, apply_filter](widget::BuildContext b) {
                                       return b.make<widget::EmptyState>(
                                                   "没有匹配的任务",
                                                   "尝试清空关键词或切换其他状态筛选。"
                                               )
                                           .width(scene::fill);
                                   },
                                   [table](widget::BuildContext) { return table; }
                               )
                           ),
                           sheet,
                           palette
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
            .id = "com.example.nandina.case_task_workbench",
            .window = {
                .title = "案例 4 · 任务管理工作台",
                .width = 980,
                .height = 660,
            },
        },
        build_workbench_page
    );
}
