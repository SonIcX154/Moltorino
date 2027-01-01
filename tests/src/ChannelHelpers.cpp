// SPDX-FileCopyrightText: 2027 Contributors to Moltorino
//
// SPDX-License-Identifier: MIT

#include "util/ChannelHelpers.hpp"

#include "mocks/BaseApplication.hpp"
#include "Test.hpp"
#include "util/VectorMessageSink.hpp"

#include <QStringList>

using namespace chatterino;

namespace {

const QString USER = "alice";

class ChannelTimeoutTest : public ::testing::Test
{
protected:
    void setStyle(TimeoutStackStyle style)
    {
        this->app.settings.timeoutStackStyle = static_cast<int>(style);
    }

    /// The line from IRC, which doesn't say who performed the action
    void generic(int second, const QString &user = USER)
    {
        auto message = MessageBuilder(timeoutMessage, user, QString("600"),
                                      false, this->time(second))
                           .release();
        message->channelName = "home";
        this->sink.addOrReplaceTimeout(message, this->time(second));
    }

    /// The line from EventSub, which names the moderator
    void named(int second, const QString &moderator,
               const QString &sourceChannel = {})
    {
        MessageBuilder builder;
        builder->flags.set(MessageFlag::System, MessageFlag::PubSub,
                           MessageFlag::Timeout, MessageFlag::ModerationAction);
        builder->channelName = "home";
        if (!sourceChannel.isEmpty())
        {
            builder->flags.set(MessageFlag::SharedMessage);
            builder->channelName = sourceChannel;
        }
        builder->loginName = moderator;
        builder->timeoutUser = USER;
        builder->serverReceivedTime = this->time(second);
        builder->messageText = moderator + " timed out " + USER;
        builder->searchText = builder->messageText;
        this->sink.addOrReplaceTimeout(builder.release(), this->time(second));
    }

    void untimeout(int second)
    {
        MessageBuilder builder;
        builder->flags.set(MessageFlag::Untimeout);
        builder->timeoutUser = USER;
        builder->serverReceivedTime = this->time(second);
        builder->messageText = "untimeout";
        this->sink.addMessage(builder.release(), MessageContext::Original);
    }

    void chat(int second, const QString &user = USER)
    {
        MessageBuilder builder;
        builder->loginName = user;
        builder->serverReceivedTime = this->time(second);
        builder->messageText = user + ": hi";
        this->sink.addMessage(builder.release(), MessageContext::Original);
    }

    QStringList lines() const
    {
        QStringList lines;
        for (const auto &message : this->sink.messages())
        {
            lines.append(message->flags.hasAny(MessageFlag::Timeout) &&
                                 !message->flags.has(MessageFlag::PubSub)
                             ? QString("generic")
                             : message->messageText);
        }
        return lines;
    }

    QDateTime time(int second) const
    {
        return this->start.addSecs(second);
    }

    mock::BaseApplication app;
    QDateTime start = QDateTime::fromSecsSinceEpoch(1'700'000'000);
    VectorMessageSink sink{{}};
};

const QString BY_MOD = "mod timed out alice";
const QString BY_OTHER = "other timed out alice";
const QString CHAT = "alice: hi";

}  // namespace

TEST_F(ChannelTimeoutTest, NamedLineWinsInAnyOrder)
{
    this->generic(0);
    this->named(0, "mod");
    EXPECT_EQ(this->lines(), QStringList{BY_MOD});

    this->generic(1);
    EXPECT_EQ(this->lines(), QStringList{BY_MOD});
}

TEST_F(ChannelTimeoutTest, NamedLineWinsAcrossUserMessage)
{
    for (auto style : {TimeoutStackStyle::StackHard,
                       TimeoutStackStyle::DontStackBeyondUserMessage,
                       TimeoutStackStyle::DontStack})
    {
        SCOPED_TRACE(static_cast<int>(style));
        this->setStyle(style);

        this->sink = VectorMessageSink{{}};
        this->named(0, "mod");
        this->chat(0);
        this->generic(1);
        EXPECT_EQ(this->lines(), (QStringList{BY_MOD, CHAT}));

        this->sink = VectorMessageSink{{}};
        this->generic(0);
        this->chat(0);
        this->named(1, "mod");
        EXPECT_EQ(this->lines(), (QStringList{BY_MOD, CHAT}));
    }
}

TEST_F(ChannelTimeoutTest, NamedLineWinsInSharedChat)
{
    this->generic(0);
    this->named(0, "mod", "partner");
    EXPECT_EQ(this->lines(), QStringList{BY_MOD});

    this->generic(1);
    EXPECT_EQ(this->lines(), QStringList{BY_MOD});
}

TEST_F(ChannelTimeoutTest, NamedLineWinsInBusyChat)
{
    this->generic(0);
    for (int i = 0; i < 40; i++)
    {
        this->chat(0, "bob");
    }
    this->named(1, "mod");
    EXPECT_EQ(this->lines().count("generic"), 0);
    EXPECT_EQ(this->lines().count(BY_MOD), 1);

    for (int i = 0; i < 40; i++)
    {
        this->chat(1, "bob");
    }
    this->generic(2);
    EXPECT_EQ(this->lines().count("generic"), 0);
    EXPECT_EQ(this->lines().size(), 81);
}

TEST_F(ChannelTimeoutTest, KeepsNamedLinesOfBothSharedChannels)
{
    this->generic(0);
    this->named(0, "mod");
    this->named(0, "other", "partner");
    this->generic(0);
    EXPECT_EQ(this->lines(), (QStringList{BY_MOD, BY_OTHER}));
}

TEST_F(ChannelTimeoutTest, KeepsUnrelatedGenericLines)
{
    this->named(0, "mod");
    this->generic(1, "bob");
    this->generic(6);
    EXPECT_EQ(this->lines(), (QStringList{BY_MOD, "generic", "generic"}));
}

TEST_F(ChannelTimeoutTest, KeepsGenericLineAfterUntimeout)
{
    this->named(0, "mod");
    this->untimeout(1);
    this->generic(2);
    EXPECT_EQ(this->lines(), (QStringList{BY_MOD, "untimeout", "generic"}));
}

TEST_F(ChannelTimeoutTest, SameKindStillDoesNotStackAcrossUserMessage)
{
    this->generic(0);
    this->chat(0);
    this->generic(1);
    EXPECT_EQ(this->lines(), (QStringList{"generic", CHAT, "generic"}));

    this->sink = VectorMessageSink{{}};
    this->named(0, "mod");
    this->chat(0);
    this->named(1, "mod");
    EXPECT_EQ(this->lines(), (QStringList{BY_MOD, CHAT, BY_MOD}));
}
