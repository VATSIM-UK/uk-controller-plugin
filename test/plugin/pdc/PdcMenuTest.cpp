#include "controller/ActiveCallsign.h"
#include "controller/ControllerPosition.h"
#include "dialog/DialogData.h"
#include "dialog/DialogManager.h"
#include "ownership/AirfieldServiceProviderCollection.h"
#include "ownership/ServiceProvision.h"
#include "pdc/PdcMenu.h"
#include "pdc/PdcRequest.h"
#include "pdc/PdcRequestCollection.h"
#include "plugin/PopupMenuItem.h"

using UKControllerPlugin::Controller::ActiveCallsign;
using UKControllerPlugin::Controller::ControllerPosition;
using UKControllerPlugin::Dialog::DialogData;
using UKControllerPlugin::Dialog::DialogManager;
using UKControllerPlugin::Ownership::AirfieldServiceProviderCollection;
using UKControllerPlugin::Ownership::ServiceProvision;
using UKControllerPlugin::Ownership::ServiceType;
using UKControllerPlugin::Pdc::PdcMenu;
using UKControllerPlugin::Pdc::PdcRequest;
using UKControllerPlugin::Pdc::PdcRequestCollection;
using UKControllerPlugin::Plugin::PopupMenuItem;

namespace UKControllerPluginTest::Pdc {
    class PdcMenuTest : public ApiTestCase
    {
        public:
        PdcMenuTest()
            : position(1, "EGLL_DEL", 121.975, {}, true, true),
              userCallsign(std::make_shared<ActiveCallsign>("EGLL_DEL", "Test", position, true)),
              requests(std::make_shared<PdcRequestCollection>()),
              mockFlightplan(std::make_shared<testing::NiceMock<Euroscope::MockEuroScopeCFlightPlanInterface>>()),
              mockController(std::make_shared<testing::NiceMock<Euroscope::MockEuroScopeCControllerInterface>>()),
              dialogManager(mockDialogProvider), menu(requests, mockPlugin, dialogManager, providers, 5)
        {
            dialogManager.AddDialog(dialogData);
            providers.SetProvidersForAirfield(
                "EGLL", {std::make_shared<ServiceProvision>(ServiceType::Delivery, userCallsign)});

            ON_CALL(*mockFlightplan, GetCallsign).WillByDefault(testing::Return("BAW123"));
            ON_CALL(*mockFlightplan, GetDestination).WillByDefault(testing::Return("EGPH"));
            ON_CALL(*mockFlightplan, GetDepartureRunway).WillByDefault(testing::Return("27R"));
            ON_CALL(*mockFlightplan, GetSidName).WillByDefault(testing::Return("CPT3J"));
            ON_CALL(*mockFlightplan, GetRawRouteString).WillByDefault(testing::Return("CPT3J CPT UL9 KENET"));
            ON_CALL(*mockFlightplan, GetAircraftType).WillByDefault(testing::Return("B738"));
            ON_CALL(*mockFlightplan, GetClearedAltitude).WillByDefault(testing::Return(6000));
            ON_CALL(*mockFlightplan, GetAssignedSquawk).WillByDefault(testing::Return("4721"));
            ON_CALL(*mockController, GetFrequency).WillByDefault(testing::Return(121.975));
            ON_CALL(mockPlugin, GetFlightplanForCallsign("BAW123")).WillByDefault(testing::Return(mockFlightplan));
            ON_CALL(mockPlugin, GetUserControllerObject).WillByDefault(testing::Return(mockController));
            ON_CALL(mockPlugin, GetTransitionAltitude).WillByDefault(testing::Return(6000));
        }

        void AddRequest(const std::string& status)
        {
            requests->Add(std::make_shared<PdcRequest>(1, "BAW123", "EGLL", status, "REQUEST PREDEP\nCLEARANCE"));
        }

        void OpenMenu()
        {
            menu.DisplayMenu(*mockFlightplan, {});
        }

