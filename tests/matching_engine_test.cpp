#include "matching_engine.h"

#include <gtest/gtest.h>

#include <vector>

class RecordingMessageHub : public MessageHub {
public:
    void SendFill(Fill& fill) override { fills.push_back(fill); }
    void SendCancel(Cancel& cancel) override { cancels.push_back(cancel); }
    void SendOrderAck(OrderAck& ack) override { acks.push_back(ack); }

    std::vector<Fill> fills;
    std::vector<Cancel> cancels;
    std::vector<OrderAck> acks;
};

TEST(MatchingEngineTest, AcknowledgesLimitOrderThatRests)
{
    RecordingMessageHub hub;
    MatchingEngine engine(&hub);
    Order order{1, Side::Buy, 100, 10};

    engine.submit_new_order(order);

    ASSERT_EQ(hub.acks.size(), 1U);
    EXPECT_EQ(hub.acks[0].order_id, 1);
    EXPECT_EQ(hub.acks[0].side, Side::Buy);
    EXPECT_EQ(hub.acks[0].price, 100);
    EXPECT_EQ(hub.acks[0].quantity, 10);
    EXPECT_TRUE(hub.fills.empty());
    EXPECT_TRUE(hub.cancels.empty());
}

TEST(MatchingEngineTest, SendsFillForBothOrdersWhenIncomingOrderCrosses)
{
    RecordingMessageHub hub;
    MatchingEngine engine(&hub);
    Order buy{1, Side::Buy, 100, 10};
    Order sell{2, Side::Sell, 99, 4};

    engine.submit_new_order(buy);
    engine.submit_new_order(sell);

    ASSERT_EQ(hub.fills.size(), 2U);
    EXPECT_EQ(hub.fills[0].order_id, 2);
    EXPECT_EQ(hub.fills[0].contra_order_id, 1);
    EXPECT_EQ(hub.fills[0].side, Side::Sell);
    EXPECT_EQ(hub.fills[0].price, 100);
    EXPECT_EQ(hub.fills[0].quantity, 4);
    EXPECT_EQ(hub.fills[1].order_id, 1);
    EXPECT_EQ(hub.fills[1].contra_order_id, 2);
    EXPECT_EQ(hub.fills[1].side, Side::Buy);
    EXPECT_EQ(hub.fills[1].price, 100);
    EXPECT_EQ(hub.fills[1].quantity, 4);
    ASSERT_EQ(hub.acks.size(), 1U);
    EXPECT_EQ(hub.acks[0].order_id, 1);
}

TEST(MatchingEngineTest, RestsUnfilledRemainderAfterPartialMatch)
{
    RecordingMessageHub hub;
    MatchingEngine engine(&hub);
    Order sell{1, Side::Sell, 100, 3};
    Order buy{2, Side::Buy, 105, 8};
    Order later_sell{3, Side::Sell, 104, 5};

    engine.submit_new_order(sell);
    engine.submit_new_order(buy);
    engine.submit_new_order(later_sell);

    ASSERT_EQ(hub.acks.size(), 2U);
    EXPECT_EQ(hub.acks[0].order_id, 1);
    EXPECT_EQ(hub.acks[0].quantity, 3);
    EXPECT_EQ(hub.acks[1].order_id, 2);
    EXPECT_EQ(hub.acks[1].quantity, 5);
    ASSERT_EQ(hub.fills.size(), 4U);
    EXPECT_EQ(hub.fills[0].order_id, 2);
    EXPECT_EQ(hub.fills[0].contra_order_id, 1);
    EXPECT_EQ(hub.fills[0].quantity, 3);
    EXPECT_EQ(hub.fills[2].order_id, 3);
    EXPECT_EQ(hub.fills[2].contra_order_id, 2);
    EXPECT_EQ(hub.fills[2].price, 105);
    EXPECT_EQ(hub.fills[2].quantity, 5);
}

TEST(MatchingEngineTest, CancelsRestingOrder)
{
    RecordingMessageHub hub;
    MatchingEngine engine(&hub);
    Order buy{1, Side::Buy, 100, 10};

    engine.submit_new_order(buy);
    engine.cancel_existing_order(buy);

    ASSERT_EQ(hub.cancels.size(), 1U);
    EXPECT_EQ(hub.cancels[0].order_id, 1);

    Order sell{2, Side::Sell, 99, 10};
    engine.submit_new_order(sell);

    EXPECT_TRUE(hub.fills.empty());
    ASSERT_EQ(hub.acks.size(), 2U);
    EXPECT_EQ(hub.acks[1].order_id, 2);
}

TEST(MatchingEngineTest, MatchesRestingOrdersByPriceThenTimePriority)
{
    RecordingMessageHub hub;
    MatchingEngine engine(&hub);
    Order sell_at_101{1, Side::Sell, 101, 1};
    Order first_sell_at_100{2, Side::Sell, 100, 1};
    Order second_sell_at_100{3, Side::Sell, 100, 1};
    Order buy{4, Side::Buy, 105, 3};

    engine.submit_new_order(sell_at_101);
    engine.submit_new_order(first_sell_at_100);
    engine.submit_new_order(second_sell_at_100);
    engine.submit_new_order(buy);

    ASSERT_EQ(hub.fills.size(), 6U);
    EXPECT_EQ(hub.fills[0].order_id, 4);
    EXPECT_EQ(hub.fills[0].contra_order_id, 2);
    EXPECT_EQ(hub.fills[0].price, 100);
    EXPECT_EQ(hub.fills[2].order_id, 4);
    EXPECT_EQ(hub.fills[2].contra_order_id, 3);
    EXPECT_EQ(hub.fills[2].price, 100);
    EXPECT_EQ(hub.fills[4].order_id, 4);
    EXPECT_EQ(hub.fills[4].contra_order_id, 1);
    EXPECT_EQ(hub.fills[4].price, 101);
}
