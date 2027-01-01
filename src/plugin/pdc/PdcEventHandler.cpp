#include "PdcEventHandler.h"
#include "PdcRequest.h"
#include "PdcRequestCollection.h"
#include "api/ApiRequestFactory.h"
#include "ownership/AirfieldServiceProviderCollection.h"
#include "windows/WinApiInterface.h"

using UKControllerPlugin::Push::PushEventSubscription;

namespace UKControllerPlugin::Pdc {
    PdcEventHandler::PdcEventHandler(
        std::shared_ptr<PdcRequestCollection> requests,
        const Ownership::AirfieldServiceProviderCollection& airfieldServiceProviders,
        Windows::WinApiInterface& winApi)
        : requests(std::move(requests)), airfieldServiceProviders(airfieldServiceProviders), winApi(winApi)
    {
    }

    void PdcEventHandler::ProcessPushEvent(const Push::PushEvent& message)
    {
        if (message.event == "pdc.requested" || message.event == "pdc.updated") {
            this->ProcessRequest(message.data);
            if (message.event == "pdc.requested") {
                this->PlayRequestedSound(message.data);
            }
        } else if (message.event == "pdc.closed") {
            if (!RequestValid(message.data)) {
                LogWarning("Invalid PDC closed event " + message.data.dump());
                return;
            }

            this->requests->Remove(message.data.at("id").get<int>());
        }
    }

    auto PdcEventHandler::GetPushEventSubscriptions() const -> std::set<PushEventSubscription>
    {
        return {{PushEventSubscription::SUB_TYPE_CHANNEL, "private-pdc-requests"}};
    }

    void PdcEventHandler::PluginEventsSynced()
    {
        ApiRequest().Get("pdc").Then([this](const UKControllerPluginUtils::Api::Response response) {
            if (!response.Data().is_array()) {
                LogWarning("PDC request sync data invalid");
                return;
            }

            this->requests->Clear();
            for (const auto& item : response.Data()) {
                this->ProcessRequest(item);
            }
        });
    }

    void PdcEventHandler::PlayRequestedSound(const nlohmann::json& data) const
    {
        if (!RequestValid(data) ||
            !this->airfieldServiceProviders.DeliveryControlProvidedByUser(data.at("airfield").get<std::string>())) {
            return;
        }

        this->winApi.PlayWave(MAKEINTRESOURCE(WAVE_NEW_PDC)); // NOLINT
    }

    void PdcEventHandler::ProcessRequest(const nlohmann::json& data) const
    {
        if (!RequestValid(data)) {
            LogWarning("Invalid PDC request " + data.dump());
            return;
        }

        this->requests->Add(
            std::make_shared<PdcRequest>(
                data.at("id").get<int>(),
                data.at("callsign").get<std::string>(),
                data.at("airfield").get<std::string>(),
                data.at("status").get<std::string>(),
                data.contains("request_text") && data.at("request_text").is_string()
                    ? data.at("request_text").get<std::string>()
                    : ""));
    }

    auto PdcEventHandler::RequestValid(const nlohmann::json& data) -> bool
    {
        return data.is_object() && data.contains("id") && data.at("id").is_number_integer() &&
               data.contains("callsign") && data.at("callsign").is_string() && data.contains("airfield") &&
               data.at("airfield").is_string() && data.contains("status") && data.at("status").is_string();
    }
} // namespace UKControllerPlugin::Pdc
