#include <memory>
#include <string>
#include <vector>
#include "test_helper.hpp"
#include "models/food_post.hpp"
#include "models/users.hpp"
#include "patterns/adapter/channels.hpp"
#include "patterns/adapter/fake_services.hpp"
#include "patterns/facade/surplus_service.hpp"
#include "patterns/observer/post_board.hpp"
#include "protocol/command_router.hpp"
using namespace std;

static shared_ptr<FoodPost> soup(const shared_ptr<Donor>& donor) {
    PostData data;
    data.title = "soup";
    data.quantity = 5;
    data.minutesUntilExpiry = 120;
    data.area = "Maadi";
    return make_shared<CookedMeal>(1, donor, data, 0);
}

int main() {
    shared_ptr<FakeSmsApi> sms = make_shared<FakeSmsApi>();
    shared_ptr<FakeWhatsAppApi> whatsApp = make_shared<FakeWhatsAppApi>();
    shared_ptr<FakeEmailApi> email = make_shared<FakeEmailApi>();

    EmailChannel emailChannel(email);
    emailChannel.send("sara", "hello");
    check(email->sent().size() == 1 && email->sent()[0] == "Email to sara [Savr alert]: hello",
          "EmailChannel adds the subject the e-mail service needs");

    shared_ptr<Donor> donor = make_shared<Donor>(1, "Mona", "Cairo Kitchen", "Maadi", 2, 3, true);
    vector<string> anything;
    shared_ptr<Receiver> sara = make_shared<Receiver>(2, "Sara", ReceiverType::INDIVIDUAL, "Maadi", 2, 4,
                                                                anything, anything);
    PostBoard board;
    board.subscribe(sara);
    shared_ptr<FoodPost> post = soup(donor);

    board.publishEvent(EventType::PostLive, *post);
    check(sara->inbox().size() == 1 && sms->sent().empty(), "without a channel the alert goes to the inbox only");

    sara->setChannel(make_shared<SmsChannel>(sms));
    board.publishEvent(EventType::PostLive, *post);
    check(sms->sent().size() == 1 && sms->sent()[0].find("SMS to Sara: [PostLive] Post #1") == 0,
          "SmsChannel calls sendSms with the receiver as contact");
    check(sara->inbox().size() == 2, "the inbox still gets every message");

    sara->setChannel(make_shared<WhatsAppChannel>(whatsApp));
    board.publishEvent(EventType::ClaimCancelled, *post);
    check(whatsApp->sent().size() == 1 && sms->sent().size() == 1, "after switching, alerts go to WhatsApp only");

    SurplusService service;
    CommandRouter router(service);
    router.handleLine("REGISTER_DONOR|Cairo Bakery|Cairo Bakery Ltd|Maadi|2|3|1");
    router.handleLine("REGISTER_RECEIVER|Food Bank|CHARITY|Maadi|3|3||");
    check(router.handleLine("SET_CHANNEL|2|EMAIL")[0] == "OK", "SET_CHANNEL");
    router.handleLine("POST_FOOD|1|bakery|bread|10|loaves|600|gluten|0");
    vector<string> summary = router.handleLine("GET_SUMMARY");
    bool emailCounted = false;
    for (const string& line : summary) {
        if (line == "STAT|sentByEmail|1") {
            emailCounted = true;
        }
    }
    check(emailCounted, "the summary counts the e-mail sent for PostLive");
    check(router.handleLine("SET_CHANNEL|2|PIGEON")[0] == "ERROR|Unknown channel: PIGEON", "unknown channel");
    check(router.handleLine("SET_CHANNEL|1|SMS")[0] == "ERROR|No receiver with id 1", "donors have no channel");
    return testResult();
}
