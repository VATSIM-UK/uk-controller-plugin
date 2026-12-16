#pragma once

namespace UKControllerPlugin::Pdc {
    class PdcMenu;

    /*
     * Dialog for confirming and sending a PDC.
     */
    class PdcClearanceDialog
    {
        public:
        explicit PdcClearanceDialog(std::shared_ptr<PdcMenu> menu);
        static auto CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) -> LRESULT;

        private:
        auto PrivateWindowProcedure(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) -> LRESULT;
        void InitDialog(HWND hwnd);
        void SendClearance(HWND hwnd);
        static void SetField(HWND hwnd, int control, const nlohmann::json& clearance, const std::string& key);
        [[nodiscard]] static auto GetField(HWND hwnd, int control) -> std::string;

        std::shared_ptr<PdcMenu> menu;

        static inline const int FIELD_BUFFER = 255;
    };
} // namespace UKControllerPlugin::Pdc
