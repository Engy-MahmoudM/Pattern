#include "patterns/adapter/fake_services.hpp"
using namespace std;

void FakeSmsApi::sendSms(const string& phoneNumber, const string& text) {
    sent_.push_back("SMS to " + phoneNumber + ": " + text);
}

void FakeWhatsAppApi::postMessage(const string& chatId, const string& body) {
    sent_.push_back("WhatsApp chat " + chatId + ": " + body);
}

void FakeEmailApi::deliver(const string& toAddress, const string& subject, const string& body) {
    sent_.push_back("Email to " + toAddress + " [" + subject + "]: " + body);
}
