#include "BootstrapProviderCollection.h"
#include "BootstrapProviderCollectionFactory.h"
#include "approach/ApproachBootstrapProvider.h"
#include "ecfmp/ECFMPBootstrapProvider.h"
#include "intention/IntentionCodeBootstrapProvider.h"
#include "pdc/PdcBootstrapProvider.h"

namespace UKControllerPlugin::Bootstrap {
    auto Make() -> std::unique_ptr<BootstrapProviderCollection>
    {
        auto collection = std::make_unique<BootstrapProviderCollection>();
        collection->AddProvider(std::make_unique<Approach::ApproachBootstrapProvider>());
        collection->AddProvider(std::make_unique<ECFMP::ECFMPBootstrapProvider>());
        collection->AddProvider(std::make_unique<IntentionCode::IntentionCodeBootstrapProvider>());
        collection->AddProvider(std::make_unique<Pdc::PdcBootstrapProvider>());

        return collection;
    }
} // namespace UKControllerPlugin::Bootstrap
