#include "dialog/DialogManager.h"
#include "ownership/AirfieldServiceProviderCollection.h"
#include "pdc/PdcBootstrapProvider.h"
#include "plugin/FunctionCallEventHandler.h"
#include "push/PushEventProcessorCollection.h"
#include "tag/TagItemCollection.h"
#include "test/BootstrapProviderTestCase.h"

using UKControllerPlugin::Pdc::PdcBootstrapProvider;

namespace UKControllerPluginTest::Pdc {
    class PdcBootstrapProviderTest : public BootstrapProviderTestCase
    {
        public:
        PdcBootstrapProviderTest()
        {
            container.dialogManager = std::make_unique<UKControllerPlugin::Dialog::DialogManager>(mockDialogProvider);
            container.pushEventProcessors = std::make_shared<UKControllerPlugin::Push::PushEventProcessorCollection>();
            container.airfieldOwnership =
                std::make_shared<UKControllerPlugin::Ownership::AirfieldServiceProviderCollection>();
            container.windows = std::make_unique<testing::NiceMock<Windows::MockWinApi>>();
        }

        testing::NiceMock<Dialog::MockDialogProvider> mockDialogProvider;
        PdcBootstrapProvider provider;
    };

    TEST_F(PdcBootstrapProviderTest, ItRegistersThePushEventHandler)
    {
        RunBootstrapPlugin(provider);
        EXPECT_EQ(1, container.pushEventProcessors->CountProcessorsForChannel("private-pdc-requests"));
    }

    TEST_F(PdcBootstrapProviderTest, ItRegistersTheStatusTagItem)
    {
        RunBootstrapPlugin(provider);
        EXPECT_TRUE(container.tagHandler->HasHandlerForItemId(134));
    }

    TEST_F(PdcBootstrapProviderTest, ItRegistersTheMenuTagFunction)
    {
        RunBootstrapPlugin(provider);
        EXPECT_TRUE(container.pluginFunctionHandlers->HasTagFunction(9024));
    }

    TEST_F(PdcBootstrapProviderTest, ItRegistersTheMenuCallback)
    {
        RunBootstrapPlugin(provider);
        EXPECT_TRUE(container.pluginFunctionHandlers->HasCallbackByDescription("PDC Action"));
    }

    TEST_F(PdcBootstrapProviderTest, ItRegistersTheClearanceDialog)
    {
        RunBootstrapPlugin(provider);
        EXPECT_TRUE(container.dialogManager->HasDialog(IDD_PDC_CLEARANCE));
    }
} // namespace UKControllerPluginTest::Pdc
