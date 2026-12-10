#pragma once
#include <string>
#include <vector>

// Adaptees: three made-up messaging services, each with its OWN method name and arguments,
// like real third-party libraries would have. They never print or use the network;
// they only store what they were asked to send, so tests (and the summary) can count it.

// Adaptee: an SMS service.
class FakeSmsApi {
public:
    void sendSms(const std::string& phoneNumber, const std::string& text);
    const std::vector<std::string>& sent() const { return sent_; }

private:
    std::vector<std::string> sent_;
};

// Adaptee: a WhatsApp-style chat service.
class FakeWhatsAppApi {
public:
    void postMessage(const std::string& chatId, const std::string& body);
    const std::vector<std::string>& sent() const { return sent_; }

private:
    std::vector<std::string> sent_;
};

// Adaptee: an e-mail service (needs a subject as well).
class FakeEmailApi {
public:
    void deliver(const std::string& toAddress, const std::string& subject, const std::string& body);
    const std::vector<std::string>& sent() const { return sent_; }

private:
    std::vector<std::string> sent_;
};
