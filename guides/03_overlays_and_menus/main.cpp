#include <nandina/app/nan_application.hpp>
#include <nandina/widget/alert_dialog.hpp>
#include <nandina/widget/badge.hpp>
#include <nandina/widget/button.hpp>
#include <nandina/widget/card.hpp>
#include <nandina/widget/command_palette.hpp>
#include <nandina/widget/context_menu.hpp>
#include <nandina/widget/controls.hpp>
#include <nandina/widget/dialog.hpp>
#include <nandina/widget/divider.hpp>
#include <nandina/widget/dropdown_menu.hpp>
#include <nandina/widget/hover_card.hpp>
#include <nandina/widget/label.hpp>
#include <nandina/widget/popover.hpp>
#include <nandina/widget/select.hpp>
#include <nandina/widget/sheet.hpp>
#include <nandina/widget/text_field.hpp>
#include <nandina/widget/tooltip.hpp>

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace
{
    using namespace nandina;

    auto build_overlays_page(const widget::BuildContext& ui) -> std::shared_ptr<scene::NanControl> {
        auto& last_action = ui.signal<std::string>("点击任意按钮或在虚线卡片上右键体验浮层交互");
        auto& env_index = ui.signal<int>(0);
        const std::vector<std::string> environments {"开发环境", "预发布环境", "生产环境"};

        // 1. 普通可关闭 Dialog（内嵌 Select 演示 nested_popup 嵌套弹出）
        auto dialog = ui.make<widget::Dialog>().build();
        auto dialog_weak = std::weak_ptr<widget::Dialog>(dialog);
        auto env_select =
            ui.make<widget::Select>(environments)
                .width(scene::fill)
                .configure([&](widget::Select& s) {
                    s.set_selected_index(env_index.peek());
                    s.set_on_change([&](int idx) {
                        env_index.set(idx);
                        if (idx >= 0 && idx < static_cast<int>(environments.size())) {
                            last_action.set("Dialog 内选中环境：" + environments[static_cast<std::size_t>(idx)]);
                        }
                    });
                })
                .build();
        dialog->set_title("发布目标配置");
        dialog->set_content(
            ui.column(
                  ui.make<widget::Label>("在模态弹窗内打开下拉框会自动提升为 nested_popup 层级：")
                      .typography_role(theme::TypographyRole::caption)
                      .color_token(theme::ColorToken::muted_foreground)
                      .text_wrap(theme::TextWrap::wrap)
                      .width(scene::fill),
                  env_select
              )
                .width(scene::fill)
                .gap(10.0F)
                .build()
        );
        dialog->set_footer(
            ui.row(
                  ui.expanded(),
                  ui.make<widget::Button>("取消")
                      .treatment(theme::ButtonTreatment::outlined)
                      .on_click([dialog_weak] {
                          if (const auto d = dialog_weak.lock()) {
                              d->close();
                          }
                      }),
                  ui.make<widget::Button>("确认保存")
                      .tone(theme::ButtonTone::primary)
                      .on_click([&, dialog_weak] {
                          last_action.set("已保存 Dialog 配置");
                          if (const auto d = dialog_weak.lock()) {
                              d->close();
                          }
                      })
              )
                .width(scene::fill)
                .gap(8.0F)
                .build()
        );

        // 2. 不可逆操作 AlertDialog（禁止 Escape / 点遮罩跳过）
        auto confirm =
            ui.make<widget::AlertDialog>(
                  "确认删除该构建缓存？",
                  "此操作不可撤销，本地缓存删除后下次编译将重新拉取并构建。"
              )
                .configure([&](widget::AlertDialog& a) {
                    a.set_confirm_text("确认删除");
                    a.set_cancel_text("保留缓存");
                    a.set_confirm_tone(theme::ButtonTone::danger);
                    a.set_on_confirm([&] { last_action.set("已执行危险确认：删除缓存"); });
                    a.set_on_cancel([&] { last_action.set("已取消删除操作"); });
                })
                .build();

        // 3. 右侧贴边抽屉 Sheet
        auto sheet = ui.make<widget::Sheet>(widget::SheetSide::right, "条目详情抽屉").build();
        auto sheet_weak = std::weak_ptr<widget::Sheet>(sheet);
        sheet->set_extent(360.0F);
        sheet->set_description("适合承载长表单、日志详情或侧栏筛选器。");
        sheet->set_content(
            ui.column(
                  ui.make<widget::Label>("备注").typography_role(theme::TypographyRole::label),
                  ui.make<widget::TextField>("", "输入补充说明…").width(scene::fill)
              )
                .width(scene::fill)
                .gap(8.0F)
                .build()
        );
        sheet->set_footer(
            ui.row(
                  ui.expanded(),
                  ui.make<widget::Button>("完成")
                      .tone(theme::ButtonTone::primary)
                      .on_click([&, sheet_weak] {
                          last_action.set("关闭了右侧 Sheet 抽屉");
                          if (const auto s = sheet_weak.lock()) {
                              s->close();
                          }
                      })
              )
                .width(scene::fill)
                .build()
        );

        // 4. 命令面板 CommandPalette
        const std::vector<widget::MenuItem> commands {
            {.id = "grp_file", .label = "常用命令", .kind = widget::MenuItemKind::label},
            {.id = "open_dialog", .label = "打开配置弹窗", .shortcut = "Ctrl+D"},
            {.id = "open_sheet", .label = "打开右侧详情抽屉", .shortcut = "Ctrl+I"},
            {.id = "sep", .kind = widget::MenuItemKind::separator},
            {.id = "grp_theme", .label = "外观", .kind = widget::MenuItemKind::label},
            {.id = "toggle_theme", .label = "切换亮色 / 暗色模式", .shortcut = "Ctrl+T"},
        };
        auto palette = ui.make<widget::CommandPalette>(commands, "输入命令关键词…").build();
        palette->set_on_select([&, dialog_weak, sheet_weak](std::string_view id) {
            if (id == "open_dialog") {
                if (const auto d = dialog_weak.lock()) {
                    d->open();
                }
            } else if (id == "open_sheet") {
                if (const auto s = sheet_weak.lock()) {
                    s->open();
                }
            } else if (id == "toggle_theme") {
                (void)ui.theme_manager().toggle_appearance();
                last_action.set("通过 CommandPalette 切换了亮暗外观");
            }
        });
        auto palette_weak = std::weak_ptr<widget::CommandPalette>(palette);

        // 5. 锚定浮层家族：Popover / DropdownMenu / Tooltip / HoverCard
        auto popover = ui.make<widget::Popover>(
            ui.make<widget::Button>("打开 Popover")
                .treatment(theme::ButtonTreatment::outlined)
                .build(),
            ui.column(
                  ui.make<widget::Label>("快速过滤")
                      .typography_role(theme::TypographyRole::label),
                  ui.make<widget::TextField>("", "输入标签过滤…").width(200.0F)
              )
                .gap(8.0F)
                .build()
        );

        const std::vector<widget::MenuItem> dropdown_items {
            {.id = "copy", .label = "复制链接", .shortcut = "Ctrl+C"},
            {.id = "rename", .label = "重命名", .shortcut = "F2"},
            {.id = "sep1", .kind = widget::MenuItemKind::separator},
            {.id = "export",
             .label = "导出为…",
             .kind = widget::MenuItemKind::submenu,
             .children = {
                 {.id = "export_png", .label = "PNG 图片"},
                 {.id = "export_json", .label = "JSON 数据"},
             }},
        };
        auto dropdown =
            ui.make<widget::DropdownMenu>(
                  ui.make<widget::Button>("操作菜单 ▾")
                      .treatment(theme::ButtonTreatment::outlined)
                      .build(),
                  dropdown_items
              )
                .configure([&](widget::DropdownMenu& m) {
                    m.set_on_select([&](std::string_view id) {
                        last_action.set("DropdownMenu 触发：" + std::string(id));
                    });
                });

        auto tooltip_btn = ui.make<widget::Tooltip>(
            "只读短提示：鼠标移开立即隐藏，不承载交互控件",
            ui.make<widget::Button>("悬停看 Tooltip")
                .treatment(theme::ButtonTreatment::tonal)
                .build()
        );

        auto hover_card = ui.make<widget::HoverCard>(
            ui.make<widget::Button>("悬停看 HoverCard")
                .treatment(theme::ButtonTreatment::ghost)
                .build(),
            ui.column(
                  ui.make<widget::Label>("NandinaUI 1.0")
                      .typography_role(theme::TypographyRole::label),
                  ui.make<widget::Label>("鼠标可移入卡片内继续查看详情，不会立刻消失。")
                      .typography_role(theme::TypographyRole::caption)
                      .color_token(theme::ColorToken::muted_foreground)
                      .text_wrap(theme::TextWrap::wrap)
                      .width(220.0F)
              )
                .gap(4.0F)
                .build()
        );

        // 6. 右键区域 ContextMenu
        const std::vector<widget::MenuItem> ctx_items {
            {.id = "ctx_new", .label = "在此新建节点", .shortcut = "Ctrl+N"},
            {.id = "ctx_paste", .label = "粘贴", .shortcut = "Ctrl+V"},
            {.id = "ctx_sep", .kind = widget::MenuItemKind::separator},
            {.id = "ctx_inspect", .label = "查看属性"},
        };
        auto context_zone =
            ui.make<widget::ContextMenu>(
                  ui.make<widget::Card>()
                      .width(scene::fill)
                      .child(
                          ui.column(
                                ui.make<widget::Label>("在此卡片区域内点击鼠标右键（或按 Menu 键）")
                                    .typography_role(theme::TypographyRole::label),
                                ui.make<widget::Label>("ContextMenu 复用 DropdownMenu 引擎，支持子菜单与键盘导航。")
                                    .typography_role(theme::TypographyRole::caption)
                                    .color_token(theme::ColorToken::muted_foreground)
                            )
                              .gap(4.0F)
                      )
                      .build(),
                  ctx_items
              )
                .width(scene::fill)
                .configure([&](widget::ContextMenu& c) {
                    c.set_on_select([&](std::string_view id) {
                        last_action.set("ContextMenu 触发：" + std::string(id));
                    });
                });

        // 模态节点需挂在页面控件树内（关闭态不占布局空间）
        auto confirm_weak = std::weak_ptr<widget::AlertDialog>(confirm);
        return ui.scroll_view(
                     ui.padding(
                         foundation::NanInsets::all(24.0F),
                         ui.column(
                               ui.make<widget::Label>("浮层、弹窗与菜单组合示例")
                                   .typography_role(theme::TypographyRole::title),
                               ui.make<widget::Badge>()
                                   .text(last_action)
                                   .tone(theme::BadgeTone::neutral),
                               ui.make<widget::Divider>().width(scene::fill),
                               ui.make<widget::Label>("1. 模态阻断家族（Dialog / AlertDialog / Sheet / CommandPalette）")
                                   .typography_role(theme::TypographyRole::subtitle),
                               ui.wrap(
                                     ui.make<widget::Button>("打开 Dialog（含内嵌 Select）")
                                         .tone(theme::ButtonTone::primary)
                                         .on_click([dialog_weak] {
                                             if (const auto d = dialog_weak.lock()) {
                                                 d->open();
                                             }
                                         }),
                                     ui.make<widget::Button>("危险确认 AlertDialog")
                                         .tone(theme::ButtonTone::danger)
                                         .treatment(theme::ButtonTreatment::tonal)
                                         .on_click([confirm_weak] {
                                             if (const auto a = confirm_weak.lock()) {
                                                 a->open();
                                             }
                                         }),
                                     ui.make<widget::Button>("打开右侧 Sheet")
                                         .treatment(theme::ButtonTreatment::outlined)
                                         .on_click([sheet_weak] {
                                             if (const auto s = sheet_weak.lock()) {
                                                 s->open();
                                             }
                                         }),
                                     ui.make<widget::Button>("打开 CommandPalette")
                                         .treatment(theme::ButtonTreatment::outlined)
                                         .on_click([palette_weak] {
                                             if (const auto p = palette_weak.lock()) {
                                                 p->open();
                                             }
                                         })
                                 )
                                   .width(scene::fill)
                                   .gap(10.0F),
                               ui.make<widget::Divider>().width(scene::fill),
                               ui.make<widget::Label>("2. 锚定非模态家族（Popover / DropdownMenu / Tooltip / HoverCard）")
                                   .typography_role(theme::TypographyRole::subtitle),
                               ui.wrap(popover, dropdown, tooltip_btn, hover_card)
                                   .width(scene::fill)
                                   .gap(10.0F),
                               ui.make<widget::Divider>().width(scene::fill),
                               ui.make<widget::Label>("3. 右键上下文菜单（ContextMenu）")
                                   .typography_role(theme::TypographyRole::subtitle),
                               context_zone,
                               dialog,
                               confirm,
                               sheet,
                               palette
                           )
                             .width(scene::fill)
                             .max_width(820.0F)
                             .gap(14.0F)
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
            .id = "com.example.nandina.guide03",
            .window = {
                .title = "Guide 03 · 浮层、弹窗与菜单交互",
                .width = 900,
                .height = 640,
            },
        },
        build_overlays_page
    );
}
