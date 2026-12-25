// SPDX-FileCopyrightText: 2026 Contributors to Moltorino
//
// SPDX-License-Identifier: MIT

#include "providers/repetitions/RepeatedMessageDetector.hpp"

#include "messages/Emote.hpp"
#include "messages/MessageElement.hpp"
#include "mocks/BaseApplication.hpp"
#include "Test.hpp"

#include <memory>
#include <optional>
#include <vector>

using namespace chatterino;

namespace {

using Counts = std::vector<std::optional<int>>;

constexpr auto NONE = std::nullopt;

const QString A = "buy cheap followers now";
const QString B = "what song is this?";
const QString C = "gg wp everyone";
const QString D = "hello from Vienna";

EmotePtr makeEmote(const QString &name)
{
    return std::make_shared<const Emote>(Emote{.name = EmoteName{name}});
}

std::unique_ptr<MessageElement> emoteElement(MessageElementFlags flags,
                                             bool isTwitchGif = false)
{
    return std::make_unique<EmoteElement>(
        makeEmote("Kappa"), flags, MessageColor::Text, false, 0.0, isTwitchGif);
}

std::unique_ptr<MessageElement> textElement()
{
    return std::make_unique<TextElement>("hello", MessageElementFlag::Text);
}

template <typename... Elements>
bool isEmoteOnly(Elements &&...elements)
{
    std::vector<std::unique_ptr<MessageElement>> list;
    (list.push_back(std::forward<Elements>(elements)), ...);
    return RepeatedMessageDetector::isEmoteOnly(list);
}

class RepeatedMessageDetectorTest : public ::testing::Test
{
protected:
    RepeatedMessageDetectorTest()
    {
        this->app.settings.enableRepeatedMessageDetector = true;
        this->app.settings.repeatedMessagesRepetitionThreshold = 3;
    }

    std::optional<int> sendWithID(const QString &messageID,
                                  const QString &message,
                                  const QString &userID = "user",
                                  const QString &channelID = "channel")
    {
        return this->detector.check({
            .channelID = channelID,
            .userID = userID,
            .messageID = messageID,
            .message = message,
            .channelCanModerate = true,
        });
    }

    std::optional<int> send(const QString &message,
                            const QString &userID = "user",
                            const QString &channelID = "channel")
    {
        return this->sendWithID(QString::number(this->nextMessageID++), message,
                                userID, channelID);
    }

    Counts sendAll(const std::vector<QString> &messages)
    {
        Counts counts;
        for (const auto &message : messages)
        {
            counts.push_back(this->send(message));
        }
        return counts;
    }

    mock::BaseApplication app;
    RepeatedMessageDetector detector;
    int nextMessageID = 0;
};

}  // namespace

TEST_F(RepeatedMessageDetectorTest, SameMessage)
{
    EXPECT_EQ(this->sendAll({A, A, A, A}), (Counts{NONE, NONE, 3, 4}));
}

TEST_F(RepeatedMessageDetectorTest, TwoAlternatingMessages)
{
    EXPECT_EQ(this->sendAll({A, B, A, B, A, B}),
              (Counts{NONE, NONE, NONE, NONE, 3, 3}));
}

TEST_F(RepeatedMessageDetectorTest, ThreeAlternatingMessages)
{
    EXPECT_EQ(this->sendAll({A, B, C, A, B, C, A, B, C}),
              (Counts{NONE, NONE, NONE, NONE, NONE, NONE, 3, 3, 3}));
}

TEST_F(RepeatedMessageDetectorTest, FourAlternatingMessagesAreNotCounted)
{
    EXPECT_EQ(this->sendAll({A, B, C, D, A, B, C, D, A, B, C, D}),
              Counts(12, NONE));
}

TEST_F(RepeatedMessageDetectorTest, StreakSurvivesTwoOtherMessages)
{
    EXPECT_EQ(this->sendAll({A, A, B, C, A}),
              (Counts{NONE, NONE, NONE, NONE, 3}));
}

TEST_F(RepeatedMessageDetectorTest, StreakEndsAfterThreeOtherMessages)
{
    EXPECT_EQ(this->sendAll({A, A, B, C, D, A}), Counts(6, NONE));
}

