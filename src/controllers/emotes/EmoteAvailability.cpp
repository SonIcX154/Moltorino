// SPDX-FileCopyrightText: 2026 Contributors to Moltorino
//
// SPDX-License-Identifier: MIT

#include "controllers/emotes/EmoteAvailability.hpp"

#include "Application.hpp"
#include "common/Channel.hpp"
#include "controllers/accounts/AccountController.hpp"
#include "providers/bttv/BttvEmotes.hpp"
#include "providers/ffz/FfzEmotes.hpp"
#include "providers/kick/KickAccount.hpp"
#include "providers/kick/KickChannel.hpp"
#include "providers/kick/KickChatServer.hpp"
#include "providers/seventv/SeventvEmotes.hpp"
#include "providers/seventv/SeventvPersonalEmotes.hpp"
#include "providers/tiktok/TikTokEmotes.hpp"
#include "providers/twitch/TwitchAccount.hpp"
#include "providers/twitch/TwitchChannel.hpp"
#include "providers/youtube/YouTubeChannel.hpp"
#include "singletons/Settings.hpp"

namespace {

using namespace chatterino;

std::optional<EmotePtr> findEmoteByName(const EmoteName &name,
                                        const EmoteMap &emoteMap)
{
    auto it = emoteMap.find(name);
    return it == emoteMap.cend() ? std::nullopt
                                 : std::optional<EmotePtr>(it->second);
}

}  // namespace

namespace chatterino {

QList<std::shared_ptr<const EmoteMap>> personalEmoteSets(
    const ChannelPtr &channel)
{
    if (!channel || !getSettings()->enableSevenTVPersonalEmotes)
    {
        return {};
    }
    auto *app = getApp();
    auto *personal = app->getSeventvPersonalEmotes();
    if (personal && channel->isTwitchChannel())
    {
        return personal->getEmoteSetsForTwitchUser(
            app->getAccounts()->twitch.getCurrent()->getUserId());
    }
    if (personal && channel->isKickChannel())
    {
        return personal->getEmoteSetsForKickUser(
            app->getAccounts()->kick.current()->userID());
    }
    return {};
}

std::optional<EmotePtr> findUsableEmote(const ChannelPtr &channel,
                                        const EmoteName &name)
{
    auto *twitchChannel = dynamic_cast<TwitchChannel *>(channel.get());
    auto *kickChannel = dynamic_cast<KickChannel *>(channel.get());
    auto *youtubeChannel = dynamic_cast<YouTubeChannel *>(channel.get());

    if (channel && channel->isTikTokChannel())
    {
        return findEmoteByName(name, *tikTokBuiltinEmotes());
    }
    if (youtubeChannel)
    {
        return findEmoteByName(name, *youtubeChannel->youtubeEmotes());
    }

    // Personal emotes take precedence, matching how messages are rendered.
    for (const auto &map : personalEmoteSets(channel))
    {
        if (auto emote = findEmoteByName(name, *map))
        {
            return emote;
        }
    }

    if (twitchChannel)
    {
        if (auto emote =
                findEmoteByName(name, *twitchChannel->localTwitchEmotes()))
        {
            return emote;
        }
    }
    if (channel && channel->isTwitchChannel())
    {
        if (auto emote =
                getApp()->getAccounts()->twitch.getCurrent()->twitchEmote(name))
        {
            return emote;
        }
    }

    const auto &settings = Settings::instance();
    if (twitchChannel)
    {
        if (auto emote = settings.enableFFZChannelEmotes
                             ? twitchChannel->ffzEmote(name)
                             : std::nullopt)
        {
            return emote;
        }

        if (auto emote = settings.enableBTTVChannelEmotes
                             ? twitchChannel->bttvEmote(name)
                             : std::nullopt)
        {
            return emote;
        }

        if (auto emote = settings.enableSevenTVChannelEmotes
                             ? twitchChannel->seventvEmote(name)
                             : std::nullopt)
        {
            return emote;
        }
    }

    if (kickChannel)
    {
        if (auto emote = settings.enableSevenTVChannelEmotes
                             ? kickChannel->seventvEmote(name)
                             : nullptr)
        {
            return emote;
        }
        if (auto emote = findEmoteByName(
                name, *getApp()->getKickChatServer()->globalEmotes()))
        {
            return emote;
        }
    }
    if (auto emote = settings.enableFFZGlobalEmotes
                         ? getApp()->getFfzEmotes()->emote(name)
                         : std::nullopt)
    {
        return emote;
    }

    if (auto emote = settings.enableBTTVGlobalEmotes
                         ? getApp()->getBttvEmotes()->emote(name)
                         : std::nullopt)
    {
        return emote;
    }

    return settings.enableSevenTVGlobalEmotes
               ? getApp()->getSeventvEmotes()->globalEmote(name)
               : std::nullopt;
}

bool isSameEmote(const Emote &clicked, const std::optional<EmotePtr> &resolved)
{
    return resolved && *resolved && (*resolved)->id == clicked.id;
}

bool emoteClickShouldSend(EmoteClickSendMode mode,
                          Qt::KeyboardModifiers modifiers)
{
    if (modifiers & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))
    {
        return false;
    }
    switch (mode)
    {
        case EmoteClickSendMode::LeftClick:
            return true;
        case EmoteClickSendMode::ShiftLeftClick:
            return modifiers.testFlag(Qt::ShiftModifier);
        case EmoteClickSendMode::Off:
            return false;
    }
    return false;
}

std::optional<QString> emoteClickMessage(
    const std::vector<EmotePtr> &tokens,
    const std::function<std::optional<EmotePtr>(const EmoteName &)> &resolve)
{
    if (tokens.empty())
    {
        return std::nullopt;
    }
    QStringList names;
    for (const auto &token : tokens)
    {
        if (!token || !isSameEmote(*token, resolve(token->name)))
        {
            return std::nullopt;
        }
        names.append(token->name.string);
    }
    return names.join(u' ');
}

}  // namespace chatterino
