#include "PdcMenu.h"
#include "PdcRequest.h"
#include "PdcRequestCollection.h"
#include "api/ApiRequestException.h"
#include "api/ApiRequestFactory.h"
#include "dialog/DialogManager.h"
#include "euroscope/EuroScopeCControllerInterface.h"
#include "euroscope/EuroScopeCFlightPlanInterface.h"
#include "euroscope/EuroscopePluginLoopbackInterface.h"
#include "ownership/AirfieldServiceProviderCollection.h"
#include "plugin/PopupMenuItem.h"
#include "task/RunAsyncTask.h"

namespace UKControllerPlugin::Pdc {
    PdcMenu::PdcMenu(
        std::shared_ptr<const PdcRequestCollection> requests,
        Euroscope::EuroscopePluginLoopbackInterface& plugin,
        const Dialog::DialogManager& dialogManager,
        const Ownership::AirfieldServiceProviderCollection& airfieldServiceProviders,
        int callbackId)
        : requests(std::move(requests)), plugin(plugin), dialogManager(dialogManager),
          airfieldServiceProviders(airfieldServiceProviders), callbackId(callbackId)
    {
    }

    void PdcMenu::DisplayMenu(const Euroscope::EuroScopeCFlightPlanInterface& flightplan, const POINT& mousePos)
    {
        this->lastCallsign = flightplan.GetCallsign();
        const auto request = this->RequestForLastCallsign();
        if (!request) {
            return;
        }

        RECT popupArea = {mousePos.x, mousePos.y, mousePos.x + MENU_WIDTH, mousePos.y + MENU_HEIGHT};
        this->plugin.TriggerPopupList(popupArea, "PDC", 1);
        this->AddMenuItem(CONFIRM, false);
        this->AddMenuItem(STANDBY, request->Status() != PdcRequest::STATUS_REQUESTED);
        this->AddMenuItem(VOICE, false);
    }

    void PdcMenu::ActionSelected(const std::string& action)
    {
        if (!this->RequestForLastCallsign()) {
            return;
        }

        if (action == CONFIRM) {
            this->dialogManager.OpenDialog(IDD_PDC_CLEARANCE, reinterpret_cast<LPARAM>(nullptr));
        } else if (action == STANDBY) {
            this->PostAction("standby", {{"callsign", this->lastCallsign}});
        } else if (action == VOICE) {
            this->PostAction("voice", {{"callsign", this->lastCallsign}});
        }
    }

    auto PdcMenu::DefaultClearance() const -> nlohmann::json
    {
        const auto flightplan = this->plugin.GetFlightplanForCallsign(this->lastCallsign);
        if (!flightplan) {
            return nlohmann::json::object();
        }

        const auto request = this->requests->Get(this->lastCallsign);
        auto requestText = request ? request->RequestText() : "";
        std::replace(requestText.begin(), requestText.end(), '\n', ' ');

        const auto user = this->plugin.GetUserControllerObject();
        return {
            {"callsign", flightplan->GetCallsign()},
            {"aircraft_type", flightplan->GetAircraftType()},
            {"destination", flightplan->GetDestination()},
            {"runway", flightplan->GetDepartureRunway()},
            {"sid", flightplan->GetSidName()},
            {"route", flightplan->GetRawRouteString()},
            {"request_text", requestText},
            {"initial_altitude", this->FormatClearedAltitude(flightplan->GetClearedAltitude())},
            {"squawk", flightplan->GetAssignedSquawk()},
            {"frequency", user ? std::to_string(user->GetFrequency()).substr(0, 7) : ""},
        };
    }

    void PdcMenu::SendClearance(const nlohmann::json& clearance)
    {
        if (!this->RequestForLastCallsign()) {
            return;
        }

        this->PostAction("clearance", clearance);
    }

    auto PdcMenu::RequestForLastCallsign() const -> std::shared_ptr<PdcRequest>
    {
        const auto request = this->requests->Get(this->lastCallsign);
        if (!request || !this->airfieldServiceProviders.DeliveryControlProvidedByUser(request->Airfield())) {
            return nullptr;
        }

        const auto& status = request->Status();
        return status == PdcRequest::STATUS_REQUESTED || status == PdcRequest::STATUS_STANDBY ||
                       status == PdcRequest::STATUS_CLEARANCE_SENT
                   ? request
                   : nullptr;
    }

    void PdcMenu::AddMenuItem(const std::string& action, bool disabled)
    {
        Plugin::PopupMenuItem menuItem;
        menuItem.firstValue = action;
        menuItem.secondValue = "";
        menuItem.callbackFunctionId = this->callbackId;
        menuItem.checked = EuroScopePlugIn::POPUP_ELEMENT_NO_CHECKBOX;
        menuItem.disabled = disabled;
        menuItem.fixedPosition = false;
        this->plugin.AddItemToPopupList(menuItem);
    }

    void PdcMenu::PostAction(const std::string& action, const nlohmann::json& body)
    {
        const auto request = this->RequestForLastCallsign();
        const auto uri = "pdc/" + std::to_string(request->Id()) + "/" + action;
        Async([uri, body]() {
            ApiRequest().Post(uri, body).Catch(
                [uri](const UKControllerPluginUtils::Api::ApiRequestException& exception) {
                    LogError("Failed to perform PDC action " + uri + ": " + exception.what());
                });
        });
    }

    // Matches vSMR: flight level above the transition altitude, feet below it
    auto PdcMenu::FormatClearedAltitude(int altitude) const -> std::string
    {
        if (altitude <= 0) {
            return "";
        }

        if (altitude > this->plugin.GetTransitionAltitude()) {
            auto flightLevel = std::to_string(altitude / 100); // NOLINT
            return "FL" + std::string(3 - std::min<size_t>(3, flightLevel.size()), '0') + flightLevel;
        }

        return std::to_string(altitude) + "ft";
    }
} // namespace UKControllerPlugin::Pdc
