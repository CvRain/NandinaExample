# NandinaUI Examples

This repository contains small, manually authored examples for [NandinaUI](https://github.com/CvRain/NandinaUI).
The framework itself lives in the formal repository; this repository is intentionally limited to examples and
their build glue.

## Examples

- `nandina_empty_window` creates a window with a single label.
- `nandina_button_window` creates a window with a label and a button that updates the label.

## Build

Clone with submodules so the pinned NandinaUI SDK is available:

```sh
git clone --recurse-submodules https://github.com/CvRain/nandina_experiment.git
cd nandina_experiment
meson setup builddir -Dbuildtype=debug
meson compile -C builddir
./builddir/examples/empty_window/nandina_empty_window
./builddir/examples/button_window/nandina_button_window
```

If the repository was cloned without submodules, initialize them with:

```sh
git submodule update --init --recursive
```

The examples currently follow the Linux + C++26 support profile of NandinaUI.
