#include "controller/ActiveCallsign.h"
#include "controller/ControllerPosition.h"
#include "ownership/AirfieldServiceProviderCollection.h"
#include "ownership/ServiceProvision.h"
#include "pdc/PdcEventHandler.h"
#include "pdc/PdcRequest.h"
#include "pdc/PdcRequestCollection.h"
#include "push/PushEvent.h"
#include "push/PushEventSubscription.h"

using UKControllerPlugin::Controller::ActiveCallsign;
using UKControllerPlugin::Controller::ControllerPosition;
using UKControllerPlugin::Ownership::AirfieldServiceProviderCollection;
using UKControllerPlugin::Ownership::ServiceProvision;
using UKControllerPlugin::Ownership::ServiceType;
using UKControllerPlugin::Pdc::PdcEventHandler;
using UKControllerPlugin::Pdc::PdcRequest;
using UKControllerPlugin::Pdc::PdcRequestCollection;
using UKControllerPlugin::Push::PushEvent;
using UKControllerPlugin::Push::PushEventSubscription;

namespace UKControllerPluginTest::Pdc {
    class PdcEventHandlerTest : public ApiTestCase
    {
        public:
        PdcEventHandlerTest()
            : position(1, "EGLL_DEL", 121.975, {}, true, true), requests(std::make_shared<PdcRequestCollection>()),
              handler(requests, providers, mockWindows)
        {
        }

        void SetDeliveryProvider(bool isUser)
        {
            providers.SetProvidersForAirfield(
                "EGLL",
                {std::make_shared<ServiceProvision>(
                    ServiceType::Delivery, std::make_shared<ActiveCallsign>("EGLL_DEL", "Test", position, isUser))});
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

        ControllerPosition position;
        AirfieldServiceProviderCollection providers;
        testing::NiceMock<Windows::MockWinApi> mockWindows;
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

    TEST_F(PdcEventHandlerTest, ItStoresTheRequestText)
    {
        handler.ProcessPushEvent(
            MakePushEvent("pdc.requested", MakeRequestData({{"request_text", "REQUEST PREDEP CLEARANCE"}})));

        EXPECT_EQ("REQUEST PREDEP CLEARANCE", requests->Get("BAW123")->RequestText());
    }

    TEST_F(PdcEventHandlerTest, ItHandlesMissingRequestText)
    {
        handler.ProcessPushEvent(MakePushEvent("pdc.requested", MakeRequestData()));
        handler.ProcessPushEvent(MakePushEvent(
            "pdc.requested", MakeRequestData({{"id", 2}, {"callsign", "BAW456"}, {"request_text", nullptr}})));

        EXPECT_EQ("", requests->Get("BAW123")->RequestText());
        EXPECT_EQ("", requests->Get("BAW456")->RequestText());
    }

    TEST_F(PdcEventHandlerTest, ItPlaysSoundOnRequestIfUserProvidingDelivery)
    {
        SetDeliveryProvider(true);
        EXPECT_CALL(mockWindows, PlayWave(MAKEINTRESOURCE(WAVE_NEW_PDC))).Times(1); // NOLINT

        handler.ProcessPushEvent(MakePushEvent("pdc.requested", MakeRequestData()));
    }

    TEST_F(PdcEventHandlerTest, ItDoesntPlaySoundOnRequestIfUserNotProvidingDelivery)
    {
        SetDeliveryProvider(false);
        EXPECT_CALL(mockWindows, PlayWave(testing::_)).Times(0);

        handler.ProcessPushEvent(MakePushEvent("pdc.requested", MakeRequestData()));
    }

    TEST_F(PdcEventHandlerTest, ItDoesntPlaySoundOnUpdate)
    {
        SetDeliveryProvider(true);
        EXPECT_CALL(mockWindows, PlayWave(testing::_)).Times(0);

        handler.ProcessPushEvent(MakePushEvent("pdc.updated", MakeRequestData({{"status", "standby"}})));
    }

    TEST_F(PdcEventHandlerTest, ItDoesntPlaySoundOnInvalidRequest)
    {
        SetDeliveryProvider(true);
        EXPECT_CALL(mockWindows, PlayWave(testing::_)).Times(0);

        handler.ProcessPushEvent(MakePushEvent("pdc.requested", MakeRequestData({{"id", "1"}})));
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
