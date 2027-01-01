#include "PdcBootstrapProvider.h"
#include "PdcClearanceDialog.h"
#include "PdcEventHandler.h"
#include "PdcMenu.h"
#include "PdcRequestCollection.h"
#include "PdcStatusTagItem.h"
#include "bootstrap/PersistenceContainer.h"
#include "dialog/DialogManager.h"
#include "euroscope/CallbackFunction.h"
#include "plugin/FunctionCallEventHandler.h"
#include "push/PushEventProcessorCollection.h"
#include "tag/TagFunction.h"
#include "tag/TagItemCollection.h"

namespace UKControllerPlugin::Pdc {

    void PdcBootstrapProvider::BootstrapPlugin(Bootstrap::PersistenceContainer& container)
    {
        const auto requests = std::make_shared<PdcRequestCollection>();
        container.pushEventProcessors->AddProcessor(
            std::make_shared<PdcEventHandler>(requests, *container.airfieldOwnership, *container.windows));
        container.tagHandler->RegisterTagItem(STATUS_TAG_ITEM_ID, std::make_shared<PdcStatusTagItem>(requests));

        const auto menuCallbackId = container.pluginFunctionHandlers->ReserveNextDynamicFunctionId();
        const auto menu = std::make_shared<PdcMenu>(
            requests, *container.plugin, *container.dialogManager, *container.airfieldOwnership, menuCallbackId);
        container.pluginFunctionHandlers->RegisterFunctionCall(
            Tag::TagFunction{
                MENU_TAG_FUNCTION_ID,
                "Open PDC Menu",
                [menu](const auto& flightplan, const auto&, auto, const auto& mousePos) {
                    menu->DisplayMenu(flightplan, mousePos);
                }});
        container.pluginFunctionHandlers->RegisterFunctionCall(
            Euroscope::CallbackFunction{
                menuCallbackId, "PDC Action", [menu](int, std::string action, RECT) { menu->ActionSelected(action); }});

        const auto dialog = std::make_shared<PdcClearanceDialog>(menu);
        container.dialogManager->AddDialog(
            {IDD_PDC_CLEARANCE,
             "PDC Clearance",
             reinterpret_cast<DLGPROC>(dialog->WndProc), // NOLINT
             reinterpret_cast<LPARAM>(dialog.get()),     // NOLINT
             dialog});
    }
} // namespace UKControllerPlugin::Pdc
