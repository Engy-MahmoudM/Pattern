#include "patterns/adapter/fake_services.h"

void FakeSmsApi::sendSms(const std::string& phoneNumber, const std::string& text) {
    sent_.push_back("SMS to " + phoneNumber + ": " + text);
}

void FakeWhatsAppApi::postMessage(const std::string& chatId, const std::string& body) {
    sent_.push_back("WhatsApp chat " + chatId + ": " + body);
}

void FakeEmailApi::deliver(const std::string& toAddress, const std::string& subject, const std::string& body) {
    sent_.push_back("Email to " + toAddress + " [" + subject + "]: " + body);
}
