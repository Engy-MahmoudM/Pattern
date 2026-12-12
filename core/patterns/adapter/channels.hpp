#pragma once
#include <memory>
#include <string>
#include "patterns/adapter/notification_channel.hpp"
using namespace std;

class FakeSmsApi;
class FakeWhatsAppApi;
class FakeEmailApi;

// Adapter: turns send(contact, message) into FakeSmsApi::sendSms(phoneNumber, text).
class SmsChannel : public NotificationChannel {
public:
    explicit SmsChannel(const shared_ptr<FakeSmsApi>& api);
    void send(const string& contact, const string& message) override;

private:
    shared_ptr<FakeSmsApi> api_;
};

// Adapter: turns send(contact, message) into FakeWhatsAppApi::postMessage(chatId, body).
class WhatsAppChannel : public NotificationChannel {
public:
    explicit WhatsAppChannel(const shared_ptr<FakeWhatsAppApi>& api);
    void send(const string& contact, const string& message) override;

private:
    shared_ptr<FakeWhatsAppApi> api_;
};

// Adapter: turns send(contact, message) into FakeEmailApi::deliver(toAddress, subject, body).
class EmailChannel : public NotificationChannel {
public:
    explicit EmailChannel(const shared_ptr<FakeEmailApi>& api);
    void send(const string& contact, const string& message) override;

private:
    shared_ptr<FakeEmailApi> api_;
};
