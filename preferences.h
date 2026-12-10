#pragma once

#include "pch.h"

#ifndef _WIN32
// macOS: portable subset of the settings API, backed by cfg_var.
#include "mac/nowbar_settings.h"
#else
#include "resource.h"

// GUID for the Now Bar preferences page (defined in preferences.cpp)
extern const GUID guid_nowbar_preferences_page;

// Configuration access functions
int get_nowbar_theme_mode();  // 0=Auto, 1=Dark, 2=Light
bool get_nowbar_cover_margin();  // true=Yes (margin), false=No (edge-to-edge)
int get_nowbar_cover_style();  // 0=Square, 1=Rounded
bool get_nowbar_cover_artwork_visible();  // true=Yes (show), false=No (hide)
int get_nowbar_bar_style();  // 0=Pill-shaped, 1=Rectangular
bool get_nowbar_seekbar_visible();  // true=On, false=Off
int get_nowbar_seekbar_length();  // 0=Fixed, 1=Scaling
int get_nowbar_seekbar_position();  // -100 to +100 pixel offset
bool get_nowbar_button_scaling_enabled();  // true=Fixed button size, false=Dynamic scaling
int get_nowbar_button_scaling_percent();   // 50-100 (percentage of maximum button size, default 80)
void set_nowbar_button_scaling_enabled(bool enabled);
void set_nowbar_button_scaling_percent(int percent);
bool get_nowbar_mood_icon_visible();  // true=Show, false=Hidden
bool get_nowbar_shuffle_icon_visible();  // true=Show, false=Hidden
bool get_nowbar_repeat_icon_visible();  // true=Show, false=Hidden
bool get_nowbar_rating_visible();  // true=Show or Line 3, false=Hidden
int get_nowbar_rating_mode();  // 0=Hidden, 1=Show, 2=Line 3
int get_nowbar_mood_tag_mode();  // 0=FEEDBACK, 1=2003_LOVED, 2=LFM_LOVED, 3=SMP_LOVED, 4=MOOD
bool get_nowbar_stop_icon_visible();  // true=Show, false=Hidden
bool get_nowbar_stop_after_current_icon_visible();  // true=Show, false=Hidden
bool get_nowbar_super_icon_visible();  // true=Show, false=Hidden
bool get_nowbar_miniplayer_icon_visible();  // true=Show, false=Hidden
bool get_nowbar_hover_circles_enabled();  // true=Yes (show), false=No (hide)
int get_nowbar_alternate_icons_style();  // 0=Style 1, 1=Style 2, 2=Style 3
int get_nowbar_play_icon_style();  // 0=Normal, 1=Inverted
bool get_nowbar_cbutton_autohide();  // true=Yes (auto-hide), false=No
bool get_nowbar_volume_icon_visible();  // true=Show, false=Hidden
bool get_nowbar_volume_bar_visible();  // true=Show, false=Hidden
bool get_nowbar_volume_number_enabled();  // true=Enabled, false=Disabled
bool get_nowbar_playback_time_visible();  // true=Show, false=Hidden
bool get_nowbar_infinite_playback_enabled();  // true=Enabled, false=Disabled
void set_nowbar_infinite_playback_enabled(bool enabled);  // Toggle infinite playback mode
int get_nowbar_preview_mode();  // 0=Off, 1=35%, 2=50%, 3=60sec
void set_nowbar_preview_mode(int mode);  // Set playback preview mode
bool get_nowbar_skip_low_rating_enabled();  // true=Enabled, false=Disabled
void set_nowbar_skip_low_rating_enabled(bool enabled);  // Toggle skip low rating
int get_nowbar_skip_low_rating_threshold();  // 1, 2, 3, or 4 (custom query)
void set_nowbar_skip_low_rating_threshold(int threshold);  // Set skip rating threshold
pfc::string8 get_nowbar_skip_custom_query();  // Custom skip condition (foobar2000 query syntax)

