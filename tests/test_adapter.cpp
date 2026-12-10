// Step 16c test (Tier 2, Adapter): each adapter turns send(contact, message) into its own
// service's call, and switching a receiver's channel needs no change in Receiver or PostBoard.
#include <memory>
#include <string>
#include <vector>
#include "test_helper.h"
#include "models/food_post.h"
#include "models/users.h"
#include "patterns/adapter/channels.h"
#include "patterns/adapter/fake_services.h"
#include "patterns/facade/surplus_service.h"
#include "patterns/observer/post_board.h"
#include "protocol/command_router.h"

static std::shared_ptr<FoodPost> soup(const std::shared_ptr<Donor>& donor) {
    PostData data;
    data.title = "soup";
    data.quantity = 5;
    data.minutesUntilExpiry = 120;
    data.area = "Maadi";
    return std::make_shared<CookedMeal>(1, donor, data, 0);
}

int main() {
    std::shared_ptr<FakeSmsApi> sms = std::make_shared<FakeSmsApi>();
    std::shared_ptr<FakeWhatsAppApi> whatsApp = std::make_shared<FakeWhatsAppApi>();
    std::shared_ptr<FakeEmailApi> email = std::make_shared<FakeEmailApi>();

    EmailChannel emailChannel(email);
    emailChannel.send("sara", "hello");
    check(email->sent().size() == 1 && email->sent()[0] == "Email to sara [SecondServing alert]: hello",
          "EmailChannel adds the subject the e-mail service needs");

    std::shared_ptr<Donor> donor = std::make_shared<Donor>(1, "Mona", "Cairo Kitchen", "Maadi", 2, 3, true);
    std::vector<std::string> anything;
    std::shared_ptr<Receiver> sara = std::make_shared<Receiver>(2, "Sara", ReceiverType::INDIVIDUAL, "Maadi", 2, 4,
                                                                anything, anything);
    PostBoard board;
    board.subscribe(sara);
    std::shared_ptr<FoodPost> post = soup(donor);

    board.publishEvent(EventType::PostLive, *post);
    check(sara->inbox().size() == 1 && sms->sent().empty(), "without a channel the alert goes to the inbox only");

    sara->setChannel(std::make_shared<SmsChannel>(sms));
    board.publishEvent(EventType::PostLive, *post);
    check(sms->sent().size() == 1 && sms->sent()[0].find("SMS to Sara: [PostLive] Post #1") == 0,
          "SmsChannel calls sendSms with the receiver as contact");
    check(sara->inbox().size() == 2, "the inbox still gets every message");

    sara->setChannel(std::make_shared<WhatsAppChannel>(whatsApp));   // switch: no other code changes
    board.publishEvent(EventType::ClaimCancelled, *post);
    check(whatsApp->sent().size() == 1 && sms->sent().size() == 1, "after switching, alerts go to WhatsApp only");

    // Through the Facade and the protocol.
    SurplusService service;
    CommandRouter router(service);
    router.handleLine("REGISTER_DONOR|Cairo Bakery|Cairo Bakery Ltd|Maadi|2|3|1");
    router.handleLine("REGISTER_RECEIVER|Food Bank|CHARITY|Maadi|3|3||");
    check(router.handleLine("SET_CHANNEL|2|EMAIL")[0] == "OK", "SET_CHANNEL");
    router.handleLine("POST_FOOD|1|bakery|bread|10|loaves|600|gluten|0");
    std::vector<std::string> summary = router.handleLine("GET_SUMMARY");
    bool emailCounted = false;
    for (const std::string& line : summary) {
        if (line == "STAT|sentByEmail|1") {
            emailCounted = true;
        }
    }
    check(emailCounted, "the summary counts the e-mail sent for PostLive");
    check(router.handleLine("SET_CHANNEL|2|PIGEON")[0] == "ERROR|Unknown channel: PIGEON", "unknown channel");
    check(router.handleLine("SET_CHANNEL|1|SMS")[0] == "ERROR|No receiver with id 1", "donors have no channel");
    return testResult();
}
