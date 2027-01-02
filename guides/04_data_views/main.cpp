#include <nandina/app/nan_application.hpp>
#include <nandina/widget/badge.hpp>
#include <nandina/widget/button.hpp>
#include <nandina/widget/controls.hpp>
#include <nandina/widget/data_table.hpp>
#include <nandina/widget/label.hpp>
#include <nandina/widget/list_view.hpp>
#include <nandina/widget/tabs.hpp>
#include <nandina/widget/tree_view.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
    using namespace nandina;

    // ─── 1. 行模型：稳定 RowId + 精准 notify_data_changed / notify_reset ───
    struct ServiceRow {
        std::uint64_t id = 0;
        std::string name;
        std::string region;
        std::string status; // "running" | "degraded" | "stopped"
        int latency_ms = 0;
    };

    class ServiceRowModel final: public widget::TypedRowModelBase<ServiceRowModel> {
    public:
        ServiceRowModel() {
            const char* regions[] = {"cn-east", "cn-north", "us-west", "eu-central"};
            const char* statuses[] = {"running", "running", "degraded", "stopped"};
            rows_.reserve(1000);
            for (std::uint64_t i = 1; i <= 1000; ++i) {
                rows_.push_back(ServiceRow {
                    .id = 10000 + i,
                    .name = "worker-node-" + std::to_string(i),
                    .region = regions[i % 4],
                    .status = statuses[i % 4],
                    .latency_ms = static_cast<int>(12 + (i * 17) % 180),
                });
            }
        }

        [[nodiscard]] auto row_count() const noexcept -> std::size_t override {
            return rows_.size();
        }

        [[nodiscard]] auto row_id(const std::size_t row) const -> widget::RowId override {
            return widget::RowId {rows_.at(row).id};
        }

        [[nodiscard]] auto at(const std::size_t row) const -> const ServiceRow& {
            return rows_.at(row);
        }

        /// 原地更新单行状态：使用 notify_data_changed，不打断滚动位置与选中态。
        void cycle_status(const widget::RowId id) {
            for (std::size_t i = 0; i < rows_.size(); ++i) {
                if (rows_[i].id == id.value) {
                    if (rows_[i].status == "running") {
                        rows_[i].status = "degraded";
                    } else if (rows_[i].status == "degraded") {
                        rows_[i].status = "stopped";
                    } else {
                        rows_[i].status = "running";
                    }
                    notify_data_changed(widget::RowRange {i, i + 1});
                    return;
                }
            }
        }

        /// 末尾追加新行：集合长度变化，使用 notify_reset。
        void append_service() {
            const auto next_id = rows_.empty() ? 10001ULL : (rows_.back().id + 1ULL);
            rows_.push_back(ServiceRow {
                .id = next_id,
                .name = "worker-node-" + std::to_string(next_id - 10000),
                .region = "cn-east",
                .status = "running",
                .latency_ms = 18,
            });
            notify_reset();
        }

    private:
        std::vector<ServiceRow> rows_;
    };

    // ─── 2. 自定义单元格委托：create_typed 建节点，update_typed 仅原地更新 ───
    class StatusBadgeCell final: public widget::Surface {
    public:
        explicit StatusBadgeCell(const widget::BuildContext& ui):
            Surface(ui.theme()) {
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
            badge_->set_text(status);
            if (status == "running") {
                badge_->set_tone(theme::BadgeTone::success);
            } else if (status == "degraded") {
                badge_->set_tone(theme::BadgeTone::warning);
            } else {
                badge_->set_tone(theme::BadgeTone::danger);
            }
        }

    private:
        std::shared_ptr<widget::Badge> badge_;
    };

    class StatusBadgeDelegate final: public widget::TypedItemDelegate<ServiceRowModel> {
    protected:
        auto create_typed(
            const widget::BuildContext& ui,
            const ServiceRowModel& model,
            const widget::ItemBinding& binding
        ) -> std::shared_ptr<scene::NanControl> override {
            auto cell = std::make_shared<StatusBadgeCell>(ui);
            cell->apply(model.at(binding.model_row).status, binding.state);
            return cell;
        }

        void update_typed(
            scene::NanControl& control,
            const ServiceRowModel& model,
            const widget::ItemBinding& binding
        ) override {
            static_cast<StatusBadgeCell&>(control).apply(
                model.at(binding.model_row).status,
                binding.state
            );
        }
    };

    // ─── 3. 树模型：纯父子结构，展开状态归 TreeView 持有 ──────────────────
    class ProjectTreeModel final: public widget::TypedTreeModelBase<ProjectTreeModel> {
    public:
        struct Node {
            widget::RowId id;
            std::optional<widget::RowId> parent;
            std::string label;
            std::vector<widget::RowId> children;
        };

        ProjectTreeModel() {
            add(1, std::nullopt, "workspace/");
            add(2, widget::RowId {1}, "nandina/");
            add(3, widget::RowId {2}, "app/nan_application.hpp");
            add(4, widget::RowId {2}, "widget/data_table.hpp");
            add(5, widget::RowId {2}, "widget/tree_view.hpp");
            add(6, widget::RowId {1}, "docs/");
            add(7, widget::RowId {6}, "guide/04_data_views.md");
            add(8, widget::RowId {6}, "references/layout_and_constraints.md");
        }

        [[nodiscard]] auto row_count() const noexcept -> std::size_t override {
            return nodes_.size();
        }
        [[nodiscard]] auto row_id(const std::size_t row) const -> widget::RowId override {
            return nodes_.at(row).id;
        }
        [[nodiscard]] auto parent(const widget::RowId row) const
            -> std::optional<widget::RowId> override {
            return nodes_.at(index_of_.at(row.value)).parent;
        }
        [[nodiscard]] auto child_count(const widget::RowId row) const -> std::size_t override {
            return nodes_.at(index_of_.at(row.value)).children.size();
        }
        [[nodiscard]] auto child(const widget::RowId row, const std::size_t index) const
            -> widget::RowId override {
            return nodes_.at(index_of_.at(row.value)).children.at(index);
        }
        [[nodiscard]] auto label_at(const std::size_t row) const -> const std::string& {
            return nodes_.at(row).label;
        }

    private:
        void add(std::uint64_t id, std::optional<widget::RowId> parent_id, std::string label) {
            const auto idx = nodes_.size();
            index_of_[id] = idx;
            nodes_.push_back(Node {
                .id = widget::RowId {id},
                .parent = parent_id,
                .label = std::move(label),
                .children = {},
            });
            if (parent_id) {
                nodes_.at(index_of_.at(parent_id->value)).children.push_back(widget::RowId {id});
            }
        }

        std::vector<Node> nodes_;
        std::unordered_map<std::uint64_t, std::size_t> index_of_;
    };

    auto build_data_views_page(const widget::BuildContext& ui)
        -> std::shared_ptr<scene::NanControl> {
        auto model = std::make_shared<ServiceRowModel>();
        auto tree_model = std::make_shared<ProjectTreeModel>();

        auto& active_tab = ui.signal<int>(0);
        auto& status_text = ui.signal<std::string>("共 1000 行（仅物化可见窗口单元格）");

        // DataTable 列定义 + 本地排序 + 自定义状态委托
        auto name_col = widget::text_column<ServiceRowModel>(
            widget::ColumnId {"name"},
            "节点名称",
            [](const ServiceRowModel& m, std::size_t r) { return m.at(r).name; },
            widget::TableColumn {.flex = 2.0F}
        );
        widget::set_local_sort<ServiceRowModel>(
            name_col,
            [](const ServiceRowModel& m, std::size_t a, std::size_t b) {
                return m.at(a).name <=> m.at(b).name;
            }
        );

        auto region_col = widget::text_column<ServiceRowModel>(
            widget::ColumnId {"region"},
            "可用区",
            [](const ServiceRowModel& m, std::size_t r) { return m.at(r).region; },
            widget::TableColumn {.width = 120.0F}
        );

        auto status_col = widget::custom_column(
            widget::ColumnId {"status"},
            "状态",
            widget::TableColumn {.width = 120.0F},
            std::make_shared<StatusBadgeDelegate>()
        );

        auto latency_col = widget::text_column<ServiceRowModel>(
            widget::ColumnId {"latency"},
            "延迟 (ms)",
            [](const ServiceRowModel& m, std::size_t r) {
                return std::to_string(m.at(r).latency_ms) + " ms";
            },
            widget::TableColumn {.width = 110.0F}
        );
        widget::set_local_sort<ServiceRowModel>(
            latency_col,
            [](const ServiceRowModel& m, std::size_t a, std::size_t b) {
                return m.at(a).latency_ms <=> m.at(b).latency_ms;
            }
        );

        auto table = widget::DataTable::create(
            ui,
            {name_col, region_col, status_col, latency_col},
            widget::SelectionMode::multiple,
            widget::SelectionBehavior::rows
        );
        table->set_width(scene::fill);
        table->set_height(scene::fill);
        table->set_model(model);
        auto table_weak = std::weak_ptr<widget::DataTable>(table);
        table->set_on_selection_changed([&, table_weak] {
            if (const auto t = table_weak.lock()) {
                status_text.set(
                    "DataTable 已选 " + std::to_string(t->selected_rows().size())
                    + " 行 · 物化单元格数=" + std::to_string(t->item_count())
                );
            }
        });

        // ListView 复用同一份 ServiceRowModel
        auto list = widget::ListView::create(ui, widget::SelectionMode::single, 36.0F);
        list->set_width(scene::fill);
        list->set_height(scene::fill);
        list->set_delegate(std::make_shared<widget::TextItemDelegate>(
            [](const widget::IRowModel& m, std::size_t row) {
                const auto& item = static_cast<const ServiceRowModel&>(m).at(row);
                return item.name + "  [" + item.region + "]  " + item.status + " · "
                    + std::to_string(item.latency_ms) + " ms";
            }
        ));
        list->set_model(model);

        // TreeView 使用 ProjectTreeModel（视图持有展开状态）
        auto tree = widget::TreeView::create(ui, widget::SelectionMode::single, 34.0F);
        tree->set_width(scene::fill);
        tree->set_height(scene::fill);
        tree->set_delegate(std::make_shared<widget::TextItemDelegate>(
            [](const widget::IRowModel& m, std::size_t row) {
                return static_cast<const ProjectTreeModel&>(m).label_at(row);
            }
        ));
        tree->set_model(tree_model);
        tree->expand_all();

        auto& show_table = ui.computed([&] { return active_tab.get() == 0; });
        auto& show_list = ui.computed([&] { return active_tab.get() == 1; });

        return ui.padding(
                     foundation::NanInsets::all(20.0F),
                     ui.column(
                           ui.row(
                                 ui.make<widget::Label>("高性能虚拟化数据视图")
                                     .typography_role(theme::TypographyRole::title),
                                 ui.expanded(),
                                 ui.make<widget::Button>("切换选中行状态")
                                     .treatment(theme::ButtonTreatment::outlined)
                                     .on_click([model, table_weak] {
                                         if (const auto t = table_weak.lock()) {
                                             for (const auto id: t->selected_rows()) {
                                                 model->cycle_status(id);
                                             }
                                         }
                                     }),
                                 ui.make<widget::Button>("追加一行")
                                     .tone(theme::ButtonTone::primary)
                                     .on_click([&, model] {
                                         model->append_service();
                                         status_text.set(
                                             "已追加新行，当前总行数="
                                             + std::to_string(model->row_count())
                                         );
                                     })
                             )
                               .width(scene::fill)
                               .gap(8.0F)
                               .cross_alignment(widget::LayoutAlignment::center),
                           ui.row(
                                 ui.make<widget::Tabs>(
                                       std::vector<std::string> {"DataTable (1000行)", "ListView", "TreeView"}
                                   )
                                     .configure([&](widget::Tabs& tabs) {
                                         tabs.set_on_change([&](int idx) { active_tab.set(idx); });
                                     }),
                                 ui.expanded(),
                                 ui.make<widget::Label>(status_text)
                                     .typography_role(theme::TypographyRole::caption)
                                     .color_token(theme::ColorToken::muted_foreground)
                             )
                               .width(scene::fill)
                               .cross_alignment(widget::LayoutAlignment::center),
                           // 关键：数据视图必须放在 ui.expanded(...) 或明确高度的有限视口中
                           ui.expanded(
                               ui.when(
                                   show_table,
                                   [table](widget::BuildContext) { return table; },
                                   [&show_list, list, tree](widget::BuildContext b) {
                                       return b.when(
                                           show_list,
                                           [list](widget::BuildContext) { return list; },
                                           [tree](widget::BuildContext) { return tree; }
                                       );
                                   }
                               )
                           )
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
            .id = "com.example.nandina.guide04",
            .window = {
                .title = "Guide 04 · 高性能数据列表、表格与树",
                .width = 920,
                .height = 640,
            },
        },
        build_data_views_page
    );
}
