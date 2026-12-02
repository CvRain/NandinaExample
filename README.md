![nandina_cover](docs/images/nandina_cover_2.jpg)

<div align="center">

# NandinaUI · 南天竹

**一个基于 C++26 的桌面 GUI 框架 —— 让编写桌面应用成为一件舒服的事。**

[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![Version](https://img.shields.io/badge/version-0.1.0--alpha.1-blue.svg)](release-metadata.toml)
[![C++](https://img.shields.io/badge/C%2B%2B-26-00599C.svg)]()
[![CI](https://github.com/CvRain/NandinaUI/actions/workflows/ci.yml/badge.svg)](https://github.com/CvRain/NandinaUI/actions/workflows/ci.yml)

</div>

## 简介

NandinaUI（南天竹）是一个用 **C++26** 编写、基于 **Meson** 构建的**原生桌面 UI 框架**。它把「声明式 UI」「响应式状态」「动画」「主题」「资源管理」等现代应用开发体验带进 C++，让你用一套简洁、类型安全的 DSL 构建桌面界面，而无需在繁琐的样板代码之间来回穿梭。

项目在开发时参考了现有主流框架的设计思路，如 `Angular` 的页面调度与响应式机制、`Shadcn` 的 primitives + token 组件设计、`Slint` 的脏数据更新与文件渲染机制、`Qt` 的新信号槽机制与组件 API 设计。

**当前仓库为正式组件库 NandinaUI 的代码示例库，存放示例代码与演示应用。**

## 构建

```bash
meson setup buildDir
meson compile -C buildDir
```

NandinaUI 以源码子项目引入；根 `meson.build` 已关闭框架开发期开关（测试、showcase、
notebook、probe、playground）。构建配置、IDE 目标列表的来源与重建步骤见
[构建与 IDE 配置](docs/build.md)；示例选题与学习路径见
[示例库规划](docs/examples-roadmap.md)。


## 📄 许可证

本项目以 [MIT License](LICENSE) 开源。
