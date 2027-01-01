#pragma once

#include <nandina/app/nan_store.hpp>
#include <nandina/reactive/batch.hpp>
#include <nandina/reactive/graph.hpp>
#include <nandina/reactive/signal.hpp>

#include <string>
#include <string_view>
#include <vector>

namespace account_portal {

    inline constexpr std::string_view kDemoMonoFontFamily = "families/demo-mono";

    /// 按用户名映射到挂载在 res://assets/ 下的头像图片 URI。
    [[nodiscard]] inline auto avatar_uri_for(std::string_view username) -> std::string {
        if (username == "bob") {
            return "res://assets/avator2.png";
        }
        return "res://assets/avator.jpg";
    }

    struct UserProfile {
        std::string username;
        std::string display_name;
        std::string role;
        std::string email;
        std::string bio;
        std::string avatar_uri;
        std::vector<std::string> permissions;
        std::vector<std::string> recent_activities;
    };

    /// 应用级共享状态：挂在 NanApplication 上，页面切换时保留，不随单个页面销毁。
    class AppStore final : public nandina::app::NanStore {
    public:
        explicit AppStore(nandina::reactive::Graph& graph)
            : logged_in(graph, false),
              current_user(graph, ""),
              display_name(graph, "未登录访客"),
              current_role(graph, "Guest"),
              current_email(graph, ""),
              current_bio(graph, ""),
              current_avatar(graph, ""),
              login_count(graph, 0),
              graph_(graph) {}

        /// 校验演示账号并原子更新登录态。
        /// 演示规则：用户名非空且密码为 "123456" 即可通过；内置 alice / bob 档案与各自头像。
        [[nodiscard]] auto sign_in(std::string_view username, std::string_view password) -> bool {
            if (username.empty() || password != "123456") {
                return false;
            }

            std::string name;
            std::string role;
            std::string email;
            std::string bio;
            if (username == "alice") {
                name = "Alice Chen";
                role = "平台架构师";
                email = "alice@nandina.dev";
                bio = "负责客户端渲染管线与路由框架演进，偏好声明式 UI。";
            } else if (username == "bob") {
                name = "Bob Lin";
                role = "交互设计师";
                email = "bob@nandina.dev";
                bio = "关注桌面端可读性、键盘可达性与微动效手感。";
            } else {
                name = std::string(username);
                role = "社区开发者";
                email = std::string(username) + "@nandina.dev";
                bio = "正在使用 NandinaUI 构建跨平台 C++26 桌面应用。";
            }

            auto avatar = avatar_uri_for(username);
            nandina::reactive::batch(graph_, [&] {
                logged_in.set(true);
                current_user.set(std::string(username));
                display_name.set(std::move(name));
                current_role.set(std::move(role));
                current_email.set(std::move(email));
                current_bio.set(std::move(bio));
                current_avatar.set(std::move(avatar));
                login_count.update([](int& count) { ++count; });
            });
            return true;
        }

        /// 退出登录并清空会话信息。
        void sign_out() {
            nandina::reactive::batch(graph_, [&] {
                logged_in.set(false);
                current_user.set("");
                display_name.set("未登录访客");
                current_role.set("Guest");
                current_email.set("");
                current_bio.set("");
                current_avatar.set("");
            });
        }

        [[nodiscard]] auto profile_snapshot() const -> UserProfile {
            const auto& user = current_user.peek();
            UserProfile profile{
                .username = user,
                .display_name = display_name.peek(),
                .role = current_role.peek(),
                .email = current_email.peek(),
                .bio = current_bio.peek(),
                .avatar_uri = current_avatar.peek(),
                .permissions = {
                    "profile:read — 查看个人档案与登录会话",
                    "workspace:edit — 编辑工作区布局与主题偏好",
                    "router:inspect — 查看页面导航与分帧耗时诊断",
                },
                .recent_activities = {
                    "通过账号密码完成本地会话验证",
                    "加载应用级 AppStore 并同步侧边栏登录状态",
                    "挂载本地 assets/ 资源目录并加载当前用户头像与演示字体",
                },
            };
            if (user == "alice") {
                profile.permissions.push_back("release:approve — 审核发布门禁与视觉基线");
            }
            return profile;
        }

        nandina::reactive::Signal<bool> logged_in;
        nandina::reactive::Signal<std::string> current_user;
        nandina::reactive::Signal<std::string> display_name;
        nandina::reactive::Signal<std::string> current_role;
        nandina::reactive::Signal<std::string> current_email;
        nandina::reactive::Signal<std::string> current_bio;
        nandina::reactive::Signal<std::string> current_avatar;
        nandina::reactive::Signal<int> login_count;

    private:
        nandina::reactive::Graph& graph_;
    };

} // namespace account_portal
