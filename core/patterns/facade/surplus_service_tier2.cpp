// Tier 2 part of the Facade (SurplusService): Decorator, Command and Adapter entry points.
// Kept in its own file so the Tier 1 Facade code stays short and easy to read on its own.
#include "patterns/facade/surplus_service.h"
#include "common/errors.h"
#include "models/food_post.h"
#include "patterns/adapter/channels.h"
#include "patterns/adapter/fake_services.h"
#include "patterns/command/command_history.h"
#include "patterns/decorator/pickup_options.h"

// Decorator: each option wraps the current pickup service, so options stack in any order.
void SurplusService::addOption(int postId, const std::string& optionName) {
    std::shared_ptr<FoodPost> post = findPost(postId);
    if (!post->isOpen()) {
        throw InvalidActionError("Cannot add option: post is " + post->stateName());
    }
    std::shared_ptr<PickupService> current = post->pickupService();
    if (optionName == "DELIVERY") {
        post->setPickupService(std::make_shared<DeliveryOption>(current));
    } else if (optionName == "REFRIGERATED") {
        post->setPickupService(std::make_shared<RefrigeratedOption>(current));
    } else {
        throw ValidationError("Unknown option: " + optionName);
    }
    post->addHistory("Pickup: " + post->pickupService()->describe() + " (" +
                     std::to_string(post->pickupService()->effortPoints()) + " effort points)");
}

// Adapter: the receiver only ever sees NotificationChannel; the adapter picks the service.
void SurplusService::setChannel(int receiverId, const std::string& channelName) {
    std::shared_ptr<Receiver> receiver = findReceiver(receiverId);
    if (channelName == "SMS") {
        receiver->setChannel(std::make_shared<SmsChannel>(smsApi_));
    } else if (channelName == "WHATSAPP") {
        receiver->setChannel(std::make_shared<WhatsAppChannel>(whatsAppApi_));
    } else if (channelName == "EMAIL") {
        receiver->setChannel(std::make_shared<EmailChannel>(emailApi_));
    } else {
        throw ValidationError("Unknown channel: " + channelName);
    }
}

// Command: undoes the newest resolve or cancel (CommandHistory is the Invoker).
void SurplusService::undo() {
    history_->undoLast();
}

// Summary lines that show the Adapter at work: how many alerts each fake service got.
void SurplusService::addChannelStats(std::vector<SummaryStat>& stats) const {
    stats.push_back(SummaryStat{"sentBySms", static_cast<int>(smsApi_->sent().size())});
    stats.push_back(SummaryStat{"sentByWhatsApp", static_cast<int>(whatsAppApi_->sent().size())});
    stats.push_back(SummaryStat{"sentByEmail", static_cast<int>(emailApi_->sent().size())});
}
