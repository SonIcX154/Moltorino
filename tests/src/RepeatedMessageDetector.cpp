// SPDX-FileCopyrightText: 2026 Contributors to Moltorino
//
// SPDX-License-Identifier: MIT

#include "providers/repetitions/RepeatedMessageDetector.hpp"

#include "mocks/BaseApplication.hpp"
#include "Test.hpp"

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