TEST_F(RepeatedMessageDetectorTest, SameMessageIDIsCountedOnce)
{
    EXPECT_EQ(this->sendWithID("1", A), NONE);
    EXPECT_EQ(this->sendWithID("2", A), NONE);
    EXPECT_EQ(this->sendWithID("2", A), NONE);
    EXPECT_EQ(this->sendWithID("3", A), 3);
}

TEST_F(RepeatedMessageDetectorTest, UsersAreCountedSeparately)
{
    EXPECT_EQ(this->send(A, "first"), NONE);
    EXPECT_EQ(this->send(A, "first"), NONE);
    EXPECT_EQ(this->send(A, "second"), NONE);
    EXPECT_EQ(this->send(A, "first"), 3);
    EXPECT_EQ(this->send(A, "second"), NONE);
    EXPECT_EQ(this->send(A, "second"), 3);
}

TEST_F(RepeatedMessageDetectorTest, ChannelsAreCountedSeparately)
{
    EXPECT_EQ(this->send(A, "user", "first"), NONE);
    EXPECT_EQ(this->send(A, "user", "first"), NONE);
    EXPECT_EQ(this->send(A, "user", "second"), NONE);
    EXPECT_EQ(this->send(A, "user", "first"), 3);
    EXPECT_EQ(this->send(A, "user", "second"), NONE);
    EXPECT_EQ(this->send(A, "user", "second"), 3);
}

TEST_F(RepeatedMessageDetectorTest, EmoteOnlyMessagesAreInvisible)
{
    const auto sendEmotes = [this](const QString &message) {
        return this->detector.check({
            .channelID = "channel",
            .userID = "user",
            .messageID = QString::number(this->nextMessageID++),
            .message = message,
            .channelCanModerate = true,
            .emoteOnly = true,
        });
    };

    EXPECT_EQ(sendEmotes("Kappa"), NONE);
    EXPECT_EQ(sendEmotes("Kappa"), NONE);
    EXPECT_EQ(sendEmotes("Kappa"), NONE);

    // They don't end the streak of another message either
    EXPECT_EQ(this->sendAll({A, A}), (Counts{NONE, NONE}));
    EXPECT_EQ(sendEmotes("Kappa"), NONE);
    EXPECT_EQ(sendEmotes("Keepo"), NONE);
    EXPECT_EQ(sendEmotes("LUL"), NONE);
    EXPECT_EQ(this->send(A), 3);
}

TEST_F(RepeatedMessageDetectorTest, EmoteOnlyDetection)
{
    using Flag = MessageElementFlag;

    EXPECT_TRUE(isEmoteOnly(emoteElement(Flag::Emote)));
    EXPECT_TRUE(
        isEmoteOnly(emoteElement(Flag::Emote), emoteElement(Flag::Emote)));
    EXPECT_TRUE(isEmoteOnly(std::make_unique<LayeredEmoteElement>(
        std::vector<LayeredEmoteElement::Emote>{
            {makeEmote("Kappa"), Flag::Emote},
            {makeEmote("RainTime"), Flag::Emote},
        },
        Flag::Emote)));

    EXPECT_FALSE(isEmoteOnly());
    EXPECT_FALSE(isEmoteOnly(textElement()));
    EXPECT_FALSE(isEmoteOnly(emoteElement(Flag::Emote), textElement()));
    EXPECT_FALSE(isEmoteOnly(textElement(), emoteElement(Flag::Emote)));
}

TEST_F(RepeatedMessageDetectorTest, EmojisCheersAndGifsAreNotEmoteOnly)
{
    using Flag = MessageElementFlag;

    EXPECT_FALSE(isEmoteOnly(emoteElement(Flag::EmojiAll)));
    EXPECT_FALSE(
        isEmoteOnly(emoteElement(Flag::Emote), emoteElement(Flag::EmojiAll)));
    // A zero-width emote on top of an emoji
    EXPECT_FALSE(isEmoteOnly(std::make_unique<LayeredEmoteElement>(
        std::vector<LayeredEmoteElement::Emote>{
            {makeEmote("smile"), Flag::EmojiAll},
            {makeEmote("RainTime"), Flag::Emote},
        },
        MessageElementFlags(Flag::EmojiAll, Flag::Emote))));
    EXPECT_FALSE(isEmoteOnly(emoteElement(Flag::BitsStatic),
                             emoteElement(Flag::BitsAnimated)));
    EXPECT_FALSE(isEmoteOnly(emoteElement(Flag::Emote, true)));
}
