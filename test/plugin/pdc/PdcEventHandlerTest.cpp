#include "pdc/PdcEventHandler.h"
#include "pdc/PdcRequest.h"
#include "pdc/PdcRequestCollection.h"
#include "push/PushEvent.h"
#include "push/PushEventSubscription.h"

using UKControllerPlugin::Pdc::PdcEventHandler;
using UKControllerPlugin::Pdc::PdcRequest;
using UKControllerPlugin::Pdc::PdcRequestCollection;
using UKControllerPlugin::Push::PushEvent;
using UKControllerPlugin::Push::PushEventSubscription;

namespace UKControllerPluginTest::Pdc {
    class PdcEventHandlerTest : public ApiTestCase
    {
        public:
        PdcEventHandlerTest() : requests(std::make_shared<PdcRequestCollection>()), handler(requests)
        {
        }

        [[nodiscard]] static auto MakeRequestData(const nlohmann::json& overridingData = nlohmann::json::object())
            -> nlohmann::json
        {
            nlohmann::json data{{"id", 1}, {"airfield", "EGLL"}, {"callsign", "BAW123"}, {"status", "requested"}};
            data.update(overridingData);
            return data;
        }

        [[nodiscard]] static auto MakePushEvent(const std::string& event, const nlohmann::json& data) -> PushEvent
        {
            return {event, "private-pdc-requests", data, data.dump()};
        }

        std::shared_ptr<PdcRequestCollection> requests;
        PdcEventHandler handler;
    };

    TEST_F(PdcEventHandlerTest, ItHasPushEventSubscriptions)
    {
        std::set<PushEventSubscription> expected = {{PushEventSubscription::SUB_TYPE_CHANNEL, "private-pdc-requests"}};
        EXPECT_EQ(expected, handler.GetPushEventSubscriptions());
    }

    TEST_F(PdcEventHandlerTest, ItAddsRequestedPdcs)
    {
        handler.ProcessPushEvent(MakePushEvent("pdc.requested", MakeRequestData()));

        const auto request = requests->Get("BAW123");
        ASSERT_NE(nullptr, request);
        EXPECT_EQ(1, request->Id());
        EXPECT_EQ("EGLL", request->Airfield());
        EXPECT_EQ(PdcRequest::STATUS_REQUESTED, request->Status());
    }

    TEST_F(PdcEventHandlerTest, ItUpdatesPdcs)
    {
        handler.ProcessPushEvent(MakePushEvent("pdc.requested", MakeRequestData()));
        handler.ProcessPushEvent(MakePushEvent("pdc.updated", MakeRequestData({{"status", "standby"}})));

        EXPECT_EQ(1, requests->Count());
        EXPECT_EQ(PdcRequest::STATUS_STANDBY, requests->Get("BAW123")->Status());
    }

    TEST_F(PdcEventHandlerTest, ItRemovesClosedPdcs)
    {
        handler.ProcessPushEvent(MakePushEvent("pdc.requested", MakeRequestData()));
        handler.ProcessPushEvent(MakePushEvent("pdc.closed", MakeRequestData({{"status", "expired"}})));

        EXPECT_EQ(0, requests->Count());
    }

    TEST_F(PdcEventHandlerTest, ItIgnoresInvalidPdcs)
    {
        handler.ProcessPushEvent(MakePushEvent("pdc.requested", MakeRequestData({{"id", "1"}})));
        handler.ProcessPushEvent(MakePushEvent("pdc.requested", MakeRequestData({{"callsign", 123}})));
        handler.ProcessPushEvent(MakePushEvent("pdc.requested", MakeRequestData({{"airfield", 123}})));
        handler.ProcessPushEvent(MakePushEvent("pdc.requested", MakeRequestData({{"status", 123}})));
        handler.ProcessPushEvent(MakePushEvent("pdc.requested", nlohmann::json::array()));

        EXPECT_EQ(0, requests->Count());
    }

    TEST_F(PdcEventHandlerTest, ItReplacesRequestsOnSync)
    {
        requests->Add(std::make_shared<PdcRequest>(5, "EZY45", "EGKK", PdcRequest::STATUS_REQUESTED));
        this->ExpectApiRequest()->Get().To("pdc").WithoutBody().WillReturnOk().WithResponseBody(
            nlohmann::json::array({MakeRequestData(), MakeRequestData({{"id", 2}, {"callsign", "BAW456"}})}));

        handler.PluginEventsSynced();
        this->AwaitApiCallCompletion();

        EXPECT_EQ(2, requests->Count());
        EXPECT_NE(nullptr, requests->Get("BAW123"));
        EXPECT_NE(nullptr, requests->Get("BAW456"));
        EXPECT_EQ(nullptr, requests->Get("EZY45"));
    }

    TEST_F(PdcEventHandlerTest, ItKeepsRequestsIfSyncDataInvalid)
    {
        requests->Add(std::make_shared<PdcRequest>(5, "EZY45", "EGKK", PdcRequest::STATUS_REQUESTED));
        this->ExpectApiRequest()->Get().To("pdc").WithoutBody().WillReturnOk().WithResponseBody(
            nlohmann::json::object());

        handler.PluginEventsSynced();
        this->AwaitApiCallCompletion();

        EXPECT_EQ(1, requests->Count());
    }
} // namespace UKControllerPluginTest::Pdc
