#pragma once
#include "tag/TagItemInterface.h"

namespace UKControllerPlugin::Pdc {
    class PdcRequestCollection;

    /*
     * Shows the PDC status in the same format as vSMR.
     */
    class PdcStatusTagItem : public Tag::TagItemInterface
    {
        public:
        explicit PdcStatusTagItem(std::shared_ptr<const PdcRequestCollection> requests);
        [[nodiscard]] auto GetTagItemDescription(int tagItemId) const -> std::string override;
        void SetTagItemData(Tag::TagData& tagData) override;

        private:
        // All the open requests
        const std::shared_ptr<const PdcRequestCollection> requests;

        inline static const COLORREF WAITING_COLOUR = RGB(255, 255, 0);
        inline static const COLORREF ACKNOWLEDGED_COLOUR = RGB(0, 176, 0);
        inline static const COLORREF NONE_COLOUR = RGB(130, 130, 130);
    };
} // namespace UKControllerPlugin::Pdc