        [[nodiscard]] static auto MenuItem(const std::string& action, bool disabled) -> PopupMenuItem
        {
            PopupMenuItem item;
            item.firstValue = action;
            item.secondValue = "";
            item.callbackFunctionId = 5;
            item.checked = EuroScopePlugIn::POPUP_ELEMENT_NO_CHECKBOX;
            item.disabled = disabled;
            item.fixedPosition = false;
            return item;
        }

        ControllerPosition position;
        std::shared_ptr<ActiveCallsign> userCallsign;
        DialogData dialogData = {IDD_PDC_CLEARANCE, "Test"};
        std::shared_ptr<PdcRequestCollection> requests;
        std::shared_ptr<testing::NiceMock<Euroscope::MockEuroScopeCFlightPlanInterface>> mockFlightplan;
        std::shared_ptr<testing::NiceMock<Euroscope::MockEuroScopeCControllerInterface>> mockController;
        testing::NiceMock<Euroscope::MockEuroscopePluginLoopbackInterface> mockPlugin;
        testing::NiceMock<Dialog::MockDialogProvider> mockDialogProvider;
        DialogManager dialogManager;
        AirfieldServiceProviderCollection providers;
        PdcMenu menu;
    };

    TEST_F(PdcMenuTest, ItDisplaysTheMenu)
    {
        AddRequest(PdcRequest::STATUS_REQUESTED);

        EXPECT_CALL(mockPlugin, TriggerPopupList(testing::_, "PDC", 1)).Times(1);
        EXPECT_CALL(mockPlugin, AddItemToPopupList(MenuItem(PdcMenu::CONFIRM, false))).Times(1);
        EXPECT_CALL(mockPlugin, AddItemToPopupList(MenuItem(PdcMenu::STANDBY, false))).Times(1);
        EXPECT_CALL(mockPlugin, AddItemToPopupList(MenuItem(PdcMenu::VOICE, false))).Times(1);

        OpenMenu();
    }

    TEST_F(PdcMenuTest, ItDisablesStandbyOnceAnswered)
    {
        AddRequest(PdcRequest::STATUS_STANDBY);

        EXPECT_CALL(mockPlugin, AddItemToPopupList(MenuItem(PdcMenu::CONFIRM, false))).Times(1);
        EXPECT_CALL(mockPlugin, AddItemToPopupList(MenuItem(PdcMenu::STANDBY, true))).Times(1);
        EXPECT_CALL(mockPlugin, AddItemToPopupList(MenuItem(PdcMenu::VOICE, false))).Times(1);

        OpenMenu();
    }

    TEST_F(PdcMenuTest, ItDoesntDisplayTheMenuWithoutRequest)
    {
        EXPECT_CALL(mockPlugin, TriggerPopupList).Times(0);

        OpenMenu();
    }

    TEST_F(PdcMenuTest, ItDoesntDisplayTheMenuIfAcknowledged)
    {
        AddRequest(PdcRequest::STATUS_ACKNOWLEDGED);

        EXPECT_CALL(mockPlugin, TriggerPopupList).Times(0);

        OpenMenu();
    }

    TEST_F(PdcMenuTest, ItDoesntDisplayTheMenuIfUserNotProvidingDelivery)
    {
        AddRequest(PdcRequest::STATUS_REQUESTED);
        providers.SetProvidersForAirfield(
            "EGLL", {std::make_shared<ServiceProvision>(ServiceType::Ground, userCallsign)});

        EXPECT_CALL(mockPlugin, TriggerPopupList).Times(0);

        OpenMenu();
    }

    TEST_F(PdcMenuTest, ConfirmOpensTheClearanceDialog)
    {
        AddRequest(PdcRequest::STATUS_REQUESTED);

        EXPECT_CALL(mockDialogProvider, OpenDialog(dialogData, testing::_)).Times(1);

        OpenMenu();
        menu.ActionSelected(PdcMenu::CONFIRM);
    }

