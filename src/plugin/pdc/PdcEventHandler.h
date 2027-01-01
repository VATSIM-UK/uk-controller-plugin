#pragma once
#include "push/PushEventProcessorInterface.h"

namespace UKControllerPlugin::Ownership {
    class AirfieldServiceProviderCollection;
} // namespace UKControllerPlugin::Ownership

namespace UKControllerPlugin::Windows {
    class WinApiInterface;
} // namespace UKControllerPlugin::Windows

namespace UKControllerPlugin::Pdc {
    class PdcRequestCollection;

    /*
     * Keeps the PDC requests in sync with the API.
     */
    class PdcEventHandler : public Push::PushEventProcessorInterface
    {
        public:
        PdcEventHandler(
            std::shared_ptr<PdcRequestCollection> requests,
            const Ownership::AirfieldServiceProviderCollection& airfieldServiceProviders,
            Windows::WinApiInterface& winApi);
        void ProcessPushEvent(const Push::PushEvent& message) override;
        [[nodiscard]] auto GetPushEventSubscriptions() const -> std::set<Push::PushEventSubscription> override;
        void PluginEventsSynced() override;

        private:
        void PlayRequestedSound(const nlohmann::json& data) const;
        void ProcessRequest(const nlohmann::json& data) const;
        [[nodiscard]] static auto RequestValid(const nlohmann::json& data) -> bool;

        // All the open requests
        const std::shared_ptr<PdcRequestCollection> requests;

        // Who is providing delivery
        const Ownership::AirfieldServiceProviderCollection& airfieldServiceProviders;

        // Windows API
        Windows::WinApiInterface& winApi;
    };
} // namespace UKControllerPlugin::Pdc
