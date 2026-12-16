#include "pdc/PdcRequest.h"
#include "pdc/PdcRequestCollection.h"
#include "pdc/PdcStatusTagItem.h"
#include "tag/TagData.h"

using UKControllerPlugin::Pdc::PdcRequest;
using UKControllerPlugin::Pdc::PdcRequestCollection;
using UKControllerPlugin::Pdc::PdcStatusTagItem;

namespace UKControllerPluginTest::Pdc {
    class PdcStatusTagItemTest : public testing::Test
    {
        public:
        PdcStatusTagItemTest() : requests(std::make_shared<PdcRequestCollection>()), tagItem(requests)
        {
            ON_CALL(mockFlightplan, GetCallsign).WillByDefault(testing::Return("BAW123"));
        }

        auto GetTagData() -> UKControllerPlugin::Tag::TagData
        {
            return {
                this->mockFlightplan,
                this->mockRadarTarget,
                134,
                EuroScopePlugIn::TAG_DATA_CORRELATED,
                this->itemString,
                &this->euroscopeColourCode,
                &this->tagColour,
                &this->fontSize};
        }

        void ExpectTagData(const std::string& status, const std::string& expectedString, COLORREF expectedColour)
        {
            requests->Add(std::make_shared<PdcRequest>(1, "BAW123", "EGLL", status));
            auto tagData = GetTagData();
            tagItem.SetTagItemData(tagData);
            EXPECT_EQ(expectedString, tagData.GetItemString());
            EXPECT_EQ(expectedColour, tagData.GetTagColour());
        }

        double fontSize = 24.1;
        COLORREF tagColour = RGB(255, 255, 255);
        int euroscopeColourCode = EuroScopePlugIn::TAG_COLOR_ASSUMED;
        char itemString[16] = "";
        testing::NiceMock<Euroscope::MockEuroScopeCFlightPlanInterface> mockFlightplan;
        testing::NiceMock<Euroscope::MockEuroScopeCRadarTargetInterface> mockRadarTarget;
        std::shared_ptr<PdcRequestCollection> requests;
        PdcStatusTagItem tagItem;
    };

    TEST_F(PdcStatusTagItemTest, ItHasATagItemDescription)
    {
        EXPECT_EQ("PDC Status", tagItem.GetTagItemDescription(134));
    }

    TEST_F(PdcStatusTagItemTest, ItShowsRequested)
    {
        ExpectTagData(PdcRequest::STATUS_REQUESTED, "R", RGB(255, 255, 0));
    }

    TEST_F(PdcStatusTagItemTest, ItShowsStandby)
    {
        ExpectTagData(PdcRequest::STATUS_STANDBY, "S", RGB(255, 255, 0));
    }

    TEST_F(PdcStatusTagItemTest, ItShowsClearanceSent)
    {
        ExpectTagData(PdcRequest::STATUS_CLEARANCE_SENT, "V", RGB(255, 255, 0));
    }

    TEST_F(PdcStatusTagItemTest, ItShowsAcknowledged)
    {
        ExpectTagData(PdcRequest::STATUS_ACKNOWLEDGED, "V", RGB(0, 176, 0));
    }

    TEST_F(PdcStatusTagItemTest, ItShowsNoneForVoice)
    {
        ExpectTagData("voice", "-", RGB(130, 130, 130));
    }

    TEST_F(PdcStatusTagItemTest, ItShowsNoneWithoutRequest)
    {
        auto tagData = GetTagData();
        tagItem.SetTagItemData(tagData);
        EXPECT_EQ("-", tagData.GetItemString());
        EXPECT_EQ(RGB(130, 130, 130), tagData.GetTagColour());
    }
} // namespace UKControllerPluginTest::Pdc