    TEST_F(PdcMenuTest, StandbyIsSentToTheApi)
    {
        AddRequest(PdcRequest::STATUS_REQUESTED);
        this->ExpectApiRequest()
            ->Post()
            .To("pdc/1/standby")
            .WithBody({{"callsign", "BAW123"}})
            .WillReturnOk()
            .WithResponseBody(nlohmann::json::object());

        OpenMenu();
        menu.ActionSelected(PdcMenu::STANDBY);
        this->AwaitApiCallCompletion();
    }

    TEST_F(PdcMenuTest, VoiceIsSentToTheApi)
    {
        AddRequest(PdcRequest::STATUS_CLEARANCE_SENT);
        this->ExpectApiRequest()
            ->Post()
            .To("pdc/1/voice")
            .WithBody({{"callsign", "BAW123"}})
            .WillReturnOk()
            .WithResponseBody(nlohmann::json::object());

        OpenMenu();
        menu.ActionSelected(PdcMenu::VOICE);
        this->AwaitApiCallCompletion();
    }

    TEST_F(PdcMenuTest, ItDoesntSendActionsIfUserNoLongerProvidingDelivery)
    {
        AddRequest(PdcRequest::STATUS_REQUESTED);
        OpenMenu();
        providers.SetProvidersForAirfield("EGLL", {});

        this->ExpectNoApiRequests();
        menu.ActionSelected(PdcMenu::STANDBY);
    }

    TEST_F(PdcMenuTest, ItReturnsTheDefaultClearance)
    {
        AddRequest(PdcRequest::STATUS_REQUESTED);
        OpenMenu();

        nlohmann::json expected{
            {"callsign", "BAW123"},
            {"aircraft_type", "B738"},
            {"destination", "EGPH"},
            {"runway", "27R"},
            {"sid", "CPT3J"},
            {"route", "CPT3J CPT UL9 KENET"},
            {"request_text", "REQUEST PREDEP CLEARANCE"},
            {"initial_altitude", "6000ft"},
            {"squawk", "4721"},
            {"frequency", "121.975"}};
        EXPECT_EQ(expected, menu.DefaultClearance());
    }

    TEST_F(PdcMenuTest, ItFormatsInitialClimbAboveTransitionAltitudeAsFlightLevel)
    {
        ON_CALL(*mockFlightplan, GetClearedAltitude).WillByDefault(testing::Return(7000));
        AddRequest(PdcRequest::STATUS_REQUESTED);
        OpenMenu();

        EXPECT_EQ("FL070", menu.DefaultClearance().at("initial_altitude"));
    }

    TEST_F(PdcMenuTest, ItLeavesInitialClimbEmptyIfNotAssigned)
    {
        ON_CALL(*mockFlightplan, GetClearedAltitude).WillByDefault(testing::Return(0));
        AddRequest(PdcRequest::STATUS_REQUESTED);
        OpenMenu();

        EXPECT_EQ("", menu.DefaultClearance().at("initial_altitude"));
    }

    TEST_F(PdcMenuTest, ItSendsTheClearance)
    {
        AddRequest(PdcRequest::STATUS_REQUESTED);
        nlohmann::json clearance{
            {"destination", "EGPH"},
            {"runway", "27R"},
            {"sid", "CPT3J"},
            {"initial_altitude", "6000ft"},
            {"squawk", "4721"},
            {"frequency", "121.975"},
            {"remarks", nullptr}};
        this->ExpectApiRequest()
            ->Post()
            .To("pdc/1/clearance")
            .WithBody(clearance)
            .WillReturnOk()
            .WithResponseBody(nlohmann::json::object());

        OpenMenu();
        menu.SendClearance(clearance);
        this->AwaitApiCallCompletion();
    }
} // namespace UKControllerPluginTest::Pdc
