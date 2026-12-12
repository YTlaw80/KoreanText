#pragma once
#include <Geode/loader/Dispatch.hpp>
#include <Geode/ui/Label.hpp>
#include <Geode/ui/TextInput.hpp>
#include <functional>
#include <string>

namespace korean_text {
using Completion = std::function<void(std::string)>;

// V1 is immutable. Publish a new event ID for an incompatible layout.
// UI operations run on the game thread. The provider owns this table.
struct APIv1 {
    bool (*addFonts)(geode::Label*);
    bool (*prepareInput)(geode::TextInput*);
    bool (*hasNativeEditor)();
    bool (*openEditor)(std::string const& title, std::string const& hint,
                       std::string const& initial, Completion onAccept);
    bool (*hasPreedit)();
    std::string (*preedit)();
};

inline constexpr char eventID[] = "ytlaw80.korean_text/api/v1";
// Keep the original v1 handshake available during the ID transition.
inline constexpr char legacyEventID[] = "local.korean_text/api/v1";
using Query = geode::Dispatch<APIv1 const**>;

// Resolve lazily, after mod loading. Never cache a negative result.
inline APIv1 const* get() {
    APIv1 const* api = nullptr;
    Query(eventID).send(&api);
    if (!api) Query(legacyEventID).send(&api);
    return api;
}
}
