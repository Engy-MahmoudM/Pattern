#pragma once
#include <string>
#include <vector>
using namespace std;

// Adaptee: an SMS service.
class FakeSmsApi {
public:
    void sendSms(const string& phoneNumber, const string& text);
    const vector<string>& sent() const { return sent_; }

private:
    vector<string> sent_;
};

// Adaptee: a WhatsApp-style chat service.
class FakeWhatsAppApi {
public:
    void postMessage(const string& chatId, const string& body);
    const vector<string>& sent() const { return sent_; }

private:
    vector<string> sent_;
};

// Adaptee: an e-mail service (needs a subject as well).
class FakeEmailApi {
public:
    void deliver(const string& toAddress, const string& subject, const string& body);
    const vector<string>& sent() const { return sent_; }

private:
    vector<string> sent_;
};
