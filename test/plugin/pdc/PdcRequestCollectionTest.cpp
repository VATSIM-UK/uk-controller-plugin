#include "pdc/PdcRequest.h"
#include "pdc/PdcRequestCollection.h"

using UKControllerPlugin::Pdc::PdcRequest;
using UKControllerPlugin::Pdc::PdcRequestCollection;

namespace UKControllerPluginTest::Pdc {
    class PdcRequestCollectionTest : public testing::Test
    {
        public:
        PdcRequestCollectionTest()
            : request1(std::make_shared<PdcRequest>(1, "BAW123", "EGLL", PdcRequest::STATUS_REQUESTED)),
              request2(std::make_shared<PdcRequest>(2, "EZY45", "EGKK", PdcRequest::STATUS_STANDBY))
        {
        }

        std::shared_ptr<PdcRequest> request1;
        std::shared_ptr<PdcRequest> request2;
        PdcRequestCollection collection;
    };

    TEST_F(PdcRequestCollectionTest, ItStartsEmpty)
    {
        EXPECT_EQ(0, collection.Count());
    }

    TEST_F(PdcRequestCollectionTest, ItAddsRequests)
    {
        collection.Add(request1);
        collection.Add(request2);
        EXPECT_EQ(2, collection.Count());
        EXPECT_EQ(request1, collection.Get("BAW123"));
        EXPECT_EQ(request2, collection.Get("EZY45"));
    }

    TEST_F(PdcRequestCollectionTest, ItReplacesRequestsWithTheSameId)
    {
        const auto updated = std::make_shared<PdcRequest>(1, "BAW123", "EGLL", PdcRequest::STATUS_STANDBY);
        collection.Add(request1);
        collection.Add(updated);
        EXPECT_EQ(1, collection.Count());
        EXPECT_EQ(updated, collection.Get("BAW123"));
    }

    TEST_F(PdcRequestCollectionTest, ItReturnsNullptrForUnknownCallsign)
    {
        collection.Add(request1);
        EXPECT_EQ(nullptr, collection.Get("EZY45"));
    }

    TEST_F(PdcRequestCollectionTest, ItRemovesRequests)
    {
        collection.Add(request1);
        collection.Add(request2);
        collection.Remove(1);
        EXPECT_EQ(1, collection.Count());
        EXPECT_EQ(nullptr, collection.Get("BAW123"));
    }

    TEST_F(PdcRequestCollectionTest, ItClearsRequests)
    {
        collection.Add(request1);
        collection.Add(request2);
        collection.Clear();
        EXPECT_EQ(0, collection.Count());
    }
} // namespace UKControllerPluginTest::Pdc
