// SPDX-FileCopyrightText: 2027 Contributors to Moltorino
//
// SPDX-License-Identifier: MIT

#include "controllers/accounts/AccountController.hpp"
#include "controllers/automod/AutoModReviewController.hpp"
#include "messages/layouts/MessageLayout.hpp"
#include "messages/layouts/MessageLayoutContext.hpp"
#include "messages/layouts/MessageLayoutElement.hpp"
#include "messages/Message.hpp"
#include "messages/MessageElement.hpp"
#include "mocks/BaseApplication.hpp"
#include "providers/links/LinkResolver.hpp"
#include "providers/twitch/eventsub/MessageBuilder.hpp"
#include "singletons/WindowManager.hpp"
#include "Test.hpp"

#include <QStringList>

#include <memory>
#include <string>
#include <vector>

using namespace chatterino;
using namespace chatterino::eventsub;

namespace {

class NoLinkResolver : public ILinkResolver
{
public:
    void resolve(LinkInfo * /*info*/) override
    {
    }
};

class MockApplication : public mock::BaseApplication
{
public:
    MockApplication()
        : windowManager(this->args, this->paths_, this->settings, this->theme,
                        this->fonts)
    {
    }

    WindowManager *getWindows() override
    {
        return &this->windowManager;
    }

    AccountController *getAccounts() override
    {
        return &this->accounts;
    }

    ILinkResolver *getLinkResolver() override
    {
        return &this->linkResolver;
    }

    AccountController accounts;
    WindowManager windowManager;
    NoLinkResolver linkResolver;
};

class AutoModLinksTest : public ::testing::Test
{
protected:
    static automod::HoldData hold(const QString &text,
                                  const std::string &reason = "blocked_link")
    {
        lib::payload::automod_message_hold::v2::Event event;
        event.broadcasterUserLogin = lib::String("home");
        event.userLogin = lib::String("alice");
        event.userName = lib::String("alice");
        event.messageID = lib::String("id");
        event.message.text = lib::String(text.toStdString());
        event.reason = reason;
        return makeAutoModReviewHoldData("notification",
                                         QDateTime::currentDateTime(), event);
    }

    static QStringList highlighted(const automod::HoldData &data)
    {
        QStringList parts;
        for (const auto &match : data.twitchMatches)
        {
            parts.append(data.messageText.mid(match.start, match.length));
        }
        return parts;
    }

    MockApplication app;
};

}  // namespace

TEST_F(AutoModLinksTest, FindsLinks)
{
    EXPECT_EQ(highlighted(hold("look https://example.com/a?b=c now")),
              QStringList{"https://example.com/a?b=c"});
    EXPECT_EQ(highlighted(hold(u"\U0001F600 (example.com) twitch.tv/x"_qs)),
              (QStringList{"example.com", "twitch.tv/x"}));
    EXPECT_EQ(highlighted(hold("example.com example.com")),
              (QStringList{"example.com", "example.com"}));
}

TEST_F(AutoModLinksTest, IgnoresEverythingElse)
{
    EXPECT_EQ(highlighted(hold("no link here")), QStringList{});
    EXPECT_EQ(highlighted(hold("look example.com", "something_new")),
              QStringList{});
}

TEST_F(AutoModLinksTest, HighlightedLinkKeepsItsPreview)
{
    this->app.settings.highlightMatchedFragments = true;

    auto data = hold("look https://example.com now");
    automod::ReviewItem item;
    item.userLogin = data.userLogin;
    item.userName = data.userName;
    item.messageText = data.messageText;
    item.highlightMatches =
        std::make_shared<std::vector<HighlightMatch>>(data.twitchMatches);
    auto message = makeAutoModReviewMessage(
        nullptr, item, AutoModReviewPresentation::ReviewQueue);

    MessageLayout layout(message);
    MessageColors colors;
    layout.layout(
        {
            .messageColors = colors,
            .flags = MessageElementFlag::Text,
            .width = 1000,
            .scale = 1,
            .imageScale = 1,
            .selectedChannel = nullptr,
            .message = *message,
        },
        false);

    int highlightedLinks = 0;
    for (int y = 1; y < layout.getHeight(); y += 4)
    {
        for (int x = 1; x < 1000; x += 4)
        {
            const QPointF point(x, y);
            const auto *element = dynamic_cast<const TextLayoutElement *>(
                layout.getElementAt(point));
            if (element == nullptr || element->fragmentHighlights().empty())
            {
                continue;
            }
            EXPECT_NE(dynamic_cast<LinkElement *>(&element->getCreator()),
                      nullptr);
            // A tooltip on the highlight would be shown instead of the preview
            EXPECT_EQ(element->getFragmentTooltip(point), QString{});
            highlightedLinks++;
        }
    }
    EXPECT_GT(highlightedLinks, 0);
}
