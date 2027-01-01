#include "app_store.hpp"
#include "main_window.hpp"

#include <nandina/app/nan_application.hpp>
#include <nandina/app/window_config.hpp>
#include <nandina/foundation/nan_logger.hpp>
#include <nandina/resource/resource.hpp>
#include <nandina/theme/font_request.hpp>

#include <filesystem>
#include <string>

namespace {
    auto resolve_assets_dir(const char* argv0) -> std::filesystem::path {
        std::error_code ec;
        if (argv0 != nullptr && *argv0 != '\0') {
            const auto exe_dir = std::filesystem::weakly_canonical(argv0, ec).parent_path();
            if (!ec) {
                const auto adjacent = exe_dir / "assets";
                if (std::filesystem::is_directory(adjacent, ec)) {
                    return adjacent;
                }
            }
        }

        const auto cwd_assets = std::filesystem::current_path(ec) / "assets";
        if (!ec && std::filesystem::is_directory(cwd_assets, ec)) {
            return cwd_assets;
        }

#ifdef NANDINA_EXAMPLE_ASSETS_DIR
        const std::filesystem::path source_assets{NANDINA_EXAMPLE_ASSETS_DIR};
        if (std::filesystem::is_directory(source_assets, ec)) {
            return source_assets;
        }
#endif
        return cwd_assets;
    }
} // namespace

auto main(int argc, char* argv[]) -> int {
    using namespace nandina;

    app::NanApplication app;

    // 1. 在窗口打开前挂载本地资源目录：
    //    assets/ 下的文件会以 "assets/<相对路径>" 作为逻辑键暴露，
    //    例如 assets/avator.jpg -> res://assets/avator.jpg。
    const auto assets_dir = resolve_assets_dir(argc > 0 ? argv[0] : nullptr);
    if (const auto mounted = app.mount_directory(assets_dir, "assets"); !mounted) {
        log::warn(
            "08_theme_and_resources: failed to mount assets from '{}': {}",
            assets_dir.string(),
            mounted.error().message
        );
    } else {
        // 2. 注册应用自带的等宽演示字体族（局部使用，未覆盖的字符如中文会自动回退到系统 UI 字体）
        const auto font_registered = app.register_font_family(theme::FontFamilyDeclaration{
            .family = resource::ResourceKey(std::string(account_portal::kDemoMonoFontFamily)),
            .faces = {
                theme::FontFaceDeclaration{
                    .resource = resource::ResourceKey("assets/fonts/jetbrains-mono-regular.ttf"),
                    .weight = 400,
                    .slant = theme::FontSlant::normal,
                },
            },
        });
        if (!font_registered) {
            log::warn(
                "08_theme_and_resources: failed to register demo font: {}",
                font_registered.error()
            );
        }
    }

    auto& store = app.use_store<account_portal::AppStore>();

    account_portal::MainWindow window{
        app,
        store,
        app::WindowConfig{
            .title = "08_theme_and_resources",
            .width = 960,
            .height = 640,
        },
    };
    return app.run(window);
}
