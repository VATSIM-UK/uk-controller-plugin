#pragma once

namespace UKControllerPlugin {
    namespace Dialog {
        class DialogManager;
    } // namespace Dialog
    namespace Euroscope {
        class EuroScopeCFlightPlanInterface;
        class EuroscopePluginLoopbackInterface;
    } // namespace Euroscope
    namespace Ownership {
        class AirfieldServiceProviderCollection;
    } // namespace Ownership
} // namespace UKControllerPlugin

namespace UKControllerPlugin::Pdc {
    class PdcRequest;
    class PdcRequestCollection;

    /*
     * The PDC actions menu, mirroring vSMR's datalink menu.
     */
    class PdcMenu
    {
        public:
        PdcMenu(
            std::shared_ptr<const PdcRequestCollection> requests,
            Euroscope::EuroscopePluginLoopbackInterface& plugin,
            const Dialog::DialogManager& dialogManager,
            const Ownership::AirfieldServiceProviderCollection& airfieldServiceProviders,
            int callbackId);
        void DisplayMenu(const Euroscope::EuroScopeCFlightPlanInterface& flightplan, const POINT& mousePos);
        void ActionSelected(const std::string& action);
        [[nodiscard]] auto DefaultClearance() const -> nlohmann::json;
        void SendClearance(const nlohmann::json& clearance);

        inline static const std::string CONFIRM = "Confirm";
        inline static const std::string STANDBY = "Standby";
        inline static const std::string VOICE = "Voice";

        private:
        [[nodiscard]] auto RequestForLastCallsign() const -> std::shared_ptr<PdcRequest>;
        void AddMenuItem(const std::string& action, bool disabled);
        void PostAction(const std::string& action, const nlohmann::json& body);
        [[nodiscard]] auto FormatClearedAltitude(int altitude) const -> std::string;

        std::string lastCallsign;

        // All the open requests
        const std::shared_ptr<const PdcRequestCollection> requests;

        // The plugin, for menus and flightplan data
        Euroscope::EuroscopePluginLoopbackInterface& plugin;

        // For opening the clearance dialog
        const Dialog::DialogManager& dialogManager;

        // Who's providing delivery
        const Ownership::AirfieldServiceProviderCollection& airfieldServiceProviders;

        // The callback id for when a menu item is clicked
        const int callbackId;

        static const int MENU_WIDTH = 200;
        static const int MENU_HEIGHT = 150;
    };
} // namespace UKControllerPlugin::Pdc
