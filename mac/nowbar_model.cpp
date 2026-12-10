#include "nowbar_model.h"
#include "nowbar_settings.h"

#include <ctime>

namespace nowbar::mac {

// ---------------------------------------------------------------------------
// Callback helpers
// ---------------------------------------------------------------------------

class Model::PlaylistCb : public playlist_callback_impl_base {
public:
    explicit PlaylistCb(Model* owner)
        : playlist_callback_impl_base(flag_on_item_focus_change | flag_on_playback_order_changed),
          m_owner(owner) {}
    void on_item_focus_change(t_size, t_size, t_size) override { m_owner->refresh(); }
    void on_playback_order_changed(t_size new_order) override {
        m_owner->m_snap.playback_order = (int)new_order;
        m_owner->fire_change();
    }
private:
    Model* m_owner;
};

class Model::MetadbCb : public metadb_io_callback_dynamic_impl_base {
public:
    explicit MetadbCb(Model* owner) : m_owner(owner) {}
    void on_changed_sorted(metadb_handle_list_cref items_sorted, bool) override {
        metadb_handle_ptr t = m_owner->display_track();
        if (t.is_valid() &&
            metadb_handle_list_helper::bsearch_by_pointer(items_sorted, t) != pfc_infinite) {
            m_owner->refresh();
        }
    }
private:
    Model* m_owner;
};

class Model::SelectionCb : public ui_selection_callback_impl_base_ex<ui_selection_manager_v2::flag_no_now_playing> {
public:
    explicit SelectionCb(Model* owner) : m_owner(owner) {}
    void on_selection_changed(metadb_handle_list_cref) override {
        if (get_nowbar_selection_mode() == 1 || !(m_owner->m_snap.playing)) m_owner->refresh();
    }
private:
    Model* m_owner;
};

// ---------------------------------------------------------------------------
// Volume curve (identical to the Windows build / foobar2000 default)
// ---------------------------------------------------------------------------

float Model::db_to_slider(float db) {
    double p = std::pow(2.0, db / 10.0);
    if (p < 0.0) p = 0.0;
    if (p > 1.0) p = 1.0;
    return (float)p;
}

float Model::slider_to_db(float s) {
    if (s <= 0.0f) return -100.0f;
    double v = 10.0 * std::log2((double)s);
    if (v < -100.0) v = -100.0;
    return (float)v;
}

// ---------------------------------------------------------------------------
// Lifetime
// ---------------------------------------------------------------------------

Model::Model() : m_alive(std::make_shared<Alive>(Alive{this})) {
    PlaybackStateManager::get().register_callback(this);
    m_playlist_cb = std::make_unique<PlaylistCb>(this);
    m_metadb_cb = std::make_unique<MetadbCb>(this);
    m_selection_cb = std::make_unique<SelectionCb>(this);
    refresh(true);
}

Model::~Model() {
    m_alive->self = nullptr;
    if (m_art_abort) m_art_abort->abort();
    if (PlaybackStateManager::is_available()) {
        PlaybackStateManager::get().unregister_callback(this);
    }
    m_selection_cb.reset();
    m_metadb_cb.reset();
    m_playlist_cb.reset();
}

double Model::live_position() const {
    auto pc = playback_control::get();
    return (pc->is_playing() || pc->is_paused()) ? pc->playback_get_position() : 0.0;
}

// ---------------------------------------------------------------------------
// Track selection
// ---------------------------------------------------------------------------

metadb_handle_ptr Model::focused_playlist_track() const {
    auto pm = playlist_manager::get();
    t_size active = pm->get_active_playlist();
    if (active != pfc_infinite) {
        t_size focus = pm->playlist_get_focus_item(active);
        metadb_handle_ptr t;
        if (focus != pfc_infinite && pm->playlist_get_item_handle(t, active, focus) && t.is_valid()) return t;
    }
    return metadb_handle_ptr();
}

metadb_handle_ptr Model::display_track() const {
    auto pc = playback_control::get();
    const bool active = pc->is_playing() || pc->is_paused();
    metadb_handle_ptr now;
    const bool have_now = active && pc->get_now_playing(now) && now.is_valid();

    auto selected = [&]() -> metadb_handle_ptr {
        metadb_handle_list list;
        if (static_api_test_t<ui_selection_manager_v2>()) {
            ui_selection_manager_v2::get()->get_selection(list, ui_selection_manager_v2::flag_no_now_playing);
        }
        if (list.get_count() > 0 && list[0].is_valid()) return list[0];
        return focused_playlist_track();
    };

    if (get_nowbar_selection_mode() == 0) {
        return have_now ? now : selected();
    }
    metadb_handle_ptr sel = selected();
    if (sel.is_valid()) return sel;
    return have_now ? now : metadb_handle_ptr();
}

// ---------------------------------------------------------------------------
// State refresh
// ---------------------------------------------------------------------------

void Model::update_lines(const metadb_handle_ptr& track, bool is_now_playing) {
    const pfc::string8 src[3] = {
        get_nowbar_line1_format(), get_nowbar_line2_format(), get_nowbar_line3_format()
    };
    std::string* out[3] = { &m_snap.line1, &m_snap.line2, &m_snap.line3 };
    auto pc = playback_control::get();
    for (int i = 0; i < 3; ++i) {
        out[i]->clear();
        if (src[i].is_empty() || !track.is_valid()) continue;
        if (!m_fmt[i].is_valid() || m_fmt_src[i] != src[i]) {
            m_fmt[i].release();
            titleformat_compiler::get()->compile_safe(m_fmt[i], src[i]);
            m_fmt_src[i] = src[i];
        }
        if (!m_fmt[i].is_valid()) continue;
        pfc::string8 text;
        if (is_now_playing) {
            // Merges dynamic stream metadata (internet radio) with file metadata.
            pc->playback_format_title(nullptr, text, m_fmt[i], nullptr, playback_control::display_level_all);
        } else {
            track->format_title(nullptr, text, m_fmt[i], nullptr);
        }
        *out[i] = text.c_str();
    }
}

static const char* mood_tag_name(int mode) {
    switch (mode) {
    case 0: return "FEEDBACK";
    case 1: return "2003_LOVED";
    case 2: return "LFM_LOVED";
    case 3: return "SMP_LOVED";
    default: return "MOOD";
    }
}

void Model::update_mood_rating(const metadb_handle_ptr& track) {
    m_snap.mood = false;
    m_snap.rating = 0;
    if (!track.is_valid()) return;

    const int mode = get_nowbar_mood_tag_mode();
    metadb_info_container::ptr info = track->get_info_ref();
    if (info.is_valid()) {
        const char* v = info->info().meta_get(mood_tag_name(mode), 0);
        if (v && *v) m_snap.mood = (mode == 0) ? (strcmp(v, "1") == 0) : true;
    }

    try {
        if (!m_fmt_rating.is_valid()) titleformat_compiler::get()->compile_safe(m_fmt_rating, "%rating%");
        if (m_fmt_rating.is_valid()) {
            pfc::string8 s;
            track->format_title(nullptr, s, m_fmt_rating, nullptr);
            int r = s.is_empty() ? 0 : atoi(s.c_str());
            m_snap.rating = (r >= 1 && r <= 5) ? r : 0;
        }
    } catch (...) {}
}

void Model::refresh(bool force_artwork) {
    auto pc = playback_control::get();
    metadb_handle_ptr track = display_track();

    metadb_handle_ptr now;
    const bool active = pc->is_playing() || pc->is_paused();
    const bool is_now = active && track.is_valid() && pc->get_now_playing(now) && now == track;

    m_snap.has_track = track.is_valid();
    m_snap.playing = active;
    m_snap.paused = pc->is_paused();
    m_snap.can_seek = active && pc->playback_can_seek();
    m_snap.length = is_now ? pc->playback_get_length() : (track.is_valid() ? track->get_length() : 0.0);
    m_snap.playback_order = (int)playlist_manager::get()->playback_order_get_active();
    m_snap.volume_db = pc->get_volume();
    m_snap.stop_after_current = pc->get_stop_after_current();

    update_lines(track, is_now);
    update_mood_rating(track);

    // Artwork is only re-requested when the thing it depends on changes.
    std::string key;
    if (track.is_valid()) {
        key = std::string(track->get_path()) + "|" + std::to_string(track->get_subsong_index());
        if (is_now) key += "|" + m_snap.line1 + "|" + m_snap.line2;  // streams change cover per song
    }
    if (force_artwork || key != m_art_key) {
        m_art_key = key;
        request_artwork(track, is_now);
    }

    fire_change();
}

// ---------------------------------------------------------------------------
// Artwork
// ---------------------------------------------------------------------------

void Model::request_artwork(const metadb_handle_ptr& track, bool is_now_playing) {
    const uint64_t gen = ++m_art_generation;
    if (m_art_abort) m_art_abort->abort();
    m_art_abort = std::make_shared<abort_callback_impl>();

    if (!track.is_valid() || !get_nowbar_cover_artwork_visible()) {
        if (on_artwork) on_artwork(nullptr);
        return;
    }

    // Remote streams only have artwork while actually playing, and opening a live
    // URL may block on the network, so only extract embedded art for local files.
    const pfc::string8 path = track->get_path();
    const bool is_stream = strstr(path.c_str(), "://") != nullptr &&
                           !path.has_prefix("file-relative://") &&
                           filesystem::g_is_remote_or_unrecognized(path.c_str());
    if (is_stream) {
        if (on_artwork) on_artwork(nullptr);
        return;
    }
    (void)is_now_playing;

    std::weak_ptr<Alive> weak = m_alive;
    std::shared_ptr<abort_callback_impl> abort = m_art_abort;
    std::thread([weak, abort, track, gen]() {
        ArtworkBytes result;
        try {
            auto mgr = album_art_manager_v3::get();
            auto extractor = mgr->open(pfc::list_single_ref_t<metadb_handle_ptr>(track),
                                       pfc::list_single_ref_t<GUID>(album_art_ids::cover_front), *abort);
            album_art_data_ptr data;
            bool ok = extractor.is_valid() && extractor->query(album_art_ids::cover_front, data, *abort);
            if (!ok) {
                // Fall back to the "no cover" stub image configured in foobar2000.
                auto stub = mgr->open_stub(*abort);
                ok = stub.is_valid() && stub->query(album_art_ids::cover_front, data, *abort);
            }
            if (ok && data.is_valid() && data->get_size() > 0) {
                const uint8_t* p = (const uint8_t*)data->get_ptr();
                result = std::make_shared<const std::vector<uint8_t>>(p, p + data->get_size());
            }
        } catch (...) {}
        if (abort->is_aborting()) return;
        fb2k::inMainThread([weak, result, gen]() {
            auto alive = weak.lock();
            if (!alive || !alive->self) return;
            Model* self = alive->self;
            if (gen != self->m_art_generation) return;  // superseded by a newer request
            if (self->on_artwork) self->on_artwork(result);
        });
    }).detach();
}

// ---------------------------------------------------------------------------
// IPlaybackStateCallback
// ---------------------------------------------------------------------------

void Model::on_playback_state_changed(const PlaybackState&) { refresh(); }
void Model::on_track_changed() { refresh(true); }
void Model::on_track_info_changed() { refresh(); }
void Model::on_dynamic_info_changed() { refresh(); }

void Model::on_playback_time_changed(double) {
    if (on_time) on_time();
}

void Model::on_volume_changed(float volume_db) {
    m_snap.volume_db = volume_db;
    fire_change();
}

// ---------------------------------------------------------------------------
// Actions
// ---------------------------------------------------------------------------

void Model::play_pause() { playback_control::get()->play_or_pause(); }
void Model::previous() { playback_control::get()->previous(); }
void Model::next() { playback_control::get()->next(); }
void Model::stop() { playback_control::get()->stop(); }

void Model::toggle_stop_after_current() {
    auto pc = playback_control::get();
    pc->set_stop_after_current(!pc->get_stop_after_current());
    m_snap.stop_after_current = pc->get_stop_after_current();
    fire_change();
}

void Model::toggle_shuffle() {
    auto pm = playlist_manager::get();
    // Toggle between default (0) and shuffle tracks (4)
    pm->playback_order_set_active(pm->playback_order_get_active() == 4 ? 0 : 4);
    m_snap.playback_order = (int)pm->playback_order_get_active();
    fire_change();
}

void Model::cycle_repeat() {
    auto pm = playlist_manager::get();
    // default -> repeat playlist -> repeat track -> default
    t_size order = pm->playback_order_get_active();
    t_size next_order = (order == 0) ? 1 : (order == 1) ? 2 : 0;
    pm->playback_order_set_active(next_order);
    m_snap.playback_order = (int)next_order;
    fire_change();
}

void Model::seek(double seconds) {
    auto pc = playback_control::get();
    if (pc->playback_can_seek()) pc->playback_seek(seconds);
}

void Model::set_volume_slider(float position01) {
    playback_control::get()->set_volume(slider_to_db(position01));
}

void Model::toggle_mute() {
    auto pc = playback_control::get();
    const float db = pc->get_volume();
    if (db <= -100.0f) {
        pc->set_volume(m_premute_db);          // restore the exact previous level
    } else {
        m_premute_db = db;
        pc->set_volume(-100.0f);
    }
}

void Model::volume_step(int direction) {
    auto pc = playback_control::get();
    if (direction > 0) pc->volume_up(); else pc->volume_down();
}

namespace {
class MoodFilter : public file_info_filter {
public:
    MoodFilter(bool set, const char* tag, const char* value) : m_set(set), m_tag(tag), m_value(value) {}
    bool apply_filter(trackRef, t_filestats, file_info& info) override {
        if (m_set) info.meta_set(m_tag.c_str(), m_value.c_str());
        else info.meta_remove_field(m_tag.c_str());
        return true;
    }
private:
    bool m_set;
    pfc::string8 m_tag, m_value;
};
}

void Model::toggle_mood() {
    metadb_handle_ptr track = display_track();
    if (!track.is_valid()) return;

    const bool new_mood = !m_snap.mood;
    const int mode = get_nowbar_mood_tag_mode();
    pfc::string8 value = "1";
    if (mode == 4) {  // MOOD stores a timestamp
        char buf[64];
        std::time_t t = std::time(nullptr);
        std::tm lt{};
        localtime_r(&t, &lt);
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &lt);
        value = buf;
    }

