#include "patterns/adapter/channels.h"
#include "patterns/adapter/fake_services.h"

// Each adapter only translates the call; it adds no rules of its own.

SmsChannel::SmsChannel(const std::shared_ptr<FakeSmsApi>& api) : api_(api) {}

void SmsChannel::send(const std::string& contact, const std::string& message) {
    api_->sendSms(contact, message);
}

WhatsAppChannel::WhatsAppChannel(const std::shared_ptr<FakeWhatsAppApi>& api) : api_(api) {}

void WhatsAppChannel::send(const std::string& contact, const std::string& message) {
    api_->postMessage(contact, message);
}

EmailChannel::EmailChannel(const std::shared_ptr<FakeEmailApi>& api) : api_(api) {}

void EmailChannel::send(const std::string& contact, const std::string& message) {
    // E-mail needs a subject, which the other services do not; the adapter supplies it.
    api_->deliver(contact, "SecondServing alert", message);
}
