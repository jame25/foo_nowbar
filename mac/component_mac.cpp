// Component entry points for the macOS build. The Windows equivalent is component.cpp /
// component_client.cpp; on macOS the SDK's foobar2000_component_client library provides
// the client implementation.
#include "../pch.h"
#include "../core/playback_state.h"

DECLARE_COMPONENT_VERSION(
    FOO_NOWBAR_DISPLAY_NAME,
    FOO_NOWBAR_VERSION_STRING,
    FOO_NOWBAR_DESCRIPTION
);

// The ".dll" name is what the SDK validates on every platform.
VALIDATE_COMPONENT_FILENAME("foo_nowbar.dll");

FOOBAR2000_IMPLEMENT_CFG_VAR_DOWNGRADE;

namespace {
    class NowbarInitQuit : public initquit {
    public:
        void on_init() override {
            // Register for playback callbacks before any playback starts.
            nowbar::PlaybackStateManager::get();
        }
        void on_quit() override {
            // Must happen while services are still available.
            nowbar::PlaybackStateManager::shutdown();
        }
    };
    static initquit_factory_t<NowbarInitQuit> g_nowbar_initquit;
}
