#include "ui/GlobalShortcut.h"

#include <QSocketNotifier>
#include <X11/keysym.h>
#include <xcb/xcb.h>
#include <cstdlib>
#include <memory>
#include <set>

namespace dscale {
namespace {
template<typename T>
auto owned(T *reply) {
    return std::unique_ptr<T, decltype(&std::free)>(reply, &std::free);
}
}

GlobalShortcut::~GlobalShortcut() { release(); }

void GlobalShortcut::release() {
    if (notifier_) {
        notifier_->setEnabled(false);
        notifier_->deleteLater();
        notifier_ = nullptr;
    }
    if (connection_) xcb_disconnect(connection_); // Also releases any partial grabs.
    connection_ = nullptr;
}

QString GlobalShortcut::setEnabled(bool enabled) {
    if (!enabled) release();
    if (!enabled || connection_) return {};

    connection_ = xcb_connect(nullptr, nullptr);
    const auto fail = [this](const QString &message) {
        release();
        return message;
    };
    if (xcb_connection_has_error(connection_)) return fail(tr("Servidor X11 indisponível."));
    const auto *setup = xcb_get_setup(connection_);
    auto keys = owned(xcb_get_keyboard_mapping_reply(connection_, xcb_get_keyboard_mapping(
        connection_, setup->min_keycode, setup->max_keycode - setup->min_keycode + 1), nullptr));
    auto mods = owned(xcb_get_modifier_mapping_reply(connection_, xcb_get_modifier_mapping(connection_), nullptr));
    if (!keys || !mods) return fail(tr("Não foi possível consultar o teclado X11."));
    const auto *symbols = xcb_get_keyboard_mapping_keysyms(keys.get());
    const auto *modKeys = xcb_get_modifier_mapping_keycodes(mods.get());
    std::set<unsigned> masks{XCB_MOD_MASK_CONTROL | XCB_MOD_MASK_SHIFT};
    int target = 0;
    for (int key = setup->min_keycode; key <= setup->max_keycode; ++key) {
        const auto sym = symbols[(key - setup->min_keycode) * keys->keysyms_per_keycode];
        if (sym == XK_F12) target = key;
        if (sym != XK_Num_Lock && sym != XK_Caps_Lock && sym != XK_Scroll_Lock) continue;
        for (int i = 0; i < 8 * mods->keycodes_per_modifier; ++i) {
            if (modKeys[i] != key) continue;
            const auto variants = masks;
            for (auto mask : variants) masks.insert(mask | (1u << (i / mods->keycodes_per_modifier)));
        }
    }
    if (!target) return fail(tr("F12 não disponível neste teclado."));
    for (auto screens = xcb_setup_roots_iterator(setup); screens.rem; xcb_screen_next(&screens)) {
        for (auto mask : masks) {
            auto error = owned(xcb_request_check(connection_, xcb_grab_key_checked(connection_, false,
                screens.data->root, mask, target, XCB_GRAB_MODE_ASYNC, XCB_GRAB_MODE_ASYNC)));
            if (error) return fail(error->error_code == XCB_ACCESS
                ? tr("Ctrl+Shift+F12 já está em uso. Libere o atalho ou desative-o nas preferências.")
                : tr("Não foi possível registrar o atalho global."));
        }
    }
    notifier_ = new QSocketNotifier(xcb_get_file_descriptor(connection_), QSocketNotifier::Read, this);
    connect(notifier_, &QSocketNotifier::activated, this, [this, target] {
        bool mappingChanged = false;
        while (auto event = owned(xcb_poll_for_event(connection_))) {
            const auto type = event->response_type & 0x7f;
            if (type == XCB_MAPPING_NOTIFY) {
                if (reinterpret_cast<xcb_mapping_notify_event_t *>(event.get())->request != XCB_MAPPING_POINTER)
                    mappingChanged = true;
            }
            if (type == XCB_KEY_PRESS && reinterpret_cast<xcb_key_press_event_t *>(event.get())->detail == target)
                Q_EMIT activated();
        }
        if (xcb_connection_has_error(connection_)) {
            release();
            Q_EMIT registrationFailed(tr("Conexão do atalho com X11 encerrada."));
        } else if (mappingChanged) {
            release();
            const auto error = setEnabled(true);
            if (!error.isEmpty()) Q_EMIT registrationFailed(error);
        }
    });
    return {};
}
} // namespace dscale
