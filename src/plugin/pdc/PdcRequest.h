#pragma once

namespace UKControllerPlugin::Pdc {
    /*
     * A pre-departure clearance request made by a pilot via datalink.
     */
    class PdcRequest
    {
        public:
        PdcRequest(
            int id, std::string callsign, std::string airfield, std::string status, std::string requestText = "");
        [[nodiscard]] auto Id() const -> int;
        [[nodiscard]] auto Callsign() const -> const std::string&;
        [[nodiscard]] auto Airfield() const -> const std::string&;
        [[nodiscard]] auto Status() const -> const std::string&;
        [[nodiscard]] auto RequestText() const -> const std::string&;

        inline static const std::string STATUS_REQUESTED = "requested";
        inline static const std::string STATUS_STANDBY = "standby";
        inline static const std::string STATUS_CLEARANCE_SENT = "clearance_sent";
        inline static const std::string STATUS_ACKNOWLEDGED = "acknowledged";

        private:
        int id;
        std::string callsign;
        std::string airfield;
        std::string status;
        std::string requestText;
    };
} // namespace UKControllerPlugin::Pdc
