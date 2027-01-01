#include "PdcClearanceDialog.h"
#include "PdcMenu.h"
#include "dialog/DialogCallArgument.h"
#include "helper/HelperFunctions.h"

using UKControllerPlugin::HelperFunctions;
using UKControllerPlugin::Dialog::DialogCallArgument;

namespace UKControllerPlugin::Pdc {
    PdcClearanceDialog::PdcClearanceDialog(std::shared_ptr<PdcMenu> menu) : menu(std::move(menu))
    {
    }

    auto CALLBACK PdcClearanceDialog::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) -> LRESULT
    {
        if (msg == WM_INITDIALOG) {
            LogInfo("PDC clearance dialog opened");
            SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<DialogCallArgument*>(lParam)->dialogArgument);
        } else if (msg == WM_DESTROY) {
            SetWindowLongPtr(hwnd, GWLP_USERDATA, NULL);
            LogInfo("PDC clearance dialog closed");
        }

        auto* dialog = reinterpret_cast<PdcClearanceDialog*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
        return dialog != nullptr ? dialog->PrivateWindowProcedure(hwnd, msg, wParam, lParam) : FALSE;
    }

    auto PdcClearanceDialog::PrivateWindowProcedure(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) -> LRESULT
    {
        switch (msg) {
        case WM_INITDIALOG: {
            this->InitDialog(hwnd);
            return TRUE;
        }
        case WM_CLOSE: {
            EndDialog(hwnd, wParam);
            return TRUE;
        }
        case WM_COMMAND: {
            switch (LOWORD(wParam)) {
            case IDOK: {
                this->SendClearance(hwnd);
                EndDialog(hwnd, wParam);
                return TRUE;
            }
            case IDCANCEL: {
                EndDialog(hwnd, wParam);
                return TRUE;
            }
            default:
                return FALSE;
            }
        }
        }

        return FALSE;
    }

    void PdcClearanceDialog::InitDialog(HWND hwnd)
    {
        const auto clearance = this->menu->DefaultClearance();
        SetField(hwnd, IDC_PDC_CALLSIGN, clearance, "callsign");
        SetField(hwnd, IDC_PDC_AIRCRAFT_TYPE, clearance, "aircraft_type");
        SetField(hwnd, IDC_PDC_DESTINATION, clearance, "destination");
        SetField(hwnd, IDC_PDC_RUNWAY, clearance, "runway");
        SetField(hwnd, IDC_PDC_SID, clearance, "sid");
        SetField(hwnd, IDC_PDC_ROUTE, clearance, "route");
        SetField(hwnd, IDC_PDC_REQUEST, clearance, "request_text");
        SetField(hwnd, IDC_PDC_INITIAL_ALTITUDE, clearance, "initial_altitude");
        SetField(hwnd, IDC_PDC_SQUAWK, clearance, "squawk");
        SetField(hwnd, IDC_PDC_FREQUENCY, clearance, "frequency");
    }

    void PdcClearanceDialog::SendClearance(HWND hwnd)
    {
        const auto sid = GetField(hwnd, IDC_PDC_SID);
        const auto remarks = GetField(hwnd, IDC_PDC_REMARKS);
        this->menu->SendClearance({
            {"destination", GetField(hwnd, IDC_PDC_DESTINATION)},
            {"runway", GetField(hwnd, IDC_PDC_RUNWAY)},
            {"sid", sid.empty() ? nlohmann::json() : nlohmann::json(sid)},
            {"initial_altitude", GetField(hwnd, IDC_PDC_INITIAL_ALTITUDE)},
            {"squawk", GetField(hwnd, IDC_PDC_SQUAWK)},
            {"frequency", GetField(hwnd, IDC_PDC_FREQUENCY)},
            {"remarks", remarks.empty() ? nlohmann::json() : nlohmann::json(remarks)},
        });
    }

    void PdcClearanceDialog::SetField(HWND hwnd, int control, const nlohmann::json& clearance, const std::string& key)
    {
        if (!clearance.contains(key) || !clearance.at(key).is_string()) {
            return;
        }

        const auto value = HelperFunctions::ConvertToWideString(clearance.at(key).get<std::string>());
        SendDlgItemMessage(hwnd, control, WM_SETTEXT, NULL, reinterpret_cast<LPARAM>(value.c_str()));
    }

    auto PdcClearanceDialog::GetField(HWND hwnd, int control) -> std::string
    {
        TCHAR buffer[FIELD_BUFFER];
        SendDlgItemMessage(hwnd, control, WM_GETTEXT, FIELD_BUFFER, reinterpret_cast<LPARAM>(buffer));
        return HelperFunctions::ConvertToRegularString(buffer);
    }
} // namespace UKControllerPlugin::Pdc