    auto filter = fb2k::service_new<MoodFilter>(new_mood, mood_tag_name(mode), value.c_str());
    metadb_handle_list tracks;
    tracks.add_item(track);
    metadb_io_v2::get()->update_info_async(tracks, filter, core_api::get_main_window(),
                                           metadb_io_v2::op_flag_partial_info_aware, nullptr);
    m_snap.mood = new_mood;
    fire_change();
}

void Model::set_rating(int star) {
    metadb_handle_ptr track = display_track();
    if (!track.is_valid()) return;
    const int new_rating = (star == m_snap.rating) ? 0 : star;

    // Rating is owned by Playback Statistics; drive it through its context menu commands,
    // e.g. "Playback Statistics/Rating/3" or "Playback Statistics/Rating/<not set>".
    pfc::string8 target = "Playback Statistics/Rating/";
    if (new_rating >= 1 && new_rating <= 5) target << (char)('0' + new_rating);
    else target << "<not set>";

    metadb_handle_list tracks;
    tracks.add_item(track);
    contextmenu_manager::ptr cm;
    contextmenu_manager::g_create(cm);
    cm->init_context(tracks, 0);
    contextmenu_node* root = cm->get_root();
    if (!root) return;

    std::function<bool(contextmenu_node*, const pfc::string8&)> walk =
        [&](contextmenu_node* node, const pfc::string8& parent) -> bool {
        if (!node) return false;
        const t_size n = node->get_num_children();
        for (t_size i = 0; i < n; ++i) {
            contextmenu_node* child = node->get_child(i);
            if (!child) continue;
            const char* name = child->get_name();
            if (!name || child->get_type() == contextmenu_item_node::type_separator) continue;
            pfc::string8 full;
            if (!parent.is_empty()) full << parent << "/";
            full << name;
            if (child->get_type() == contextmenu_item_node::type_command) {
                if (stricmp_utf8(full.c_str(), target.c_str()) == 0) { child->execute(); return true; }
            } else if (child->get_type() == contextmenu_item_node::type_group) {
                if (walk(child, full)) return true;
            }
        }
        return false;
    };

    if (walk(root, pfc::string8())) {
        m_snap.rating = new_rating;
        fire_change();
    }
}

} // namespace nowbar::mac
