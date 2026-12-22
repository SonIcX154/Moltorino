// SPDX-FileCopyrightText: 2026 Contributors to Moltorino
//
// SPDX-License-Identifier: MIT

#include "controllers/emotes/EmoteAvailability.hpp"
#include "singletons/Settings.hpp"

#include "Test.hpp"

using namespace chatterino;

namespace {

Emote makeEmote(const QString &name, const QString &id)
{
    Emote emote;
    emote.name = EmoteName{name};
    emote.id = EmoteId{id};
    return emote;
}

}  // namespace

TEST(EmoteClickSend, ModifierMatrix)
{
    using M = EmoteClickSendMode;
    EXPECT_FALSE(emoteClickShouldSend(M::Off, Qt::NoModifier));
    EXPECT_FALSE(emoteClickShouldSend(M::Off, Qt::ShiftModifier));
    EXPECT_TRUE(emoteClickShouldSend(M::LeftClick, Qt::NoModifier));
    EXPECT_TRUE(emoteClickShouldSend(M::LeftClick, Qt::ShiftModifier));
    EXPECT_FALSE(emoteClickShouldSend(M::LeftClick, Qt::ControlModifier));
    EXPECT_FALSE(emoteClickShouldSend(M::ShiftLeftClick, Qt::NoModifier));
    EXPECT_TRUE(emoteClickShouldSend(M::ShiftLeftClick, Qt::ShiftModifier));
    EXPECT_FALSE(emoteClickShouldSend(M::ShiftLeftClick,
                                      Qt::ShiftModifier | Qt::ControlModifier));
}

TEST(EmoteClickSend, SameNameDifferentIdIsRejected)
{
    const auto clicked = makeEmote("Wave", "a");
    const auto other = std::make_shared<const Emote>(makeEmote("Wave", "b"));
    const auto same = std::make_shared<const Emote>(makeEmote("Wave", "a"));
    EXPECT_FALSE(isSameEmote(clicked, other));
    EXPECT_TRUE(isSameEmote(clicked, same));
    EXPECT_FALSE(isSameEmote(clicked, std::nullopt));
}

TEST(EmoteClickSend, MessageRequiresEveryTokenUsable)
{
    const auto base = std::make_shared<const Emote>(makeEmote("Wave", "a"));
    const auto overlay =
        std::make_shared<const Emote>(makeEmote("RainTime", "b"));
    const auto modifier =
        std::make_shared<const Emote>(makeEmote("FLIPX", "m"));

    EmoteMap usable;
    usable[base->name] = base;
    usable[overlay->name] = overlay;
    const auto resolve = [&](const EmoteName &name) -> std::optional<EmotePtr> {
        auto it = usable.find(name);
        if (it == usable.end())
        {
            return std::nullopt;
        }
        return it->second;
    };

    EXPECT_EQ(emoteClickMessage({base, overlay}, resolve), u"Wave RainTime");
    EXPECT_EQ(emoteClickMessage({modifier, base}, resolve), std::nullopt);
    EXPECT_EQ(emoteClickMessage({}, resolve), std::nullopt);
    EXPECT_EQ(emoteClickMessage({nullptr}, resolve), std::nullopt);

    usable[modifier->name] = modifier;
    EXPECT_EQ(emoteClickMessage({modifier, base}, resolve), u"FLIPX Wave");
}
