// SPDX-FileCopyrightText: 2026 Contributors to Moltorino
//
// SPDX-License-Identifier: MIT

#pragma once

#include "messages/Emote.hpp"

#include <QList>
#include <Qt>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace chatterino {

class Channel;
using ChannelPtr = std::shared_ptr<Channel>;
enum class EmoteClickSendMode : std::uint8_t;

/// The 7TV personal emote sets of the current account on the channel's platform.
QList<std::shared_ptr<const EmoteMap>> personalEmoteSets(
    const ChannelPtr &channel);

/// Resolves `name` the way it would render if the current user typed it in
/// `channel`, respecting provider settings.
std::optional<EmotePtr> findUsableEmote(const ChannelPtr &channel,
                                        const EmoteName &name);

bool isSameEmote(const Emote &clicked, const std::optional<EmotePtr> &resolved);

/// Whether a left click with `modifiers` should send the clicked emote.
/// Ctrl, Alt and Meta always opt out so they stay free for other actions.
bool emoteClickShouldSend(EmoteClickSendMode mode,
                          Qt::KeyboardModifiers modifiers);

/// The message to send for clicked emote tokens (layers and modifiers in copy
/// order), or nothing if any token doesn't resolve to the same emote.
std::optional<QString> emoteClickMessage(
    const std::vector<EmotePtr> &tokens,
    const std::function<std::optional<EmotePtr>(const EmoteName &)> &resolve);

}  // namespace chatterino