// Settings snapshot carried in DUI element configuration (Export/Import Theme)
void write_nowbar_settings_snapshot(stream_writer* out, abort_callback& abort);
bool read_nowbar_settings_snapshot(stream_reader* in, abort_callback& abort);  // true if settings were applied
int get_nowbar_selection_mode();  // 0=Prioritize Now Playing Mode, 1=Follow Selection
void set_nowbar_selection_mode(int mode);  // Set selection mode
bool get_nowbar_spectrum_visible();  // true=Enabled, false=Disabled
int get_nowbar_visualization_mode();  // 0=Disabled, 1=Spectrum, 2=Waveform
COLORREF get_nowbar_spectrum_color();
int get_nowbar_spectrum_width();     // 0=Thin, 1=Normal, 2=Wide
int get_nowbar_spectrum_style();     // 0=Mono, 1=Curve, 2=Dominoes
int get_nowbar_spectrum_height();    // 0=Low, 1=Normal, 2=High
int get_nowbar_spectrum_opacity();       // 0-100
int get_nowbar_spectrum_gradient_mode(); // 0=Adaptive, 1=Solid, 2=Gradient, 3=Frequency
COLORREF get_nowbar_spectrum_color2();   // Gradient bottom color
bool get_nowbar_vis_60fps();
COLORREF get_nowbar_waveform_color();
COLORREF get_nowbar_waveform_unplayed_color();
int get_nowbar_waveform_width();     // 0=Thin, 1=Wide, 2=Wide (4K)
int get_nowbar_waveform_style();     // 0=Waveform 1 (Bottom bars), 1=Waveform 2 (Centered envelope)
int get_nowbar_background_style();  // 0=Solid, 1=Artwork Colors, 2=Blurred Artwork
bool get_nowbar_smooth_animations_enabled();  // true=Enabled, false=Disabled
COLORREF get_nowbar_button_accent_color();    // Button accent color for shuffle/repeat
COLORREF get_nowbar_progress_accent_color();  // Progress bar fill color
COLORREF get_nowbar_volume_accent_color();    // Volume bar fill color
COLORREF get_nowbar_play_accent_color();      // Play/Pause button accent color
COLORREF get_nowbar_hover_color();            // Button hover circle color
bool get_nowbar_custom_button_accent_enabled();
bool get_nowbar_custom_play_accent_enabled();
bool get_nowbar_custom_progress_accent_enabled();
bool get_nowbar_custom_volume_accent_enabled();
bool get_nowbar_custom_hover_color_enabled();
bool get_nowbar_custom_spectrum_color_enabled();
bool get_nowbar_custom_waveform_color_enabled();
bool get_nowbar_custom_waveform_unplayed_enabled();
COLORREF get_nowbar_progress_track_color();
bool get_nowbar_custom_progress_track_enabled();
COLORREF get_nowbar_volume_track_color();
bool get_nowbar_custom_volume_track_enabled();
bool get_nowbar_online_artwork();  // true=Enabled, false=Disabled (requires foo_artwork)
bool get_nowbar_custom_button_visible();  // true=Show, false=Hidden
int get_nowbar_custom_button_action();  // 0=None, 1=Open URL, 2=Run Executable, 3=Foobar2k Action, 4=Open Folder, 5=Output Device
pfc::string8 get_nowbar_custom_button_url();
pfc::string8 get_nowbar_custom_button_executable();
pfc::string8 get_nowbar_custom_button_fb2k_action();

// Multi-button configuration accessors (for Custom Button tab)
bool get_nowbar_cbutton_enabled(int button_index);  // 0-5, returns enabled state
int get_nowbar_cbutton_action(int button_index);    // 0-5, returns action 0-5
pfc::string8 get_nowbar_cbutton_path(int button_index);  // 0-5, returns path string
pfc::string8 get_nowbar_cbutton_icon_path(int button_index);  // 0-5, returns glyph character string
int get_nowbar_cbutton_glyph_size(int button_index);  // 0-5, returns glyph size percentage (default 80)
pfc::string8 get_nowbar_cbutton_font(int button_index);  // 0-5, returns font name (default "Segoe UI")
pfc::string8 get_nowbar_cbutton_label(int button_index);  // 0-5, returns tooltip label (or "Button #N" if empty)
bool get_nowbar_3d_buttons_enabled();  // true=3D raised style, false=flat style

// Config file accessors for all 12 custom buttons (buttons 7-12 are hidden, keyboard-only)
int get_config_button_action(int button_index);       // 0-11, returns action 0-5 from config file
pfc::string8 get_config_button_path(int button_index);  // 0-11, returns path from config file
pfc::string8 get_config_button_label(int button_index); // 0-11, returns label from config file
void reload_custom_button_config();  // Reload config file from disk

