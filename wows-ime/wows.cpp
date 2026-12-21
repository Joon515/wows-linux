#include <fcitx/addonfactory.h>
#include <fcitx/addonmanager.h>
#include <fcitx/inputcontext.h>
#include <fcitx/instance.h>
#include <xcb/xcb.h>
#include <spawn.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstring>
#include <string_view>

using namespace fcitx;

namespace {
// Wine identifies every game as wine64-preloader. Check the actual input
// window as well, before passing any text to the clipboard worker.
bool warshipsFocused(xcb_connection_t *conn) {
    auto *focus = xcb_get_input_focus_reply(conn, xcb_get_input_focus(conn), nullptr);
    if (!focus) return false;
    const auto window = focus->focus;
    free(focus);
    if (window <= XCB_INPUT_FOCUS_POINTER_ROOT) return false;
    auto cookie = xcb_get_property(conn, false, window, XCB_ATOM_WM_CLASS, XCB_ATOM_STRING, 0, 32);
    auto *reply = xcb_get_property_reply(conn, cookie, nullptr);
    if (!reply) return false;
    constexpr char name[] = "steam_app_552990\0steam_app_552990";
    bool match = xcb_get_property_value_length(reply) == sizeof(name) &&
                 !memcmp(xcb_get_property_value(reply), name, sizeof(name));
    free(reply);
    return match;
}

class Warships : public AddonInstance {
    std::unique_ptr<HandlerTableEntry<EventHandler>> watcher;
    xcb_connection_t *conn = nullptr;
    int worker = -1;

    // One ordered queue; no chat text in command lines, files or logs.
    bool startWorker() {
        int pair[2];
        if (socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0, pair)) return false;
        posix_spawn_file_actions_t actions;
        posix_spawn_file_actions_init(&actions);
        posix_spawn_file_actions_adddup2(&actions, pair[1], STDIN_FILENO);
        char path[] = "@worker@";
        char *args[] = {path, nullptr};
        pid_t pid;
        int error = posix_spawn(&pid, path, &actions, nullptr, args, environ);
        posix_spawn_file_actions_destroy(&actions);
        close(pair[1]);
        if (error) {
            close(pair[0]);
            return false;
        }
        worker = pair[0];
        return true;
    }

public:
    explicit Warships(Instance *instance) {
        watcher = instance->watchEvent(EventType::InputContextCommitString, EventWatcherPhase::Default,
            [this](Event &event) {
                auto &commit = static_cast<CommitStringEvent &>(event);
                auto *ic = commit.inputContext();
                if (!ic->hasFocus() || ic->program() != "wine64-preloader" ||
                    std::string_view(ic->frontend()) != "xim" ||
                    ic->capabilityFlags().testAny(CapabilityFlag::PasswordOrSensitive)) return;
                const auto &text = commit.text();
                if (text.empty() || text.size() > 4096 || text.find_first_of("\r\n") != std::string::npos) return;
                if (!conn) conn = xcb_connect(nullptr, nullptr);
                if (!warshipsFocused(conn)) return;
                if (worker < 0 && !startWorker()) return;
                if (send(worker, text.data(), text.size(), MSG_NOSIGNAL | MSG_DONTWAIT) < 0) {
                    close(worker);
                    worker = -1;
                    return;
                }
                event.accept();
            });
    }
    ~Warships() override {
        if (worker >= 0) close(worker);
        if (conn) xcb_disconnect(conn);
    }
};

class Factory : public AddonFactory {
public:
    AddonInstance *create(AddonManager *manager) override { return new Warships(manager->instance()); }
};
} // namespace
FCITX_ADDON_FACTORY_V2(wows, Factory)
