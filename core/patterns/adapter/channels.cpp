#include "patterns/adapter/channels.hpp"
#include "patterns/adapter/fake_services.hpp"
using namespace std;

SmsChannel::SmsChannel(const shared_ptr<FakeSmsApi>& api) : api_(api) {}

void SmsChannel::send(const string& contact, const string& message) {
    api_->sendSms(contact, message);
}

WhatsAppChannel::WhatsAppChannel(const shared_ptr<FakeWhatsAppApi>& api) : api_(api) {}

void WhatsAppChannel::send(const string& contact, const string& message) {
    api_->postMessage(contact, message);
}

EmailChannel::EmailChannel(const shared_ptr<FakeEmailApi>& api) : api_(api) {}

void EmailChannel::send(const string& contact, const string& message) {
    api_->deliver(contact, "Savr alert", message);
}
