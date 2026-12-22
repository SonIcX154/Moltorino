// SPDX-FileCopyrightText: 2026 Contributors to Moltorino
//
// SPDX-License-Identifier: MIT

#pragma once

#include "messages/Emote.hpp"

#include <QList>

#include <memory>
#include <optional>

namespace chatterino {

class Channel;
using ChannelPtr = std::shared_ptr<Channel>;

/// The 7TV personal emote sets of the current account on the channel's platform.
QList<std::shared_ptr<const EmoteMap>> personalEmoteSets(
    const ChannelPtr &channel);

/// Resolves `name` the way it would render if the current user typed it in
/// `channel`, respecting provider settings.
std::optional<EmotePtr> findUsableEmote(const ChannelPtr &channel,
                                        const EmoteName &name);

bool isSameEmote(const Emote &clicked, const std::optional<EmotePtr> &resolved);

}  // namespace chatterino
