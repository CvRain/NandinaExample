#include <nandina/app/nan_application.hpp>
#include <nandina/scene/anchor_canvas.hpp>
#include <nandina/widget/aspect_ratio.hpp>
#include <nandina/widget/badge.hpp>
#include <nandina/widget/button.hpp>
#include <nandina/widget/card.hpp>
#include <nandina/widget/chip.hpp>
#include <nandina/widget/controls.hpp>
#include <nandina/widget/divider.hpp>
#include <nandina/widget/label.hpp>
#include <nandina/widget/resizable.hpp>

#include <iomanip>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    using namespace nandina;

    auto format_ratio(float ratio) -> std::string {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(0) << (ratio * 100.0F) << "% / "
            << ((1.0F - ratio) * 100.0F) << "%";
        return oss.str();
    }

    auto build_layouts_page(const widget::BuildContext& ui) -> std::shared_ptr<scene::NanControl> {
        auto& active_nav = ui.signal<int>(0);
        auto& split_ratio = ui.signal<float>(0.36F);
        auto& split_text = ui.computed([&] {
            return "当前分栏比例：" + format_ratio(split_ratio.get());
        });

        // 1. 左侧固定宽度导航栏
        const std::vector<std::string> nav_items {"收件箱", "星标项目", "媒体库", "已归档"};
        auto nav_col = ui.column(
                             ui.make<widget::Label>("工作区")
                                 .typography_role(theme::TypographyRole::subtitle),
                             ui.make<widget::Divider>().width(scene::fill)
                         )
                           .width(scene::fill)
                           .gap(6.0F)
                           .build();
        for (int i = 0; i < static_cast<int>(nav_items.size()); ++i) {
            nav_col->add(
                ui.make<widget::Button>(nav_items[static_cast<std::size_t>(i)])
                    .treatment(theme::ButtonTreatment::ghost)
                    .width(scene::fill)
                    .text_align(theme::TextAlign::start)
                    .on_click([&active_nav, i] { active_nav.set(i); })
                    .build()
            );
        }

        auto sidebar =
            ui.surface(
                  ui.padding(foundation::NanInsets::all(12.0F), nav_col)
                      .width(scene::fill)
                      .height(scene::fill)
              )
                .width(180.0F)
                .height(scene::fill)
                .configure([](widget::Surface& s) {
                    s.set_padding(foundation::NanInsets::all(0.0F));
                    s.set_box_style(theme::BoxStyle {
                        .fill = theme::ThemeColor::token(theme::ColorToken::muted),
                        .border = theme::ThemeColor::token(theme::ColorToken::border),
                        .border_width = theme::ThemeScalar::token(theme::ScalarToken::border_thin),
                        .radius = theme::ThemeScalar::literal(0.0F),
                    });
                });

        // 2. 中间列表面板（独立 ScrollView）
        auto list_col = ui.column().width(scene::fill).gap(8.0F).build();
        for (int i = 1; i <= 14; ++i) {
            list_col->add(
                ui.make<widget::Card>()
                    .width(scene::fill)
                    .child(
                        ui.column(
                              ui.make<widget::Label>("任务条目 #" + std::to_string(i))
                                  .typography_role(theme::TypographyRole::label),
                              ui.make<widget::Label>("拖动右侧分隔条可实时调整分栏比例，双击复位。")
                                  .typography_role(theme::TypographyRole::caption)
                                  .color_token(theme::ColorToken::muted_foreground)
                                  .text_wrap(theme::TextWrap::wrap)
                          )
                            .width(scene::fill)
                            .gap(4.0F)
                    )
                    .build()
            );
        }
        auto middle_pane =
            ui.scroll_view(ui.padding(foundation::NanInsets::all(12.0F), list_col))
                .width(scene::fill)
                .height(scene::fill);

        // 3. 右侧详情面板：居中限宽阅读列 + Grid 媒体卡片（AspectRatio）+ Wrap 标签 + AnchorCanvas 角标
        auto make_media_card = [&](std::string title, std::string tag) {
            auto badge_ref = ui.ref<widget::Badge>();
            auto bottom_ref = ui.ref<widget::Label>();

            auto overlay_canvas =
                ui.anchor_canvas(
                      ui.make<widget::Badge>(std::move(tag))
                          .tone(theme::BadgeTone::primary)
                          .ref(badge_ref)
                          .anchor_to({
                              .right = badge_ref.parent.anchor.right - 10.0F,
                              .top = badge_ref.parent.anchor.top + 10.0F,
                          }),
                      ui.make<widget::Label>("16:9 媒体预览区")
                          .typography_role(theme::TypographyRole::caption)
                          .color_token(theme::ColorToken::muted_foreground)
                          .ref(bottom_ref)
                          .anchor_to({
                              .horizontal_center = bottom_ref.parent.anchor.horizontal_center,
                              .vertical_center = bottom_ref.parent.anchor.vertical_center,
                          })
                  )
                    .width(scene::fill)
                    .height(scene::fill);

            auto preview_box =
                ui.surface(overlay_canvas)
                    .width(scene::fill)
                    .height(scene::fill)
                    .configure([](widget::Surface& s) {
                        s.set_padding(foundation::NanInsets::all(0.0F));
                        s.set_box_style(theme::BoxStyle {
                            .fill = theme::ThemeColor::token(theme::ColorToken::muted),
                            .border = theme::ThemeColor::token(theme::ColorToken::border),
                            .border_width =
                                theme::ThemeScalar::token(theme::ScalarToken::border_thin),
                            .radius = theme::ThemeScalar::token(theme::ScalarToken::radius_md),
                        });
                    });

            return ui.make<widget::Card>()
                .width(scene::fill)
                .child(
                    ui.column(
                          ui.aspect_ratio(16.0F / 9.0F, preview_box).width(scene::fill),
                          ui.make<widget::Label>(std::move(title))
                              .typography_role(theme::TypographyRole::label)
                      )
                        .width(scene::fill)
                        .gap(8.0F)
                );
        };

        auto& active_nav_label = ui.computed([&] {
            return "当前栏目：" + nav_items[static_cast<std::size_t>(active_nav.get())];
        });

        auto detail_content =
            ui.column(
                  ui.row(
                        ui.make<widget::Label>(active_nav_label)
                            .typography_role(theme::TypographyRole::title),
                        ui.expanded(),
                        ui.make<widget::Badge>()
                            .text(split_text)
                            .tone(theme::BadgeTone::neutral)
                    )
                      .width(scene::fill)
                      .cross_alignment(widget::LayoutAlignment::center),
                  ui.make<widget::Label>(
                      "右侧内容列通过 .max_width(760) 限制宽屏下的阅读行宽，窄屏时自动平滑收缩。"
                  )
                      .typography_role(theme::TypographyRole::body)
                      .color_token(theme::ColorToken::muted_foreground)
                      .text_wrap(theme::TextWrap::wrap)
                      .width(scene::fill),
                  ui.wrap(
                        ui.make<widget::Chip>("桌面三栏"),
                        ui.make<widget::Chip>("Resizable"),
                        ui.make<widget::Chip>("max_width(760)"),
                        ui.make<widget::Chip>("Grid 2 列"),
                        ui.make<widget::Chip>("AspectRatio 16:9"),
                        ui.make<widget::Chip>("AnchorCanvas 角标")
                    )
                      .width(scene::fill)
                      .gap(8.0F),
                  ui.make<widget::Divider>().width(scene::fill),
                  ui.grid(
                        2,
                        make_media_card("设计评审录屏", "HD"),
                        make_media_card("发布版构建产物", "NEW"),
                        make_media_card("性能压测报告", "60 FPS"),
                        make_media_card("组件视觉基线", "1.0")
                    )
                      .width(scene::fill)
                      .gap(12.0F)
              )
                .width(scene::fill)
                .max_width(760.0F)
                .gap(14.0F);

        auto right_pane =
            ui.scroll_view(
                  ui.padding(
                      foundation::NanInsets::all(20.0F),
                      ui.column(detail_content)
                          .width(scene::fill)
                          .cross_alignment(widget::LayoutAlignment::center)
                  )
              )
                .width(scene::fill)
                .height(scene::fill);

        // 4. 组装三栏工作台：固定侧栏 + ui.expanded(ui.resizable(中栏, 右栏))
        auto split_view =
            ui.resizable(widget::LayoutAxis::horizontal, middle_pane, right_pane)
                .width(scene::fill)
                .height(scene::fill)
                .configure([&](widget::Resizable& r) {
                    r.set_ratio(0.36F);
                    r.set_default_ratio(0.36F);
                    r.set_min_panes_extent(220.0F, 360.0F);
                    r.set_on_ratio_changed([&](float next) { split_ratio.set(next); });
                });

        return ui.row(sidebar, ui.expanded(split_view))
            .width(scene::fill)
            .height(scene::fill)
            .build();
    }
} // namespace

auto main() -> int {
    using namespace nandina;

    return app::run(
        app::RunConfig {
            .id = "com.example.nandina.guide02",
            .window = {
                .title = "Guide 02 · 常见桌面端页面版式",
                .width = 1120,
                .height = 720,
            },
        },
        build_layouts_page
    );
}
