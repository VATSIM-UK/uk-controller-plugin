#pragma once
#include "bootstrap/BootstrapProviderInterface.h"

namespace UKControllerPlugin::Pdc {
    class PdcBootstrapProvider : public Bootstrap::BootstrapProviderInterface
    {
        public:
        void BootstrapPlugin(Bootstrap::PersistenceContainer& container) override;

        private:
        static const int STATUS_TAG_ITEM_ID = 134;
        static const int MENU_TAG_FUNCTION_ID = 9024;
    };
} // namespace UKControllerPlugin::Pdc
