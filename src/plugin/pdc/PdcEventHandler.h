#pragma once
#include "push/PushEventProcessorInterface.h"

namespace UKControllerPlugin::Pdc {
    class PdcRequestCollection;

    /*
     * Keeps the PDC requests in sync with the API.
     */
    class PdcEventHandler : public Push::PushEventProcessorInterface
    {
        public:
        explicit PdcEventHandler(std::shared_ptr<PdcRequestCollection> requests);
        void ProcessPushEvent(const Push::PushEvent& message) override;
        [[nodiscard]] auto GetPushEventSubscriptions() const -> std::set<Push::PushEventSubscription> override;
        void PluginEventsSynced() override;

        private:
        void ProcessRequest(const nlohmann::json& data) const;
        [[nodiscard]] static auto RequestValid(const nlohmann::json& data) -> bool;

        // All the open requests
        const std::shared_ptr<PdcRequestCollection> requests;
    };
} // namespace UKControllerPlugin::Pdc