// Display format configuration functions
pfc::string8 get_nowbar_line1_format();
pfc::string8 get_nowbar_line2_format();
pfc::string8 get_nowbar_line3_format();

// Config directory helpers
pfc::string8 get_config_dir_path();
void ensure_config_dir_exists();

// Execute a foobar2000 main menu command by path
bool execute_fb2k_action_by_path(const char* path);

// Command state information for toggle-type commands
struct CommandState {
    bool found = false;      // Command exists in menu system
    bool checked = false;    // Toggle is ON (flag_checked)
    bool disabled = false;   // Command unavailable (flag_disabled)

    // Cached lookup reference to avoid re-enumerating all services on every poll.
    // After the first successful lookup, subsequent polls use the cached reference
    // and call get_display() directly, avoiding dynamic_instantiate() calls on
    // other components' menu trees (which can crash if those components aren't
    // thread-safe, e.g. ESLyric with multi-threaded rendering).
    bool cache_valid = false;
    bool is_context_menu = false;  // true = context menu, false = main menu
    bool is_dynamic = false;       // true = dynamic sub-command
    service_ptr_t<mainmenu_commands> cached_service;
    uint32_t cached_command_index = 0;
    pfc::string8 cached_dynamic_subpath;   // For dynamic commands: full target path to match
    pfc::string8 cached_dynamic_basepath;  // For dynamic commands: parent group path prefix
};

// Query the state of a foobar2000 menu command without executing it.
// On first call for a given path, does full enumeration and caches the result.
// On subsequent calls with a cached CommandState, uses the fast path.
CommandState get_fb2k_action_state_by_path(const char* path, bool skip_context_menu = false);
void poll_fb2k_action_state(CommandState& state);

// Get the effective background color for the current theme mode configuration
// Can be called early before core is fully initialized
COLORREF get_nowbar_initial_bg_color();

// Font configuration functions
bool get_nowbar_use_custom_fonts();
LOGFONT get_nowbar_artist_font();
LOGFONT get_nowbar_track_font();
LOGFONT get_nowbar_line3_font();
LOGFONT get_nowbar_time_font();
void set_nowbar_artist_font(const LOGFONT& font);
void set_nowbar_track_font(const LOGFONT& font);
void set_nowbar_line3_font(const LOGFONT& font);
void set_nowbar_time_font(const LOGFONT& font);
void reset_nowbar_fonts();
LOGFONT get_nowbar_default_font(bool is_artist);
LOGFONT get_nowbar_default_time_font();
void set_nowbar_track_font_color(COLORREF color);
void set_nowbar_artist_font_color(COLORREF color);
void set_nowbar_line3_font_color(COLORREF color);
void set_nowbar_time_font_color(COLORREF color);
bool get_nowbar_track_font_color(COLORREF& color);
bool get_nowbar_artist_font_color(COLORREF& color);
bool get_nowbar_line3_font_color(COLORREF& color);
bool get_nowbar_time_font_color(COLORREF& color);

// Preferences page instance - the actual dialog
class nowbar_preferences : public preferences_page_instance {
private:
    HWND m_hwnd;
    preferences_page_callback::ptr m_callback;
    bool m_has_changes;
    fb2k::CCoreDarkModeHooks m_darkMode;
    int m_current_tab;  // 0 = General, 1 = Fonts
    
public:
    nowbar_preferences(preferences_page_callback::ptr callback);
    
    // preferences_page_instance implementation
    HWND get_wnd() override;
    t_uint32 get_state() override;
    void apply() override;
    void reset() override;
    
    // Dialog procedure
    static INT_PTR CALLBACK ConfigProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
    
private:
    void on_changed();
    void apply_settings();
    void reset_settings();
    void update_font_displays();
    void select_artist_font();
    void select_track_font();
    void select_line3_font();
    void select_time_font();
    pfc::string8 format_font_name(const LOGFONT& lf);
    
    // Tab control methods
    void init_tab_control();
    void switch_tab(int tab);
};

// Preferences page factory
class nowbar_preferences_page : public preferences_page_v3 {
public:
    const char* get_name() override;
    GUID get_guid() override;
    GUID get_parent_guid() override;
    preferences_page_instance::ptr instantiate(HWND parent, preferences_page_callback::ptr callback) override;
};

#endif // _WIN32
