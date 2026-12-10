#pragma once

#include "../pch.h"
#include "../core/playback_state.h"

namespace nowbar::mac {

// Everything the view needs to draw one frame.
struct ModelSnapshot {
    bool has_track = false;      // a track is being displayed (playing or selected)
    bool playing = false;        // playing or paused
    bool paused = false;
    bool can_seek = false;
    double length = 0.0;         // seconds, 0 when unknown
    int playback_order = 0;      // 0 default, 1 repeat playlist, 2 repeat track, 4 shuffle tracks
    float volume_db = 0.0f;      // <= -100 means muted
    bool stop_after_current = false;
    bool mood = false;
    int rating = 0;              // 0 = unrated, 1..5
    std::string line1, line2, line3;
};

// Platform-neutral logic of the Now Bar panel: state tracking, title formatting,
// artwork lookup, and the actions behind each button. Ported from the behaviour
// of core/control_panel_core.cpp. Must be created, used and destroyed on the main thread.
class Model : public IPlaybackStateCallback {
public:
    using ArtworkBytes = std::shared_ptr<const std::vector<uint8_t>>;

    Model();
    ~Model();
    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

    // All callbacks run on the main thread.
    std::function<void()> on_change;                  // snapshot changed, redraw
    std::function<void()> on_time;                    // playback position changed (seek, tick)
    std::function<void(ArtworkBytes)> on_artwork;     // encoded image bytes, or null for "no artwork"

    const ModelSnapshot& snapshot() const { return m_snap; }
    double live_position() const;                     // current playback position in seconds

    // Re-evaluate everything (settings changed, view became visible, ...).
    void refresh(bool force_artwork = false);

    // Actions
    void play_pause();
    void previous();
    void next();
    void stop();
    void toggle_stop_after_current();
    void toggle_shuffle();
    void cycle_repeat();
    void seek(double seconds);
    void set_volume_slider(float position01);
    void toggle_mute();
    void volume_step(int direction);                  // +1 / -1
    void toggle_mood();
    void set_rating(int star);                        // clicking the active star clears it

    // Slider <-> dB, same curve as foobar2000's default volume control.
    static float db_to_slider(float db);
    static float slider_to_db(float slider);

    // IPlaybackStateCallback
    void on_playback_state_changed(const PlaybackState& state) override;
    void on_playback_time_changed(double time) override;
    void on_volume_changed(float volume_db) override;
    void on_track_changed() override;
    void on_track_info_changed() override;
    void on_dynamic_info_changed() override;

private:
    class PlaylistCb;
    class MetadbCb;
    class SelectionCb;
    struct Alive { Model* self; };

    metadb_handle_ptr display_track() const;
    metadb_handle_ptr focused_playlist_track() const;
    void update_lines(const metadb_handle_ptr& track, bool is_now_playing);
    void update_mood_rating(const metadb_handle_ptr& track);
    void request_artwork(const metadb_handle_ptr& track, bool is_now_playing);
    void fire_change() { if (on_change) on_change(); }

    ModelSnapshot m_snap;
    std::string m_art_key;
    uint64_t m_art_generation = 0;
    std::shared_ptr<abort_callback_impl> m_art_abort;
    std::shared_ptr<Alive> m_alive;
    float m_premute_db = -20.0f;

    // Cached compiled title formats (recompiled when the setting text changes).
    pfc::string8 m_fmt_src[3];
    titleformat_object::ptr m_fmt[3];
    titleformat_object::ptr m_fmt_rating;

    std::unique_ptr<PlaylistCb> m_playlist_cb;
    std::unique_ptr<MetadbCb> m_metadb_cb;
    std::unique_ptr<SelectionCb> m_selection_cb;
};

} // namespace nowbar::mac
