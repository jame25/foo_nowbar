#include "nowbar_settings.h"

// Settings storage for the macOS build. GUIDs are unique to this component.

namespace {
    cfg_bool g_cfg_infinite_playback_enabled(GUID { 0xaac9ffe1, 0x24b9, 0x45ad, { 0x87, 0x4a, 0x69, 0x4d, 0xbb, 0xf6, 0x97, 0xfb } }, false);
    cfg_int g_cfg_preview_mode(GUID { 0x5c703ee9, 0x51de, 0x4801, { 0x9e, 0x1b, 0x95, 0x24, 0xf9, 0xe4, 0x17, 0x48 } }, 0);
    cfg_bool g_cfg_skip_low_rating_enabled(GUID { 0x0a98038b, 0x1953, 0x4119, { 0x8a, 0x63, 0xc1, 0x13, 0x58, 0xba, 0xe9, 0xba } }, false);
    cfg_int g_cfg_skip_low_rating_threshold(GUID { 0xa106ba9e, 0x2a7a, 0x4795, { 0xb1, 0x8e, 0x82, 0x6e, 0x9c, 0xed, 0x7c, 0x57 } }, 2);
    cfg_string g_cfg_skip_custom_query(GUID { 0xbb65d47b, 0xa19f, 0x43c4, { 0xa8, 0x5f, 0x42, 0xb2, 0x25, 0x27, 0x9e, 0x19 } }, "");
    cfg_int g_cfg_selection_mode(GUID { 0x46f8d6b3, 0xd50d, 0x4214, { 0xb6, 0x04, 0xa9, 0x56, 0xdc, 0x27, 0x9d, 0xd8 } }, 0);
    cfg_string g_cfg_line1_format(GUID { 0x88228d04, 0xfd00, 0x43d6, { 0xa7, 0xb8, 0x31, 0xe4, 0x29, 0xbb, 0xdb, 0x8c } }, "%title%");
    cfg_string g_cfg_line2_format(GUID { 0xfb91ab41, 0x292d, 0x4f54, { 0xb1, 0x58, 0x90, 0xe3, 0xce, 0xaf, 0xf2, 0x55 } }, "%artist%");
    cfg_string g_cfg_line3_format(GUID { 0x56d15b33, 0x27cd, 0x4519, { 0x89, 0x0a, 0xd1, 0x5a, 0xd1, 0xf7, 0x1d, 0x67 } }, "");
    cfg_int g_cfg_mood_tag_mode(GUID { 0x8b4d5426, 0xbae1, 0x454c, { 0xa6, 0x8a, 0xb9, 0x99, 0xef, 0xe5, 0xa7, 0x3a } }, 0);
    cfg_bool g_cfg_mood_icon_visible(GUID { 0xc916aa65, 0x9ccc, 0x4b3e, { 0xbc, 0x6f, 0xc8, 0x88, 0xbc, 0x86, 0x2b, 0x30 } }, true);
    cfg_bool g_cfg_shuffle_icon_visible(GUID { 0x105f715d, 0x2a42, 0x4392, { 0x94, 0x2c, 0x28, 0xd9, 0x9e, 0x24, 0x49, 0x65 } }, true);
    cfg_bool g_cfg_repeat_icon_visible(GUID { 0xa1603532, 0xec6e, 0x4415, { 0x8d, 0x9b, 0x62, 0x5f, 0x88, 0xcb, 0xe8, 0x2b } }, true);
    cfg_bool g_cfg_stop_icon_visible(GUID { 0xede58e43, 0x133d, 0x4c64, { 0xa9, 0x3d, 0x16, 0x0a, 0xb8, 0xfc, 0x08, 0x53 } }, false);
    cfg_bool g_cfg_stop_after_current_icon_visible(GUID { 0x802e27c3, 0x0337, 0x4cc4, { 0xad, 0xc7, 0x4f, 0x3a, 0x2e, 0x2f, 0xd4, 0x9c } }, false);
    cfg_int g_cfg_rating_mode(GUID { 0xc49f3321, 0xd2a2, 0x4cf0, { 0x8e, 0xc2, 0xca, 0xf2, 0xd7, 0x6f, 0x1f, 0x1e } }, 1);
    cfg_bool g_cfg_volume_icon_visible(GUID { 0xa64d8d1d, 0x769e, 0x498c, { 0xb3, 0x5b, 0xa6, 0xdb, 0x4f, 0xb3, 0x8f, 0x14 } }, true);
    cfg_bool g_cfg_volume_bar_visible(GUID { 0xa49c32f9, 0xcdd0, 0x4678, { 0x9c, 0x7f, 0x01, 0x41, 0x5d, 0x75, 0x9f, 0xe2 } }, true);
    cfg_bool g_cfg_cover_artwork_visible(GUID { 0x6d6a2d77, 0x3662, 0x4e5b, { 0x80, 0x94, 0x83, 0xa1, 0x0c, 0x69, 0xb4, 0x9e } }, true);
    cfg_int g_cfg_cover_style(GUID { 0xa8520192, 0x4e7d, 0x4124, { 0xae, 0xbb, 0x5a, 0x05, 0xd5, 0x39, 0xe6, 0xbf } }, 0);
    cfg_bool g_cfg_seekbar_visible(GUID { 0x030648f0, 0xecaf, 0x4f87, { 0xa1, 0xef, 0x2e, 0x87, 0x3b, 0xf7, 0x52, 0xa5 } }, true);
}

