#include "PdcRequest.h"
#include "PdcRequestCollection.h"
#include "PdcStatusTagItem.h"
#include "euroscope/EuroScopeCFlightPlanInterface.h"
#include "tag/TagData.h"

namespace UKControllerPlugin::Pdc {
    PdcStatusTagItem::PdcStatusTagItem(std::shared_ptr<const PdcRequestCollection> requests)
        : requests(std::move(requests))
    {
    }

    auto PdcStatusTagItem::GetTagItemDescription(int tagItemId) const -> std::string
    {
        return "PDC Status";
    }

    void PdcStatusTagItem::SetTagItemData(Tag::TagData& tagData)
    {
        const auto request = this->requests->Get(tagData.GetFlightplan().GetCallsign());
        const auto status = request ? request->Status() : "";

        if (status == PdcRequest::STATUS_REQUESTED) {
            tagData.SetItemString("R");
            tagData.SetTagColour(WAITING_COLOUR);
        } else if (status == PdcRequest::STATUS_STANDBY) {
            tagData.SetItemString("S");
            tagData.SetTagColour(WAITING_COLOUR);
        } else if (status == PdcRequest::STATUS_CLEARANCE_SENT) {
            tagData.SetItemString("V");
            tagData.SetTagColour(WAITING_COLOUR);
        } else if (status == PdcRequest::STATUS_ACKNOWLEDGED) {
            tagData.SetItemString("V");
            tagData.SetTagColour(ACKNOWLEDGED_COLOUR);
        } else {
            tagData.SetItemString("-");
            tagData.SetTagColour(NONE_COLOUR);
        }
    }
} // namespace UKControllerPlugin::Pdc
