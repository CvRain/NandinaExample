#include "../getting_started/06_signal_counter/counter.hpp"

#include <nandina/scene/input_event.hpp>

#include <iostream>
#include <string_view>
#include <utility>
#include <vector>

auto main() -> int {
    using namespace nandina;
    std::vector<std::pair<int, int>> updates;
    reactive::Graph graph;
    reactive::ReactiveScope scope{graph};
    theme::ThemeManager themes;
    const auto counter = signal_counter::make_controls(
        widget::BuildContext{graph, scope, themes},
        [&](int count, int step) { updates.emplace_back(count, step); }
    );

    const auto activate = [](widget::Button& button) {
        scene::KeyEvent enter{foundation::LogicalKey::enter, scene::KeyEvent::Action::press};
        return button.on_input(enter);
    };
    const auto matches = [&](std::string_view label, float progress,
                             std::string_view action, bool full) {
        return counter.readout->text() == label && counter.progress->value() == progress
            && counter.add->text() == action && counter.add->disabled() == full;
    };

    if (!matches("Count: 0 / 10", 0.0F, "Add 1", false) || !activate(*counter.add)
        || !matches("Count: 1 / 10", 0.1F, "Add 1", false)) {
        std::cerr << "Expected the counter to start at zero and advance by one\n";
        return 1;
    }
    if (!activate(*counter.switch_step) || !matches("Count: 1 / 10", 0.1F, "Add 5", false)
        || !activate(*counter.add) || !matches("Count: 6 / 10", 0.6F, "Add 5", false)) {
        std::cerr << "Changing the step should only affect subsequent additions\n";
        return 1;
    }
    if (!activate(*counter.add) || !matches("Count: 10 / 10", 1.0F, "Add 5", true)
        || activate(*counter.add)) {
        std::cerr << "Expected the value to stop at ten and disable Add\n";
        return 1;
    }
    updates.clear();
    if (!activate(*counter.reset) || !matches("Count: 0 / 10", 0.0F, "Add 1", false)
        || updates.size() != 1 || updates.front() != std::pair{0, 1}) {
        std::cerr << "Reset should report only the final state and re-enable Add\n";
        return 1;
    }
    if (!activate(*counter.reset) || updates.size() != 1 || !activate(*counter.add)
        || !matches("Count: 1 / 10", 0.1F, "Add 1", false)) {
        std::cerr << "An unchanged reset should stay silent and the next click should add one\n";
        return 1;
    }
    if (!activate(*counter.switch_step) || !activate(*counter.switch_step)
        || !matches("Count: 1 / 10", 0.1F, "Add 1", false)) {
        std::cerr << "Switching twice should restore the original step without changing the count\n";
        return 1;
    }
    return 0;
}
