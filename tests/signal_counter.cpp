#include <nandina/reactive/batch.hpp>
#include <nandina/reactive/graph.hpp>
#include <nandina/reactive/scope.hpp>
#include <nandina/scene/input_event.hpp>
#include <nandina/theme/theme_manager.hpp>
#include <nandina/widget/build_context.hpp>
#include <nandina/widget/controls.hpp>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

auto main() -> int {
    using namespace nandina;

    reactive::Graph graph;
    reactive::ReactiveScope scope{graph};
    theme::ThemeManager themes;
    const widget::BuildContext ui{graph, scope, themes};

    std::vector<std::pair<int, bool>> observed;

    auto& value = ui.signal<int>(114);
    auto& locked = ui.signal_value(false);

    auto& text_value = ui.computed([&value] {
        return std::to_string(value.get());
    });
    auto& button_treatment = ui.computed([&locked] {
        return locked.get() ? theme::ButtonTreatment::ghost
                            : theme::ButtonTreatment::filled;
    });

    (void)ui.effect([&value, &locked, &observed] {
        observed.emplace_back(value.get(), locked.peek());
    });

    const auto label = ui.make<widget::Label>().text(text_value).build();

    const auto dec1 = ui.make<widget::Button>("-1")
                          .disabled(locked)
                          .treatment(button_treatment)
                          .on_click([&value] { value.set(value.get() - 1); })
                          .build();
    const auto inc1 = ui.make<widget::Button>("+1")
                          .disabled(locked)
                          .treatment(button_treatment)
                          .on_click([&value] { value.set(value.get() + 1); })
                          .build();
    const auto dec5 = ui.make<widget::Button>("-5")
                          .disabled(locked)
                          .treatment(button_treatment)
                          .on_click([&value] {
                              value.update([](int& number) { number -= 5; });
                          })
                          .build();
    const auto inc5 = ui.make<widget::Button>("+5")
                          .disabled(locked)
                          .treatment(button_treatment)
                          .on_click([&value] {
                              value.update([](int& number) { number += 5; });
                          })
                          .build();

    const auto ok = ui.make<widget::Button>("OK")
                        .disabled(locked)
                        .on_click([&locked] { locked.set(true); })
                        .build();

    const auto reset = ui.make<widget::Button>("Reset")
                           .on_click([&graph = ui.graph(), &locked, &value] {
                               reactive::batch(graph, [&] {
                                   locked.set(false);
                                   value.set(114);
                               });
                           })
                           .build();

    const auto activate = [](widget::Button& button) {
        scene::KeyEvent enter{
            foundation::LogicalKey::enter,
            scene::KeyEvent::Action::press,
        };
        return button.on_input(enter);
    };

    if (label->text() != "114" || observed.size() != 1
        || observed.back() != std::pair{114, false})
    {
        std::cerr << "Initial counter state mismatch\n";
        return 1;
    }

    if (!activate(*inc5) || label->text() != "119" || !activate(*dec1) || label->text() != "118"
        || !activate(*inc1) || label->text() != "119" || !activate(*dec5) || label->text() != "114"
        || !activate(*inc5) || label->text() != "119")
    {
        std::cerr << "Counter +/-1 and +/-5 updates failed\n";
        return 1;
    }

    const auto log_count_before_lock = observed.size();
    if (!activate(*ok) || !locked.peek() || !inc1->disabled() || !dec5->disabled()
        || !ok->disabled() || inc1->treatment() != theme::ButtonTreatment::ghost)
    {
        std::cerr << "OK button should lock counter buttons and switch treatment to ghost\n";
        return 1;
    }

    // locked was read via peek() inside the effect, so locking must not trigger it.
    if (observed.size() != log_count_before_lock) {
        std::cerr << "peek() should not subscribe the effect to locked changes\n";
        return 1;
    }

    // Disabled buttons must ignore activation.
    if (activate(*inc5) || label->text() != "119") {
        std::cerr << "Locked button should ignore input\n";
        return 1;
    }

    // Reset batches locked=false and value=114 into one flush.
    if (!activate(*reset) || locked.peek() || inc1->disabled()
        || inc1->treatment() != theme::ButtonTreatment::filled || label->text() != "114"
        || observed.size() != log_count_before_lock + 1
        || observed.back() != std::pair{114, false})
    {
        std::cerr << "Reset batch should unlock, restore filled style and reset to 114 once\n";
        return 1;
    }

    // Repeating Reset when already at (114, false) must stay silent due to set() deduplication.
    if (!activate(*reset) || observed.size() != log_count_before_lock + 1) {
        std::cerr << "Repeated reset with unchanged values should not re-trigger effect\n";
        return 1;
    }

    return 0;
}