const char* const k_nowbar_settings_changed_notification = "FooNowBarSettingsChanged";

bool get_nowbar_infinite_playback_enabled() { return g_cfg_infinite_playback_enabled.get(); }
void set_nowbar_infinite_playback_enabled(bool v) { g_cfg_infinite_playback_enabled.set(v); }
int get_nowbar_preview_mode() { return (int)g_cfg_preview_mode.get(); }
void set_nowbar_preview_mode(int v) { g_cfg_preview_mode.set(v); }
bool get_nowbar_skip_low_rating_enabled() { return g_cfg_skip_low_rating_enabled.get(); }
void set_nowbar_skip_low_rating_enabled(bool v) { g_cfg_skip_low_rating_enabled.set(v); }
int get_nowbar_skip_low_rating_threshold() { return (int)g_cfg_skip_low_rating_threshold.get(); }
void set_nowbar_skip_low_rating_threshold(int v) { g_cfg_skip_low_rating_threshold.set(v); }
pfc::string8 get_nowbar_skip_custom_query() { return g_cfg_skip_custom_query.get(); }
void set_nowbar_skip_custom_query(const char* v) { g_cfg_skip_custom_query.set(v); }
int get_nowbar_selection_mode() { return (int)g_cfg_selection_mode.get(); }
void set_nowbar_selection_mode(int v) { g_cfg_selection_mode.set(v); }
pfc::string8 get_nowbar_line1_format() { return g_cfg_line1_format.get(); }
void set_nowbar_line1_format(const char* v) { g_cfg_line1_format.set(v); }
pfc::string8 get_nowbar_line2_format() { return g_cfg_line2_format.get(); }
void set_nowbar_line2_format(const char* v) { g_cfg_line2_format.set(v); }
pfc::string8 get_nowbar_line3_format() { return g_cfg_line3_format.get(); }
void set_nowbar_line3_format(const char* v) { g_cfg_line3_format.set(v); }
int get_nowbar_mood_tag_mode() { return (int)g_cfg_mood_tag_mode.get(); }
void set_nowbar_mood_tag_mode(int v) { g_cfg_mood_tag_mode.set(v); }
bool get_nowbar_mood_icon_visible() { return g_cfg_mood_icon_visible.get(); }
void set_nowbar_mood_icon_visible(bool v) { g_cfg_mood_icon_visible.set(v); }
bool get_nowbar_shuffle_icon_visible() { return g_cfg_shuffle_icon_visible.get(); }
void set_nowbar_shuffle_icon_visible(bool v) { g_cfg_shuffle_icon_visible.set(v); }
bool get_nowbar_repeat_icon_visible() { return g_cfg_repeat_icon_visible.get(); }
void set_nowbar_repeat_icon_visible(bool v) { g_cfg_repeat_icon_visible.set(v); }
bool get_nowbar_stop_icon_visible() { return g_cfg_stop_icon_visible.get(); }
void set_nowbar_stop_icon_visible(bool v) { g_cfg_stop_icon_visible.set(v); }
bool get_nowbar_stop_after_current_icon_visible() { return g_cfg_stop_after_current_icon_visible.get(); }
void set_nowbar_stop_after_current_icon_visible(bool v) { g_cfg_stop_after_current_icon_visible.set(v); }
int get_nowbar_rating_mode() { return (int)g_cfg_rating_mode.get(); }
void set_nowbar_rating_mode(int v) { g_cfg_rating_mode.set(v); }
bool get_nowbar_volume_icon_visible() { return g_cfg_volume_icon_visible.get(); }
void set_nowbar_volume_icon_visible(bool v) { g_cfg_volume_icon_visible.set(v); }
bool get_nowbar_volume_bar_visible() { return g_cfg_volume_bar_visible.get(); }
void set_nowbar_volume_bar_visible(bool v) { g_cfg_volume_bar_visible.set(v); }
bool get_nowbar_cover_artwork_visible() { return g_cfg_cover_artwork_visible.get(); }
void set_nowbar_cover_artwork_visible(bool v) { g_cfg_cover_artwork_visible.set(v); }
int get_nowbar_cover_style() { return (int)g_cfg_cover_style.get(); }
void set_nowbar_cover_style(int v) { g_cfg_cover_style.set(v); }
bool get_nowbar_seekbar_visible() { return g_cfg_seekbar_visible.get(); }
void set_nowbar_seekbar_visible(bool v) { g_cfg_seekbar_visible.set(v); }
