#pragma once

// macOS settings for foo_nowbar. Same function names/semantics as the
// Windows preferences.h so shared code (core/playback_state.cpp) compiles
// unchanged. Backed by cfg_var; edited through the macOS preferences page.

#include "pch.h"

bool get_nowbar_infinite_playback_enabled();
void set_nowbar_infinite_playback_enabled(bool v);
int get_nowbar_preview_mode();
void set_nowbar_preview_mode(int v);
bool get_nowbar_skip_low_rating_enabled();
void set_nowbar_skip_low_rating_enabled(bool v);
int get_nowbar_skip_low_rating_threshold();
void set_nowbar_skip_low_rating_threshold(int v);
pfc::string8 get_nowbar_skip_custom_query();
void set_nowbar_skip_custom_query(const char* v);
int get_nowbar_selection_mode();
void set_nowbar_selection_mode(int v);
pfc::string8 get_nowbar_line1_format();
void set_nowbar_line1_format(const char* v);
pfc::string8 get_nowbar_line2_format();
void set_nowbar_line2_format(const char* v);
pfc::string8 get_nowbar_line3_format();
void set_nowbar_line3_format(const char* v);
int get_nowbar_mood_tag_mode();
void set_nowbar_mood_tag_mode(int v);
bool get_nowbar_mood_icon_visible();
void set_nowbar_mood_icon_visible(bool v);
bool get_nowbar_shuffle_icon_visible();
void set_nowbar_shuffle_icon_visible(bool v);
bool get_nowbar_repeat_icon_visible();
void set_nowbar_repeat_icon_visible(bool v);
bool get_nowbar_stop_icon_visible();
void set_nowbar_stop_icon_visible(bool v);
bool get_nowbar_stop_after_current_icon_visible();
void set_nowbar_stop_after_current_icon_visible(bool v);
int get_nowbar_rating_mode();
void set_nowbar_rating_mode(int v);
bool get_nowbar_volume_icon_visible();
void set_nowbar_volume_icon_visible(bool v);
bool get_nowbar_volume_bar_visible();
void set_nowbar_volume_bar_visible(bool v);
bool get_nowbar_cover_artwork_visible();
void set_nowbar_cover_artwork_visible(bool v);
int get_nowbar_cover_style();
void set_nowbar_cover_style(int v);
bool get_nowbar_seekbar_visible();
void set_nowbar_seekbar_visible(bool v);

// Value documentation:
//   selection_mode: 0 = Prioritize Now Playing, 1 = Follow Selection
//   preview_mode: 0 = Off, 1 = 35%, 2 = 50%, 3 = 60 sec
//   skip_low_rating_threshold: 1, 2, 3, or 4 (custom query)
//   mood_tag_mode: 0 = FEEDBACK, 1 = 2003_LOVED, 2 = LFM_LOVED, 3 = SMP_LOVED, 4 = MOOD
//   rating_mode: 0 = Hidden, 1 = Show
//   cover_style: 0 = Square, 1 = Rounded

// Posted (as NSNotification name string) after any setting changes through the prefs page.
extern const char* const k_nowbar_settings_changed_notification;
