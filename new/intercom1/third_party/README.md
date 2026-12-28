# LVGL provenance

This distribution includes an offline source subset of [LVGL v9.3.0](https://github.com/lvgl/lvgl/releases/tag/v9.3.0).
The upstream tag archive from https://codeload.github.com/lvgl/lvgl/tar.gz/refs/tags/v9.3.0 had SHA-256 `4933becfd3603b29158a5d04138139582836ef2bc17beb6c39dccda9cb0d32e7`.

The repackaged archive contains unmodified copies of src/, env_support/cmake/, scripts/built_in_font/font_license/, CMakeLists.txt, COPYRIGHTS.md, LICENCE.txt, lv_conf_template.h, lv_version.h, lv_version.h.in, lvgl.h, lvgl.pc.in and lvgl_private.h. It omits demos, examples and unrelated material. Its SHA-256 is checked in cmake/lvgl.cmake on extraction.

See LVGL-LICENCE.txt and the unpacked COPYRIGHTS.md, src/ and scripts/built_in_font/font_license/ for library and font notices. SDL2 and ffmpeg are system packages and are not bundled.
