#include "main_window.hpp"

auto main() -> int {
    const nandina::app::WindowConfig window_config{
        .title = "02_hello_window",
        .width = 640,
        .height = 480,
    };
    nandina::app::NanApplication application{
        nandina::app::NanApplicationConfig::for_process("com.nandina.example.hello_window")
    };
    hello_window::MainWindow window{application, window_config};
    return application.run(window);
}
