#pragma once
#include <memory>
#include <string>
#include "patterns/adapter/notification_channel.h"

class FakeSmsApi;
class FakeWhatsAppApi;
class FakeEmailApi;

// Adapter: turns send(contact, message) into FakeSmsApi::sendSms(phoneNumber, text).
class SmsChannel : public NotificationChannel {
public:
    explicit SmsChannel(const std::shared_ptr<FakeSmsApi>& api);
    void send(const std::string& contact, const std::string& message) override;

private:
    std::shared_ptr<FakeSmsApi> api_;
};

// Adapter: turns send(contact, message) into FakeWhatsAppApi::postMessage(chatId, body).
class WhatsAppChannel : public NotificationChannel {
public:
    explicit WhatsAppChannel(const std::shared_ptr<FakeWhatsAppApi>& api);
    void send(const std::string& contact, const std::string& message) override;

private:
    std::shared_ptr<FakeWhatsAppApi> api_;
};

// Adapter: turns send(contact, message) into FakeEmailApi::deliver(toAddress, subject, body).
class EmailChannel : public NotificationChannel {
public:
    explicit EmailChannel(const std::shared_ptr<FakeEmailApi>& api);
    void send(const std::string& contact, const std::string& message) override;

private:
    std::shared_ptr<FakeEmailApi> api_;
};
