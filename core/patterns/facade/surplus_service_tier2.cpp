#include "patterns/facade/surplus_service.hpp"
#include "common/errors.hpp"
#include "models/food_post.hpp"
#include "patterns/adapter/channels.hpp"
#include "patterns/adapter/fake_services.hpp"
#include "patterns/command/command_history.hpp"
#include "patterns/decorator/pickup_options.hpp"
using namespace std;

void SurplusService::addOption(int postId, const string& optionName) {
    shared_ptr<FoodPost> post = findPost(postId);
    if (!post->isOpen()) {
        throw InvalidActionError("Cannot add option: post is " + post->stateName());
    }
    shared_ptr<PickupService> current = post->pickupService();
    if (optionName == "DELIVERY") {
        post->setPickupService(make_shared<DeliveryOption>(current));
    } else if (optionName == "REFRIGERATED") {
        post->setPickupService(make_shared<RefrigeratedOption>(current));
    } else {
        throw ValidationError("Unknown option: " + optionName);
    }
    post->addHistory("Pickup: " + post->pickupService()->describe() + " (" +
                     to_string(post->pickupService()->effortPoints()) + " effort points)");
}

void SurplusService::setChannel(int receiverId, const string& channelName) {
    shared_ptr<Receiver> receiver = findReceiver(receiverId);
    if (channelName == "SMS") {
        receiver->setChannel(make_shared<SmsChannel>(smsApi_));
    } else if (channelName == "WHATSAPP") {
        receiver->setChannel(make_shared<WhatsAppChannel>(whatsAppApi_));
    } else if (channelName == "EMAIL") {
        receiver->setChannel(make_shared<EmailChannel>(emailApi_));
    } else {
        throw ValidationError("Unknown channel: " + channelName);
    }
}

void SurplusService::undo() {
    history_->undoLast();
}

void SurplusService::addChannelStats(vector<SummaryStat>& stats) const {
    stats.push_back(SummaryStat{"sentBySms", static_cast<int>(smsApi_->sent().size())});
    stats.push_back(SummaryStat{"sentByWhatsApp", static_cast<int>(whatsAppApi_->sent().size())});
    stats.push_back(SummaryStat{"sentByEmail", static_cast<int>(emailApi_->sent().size())});
}
