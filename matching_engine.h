#ifndef MATCHING_ENGINE_H
#define MATCHING_ENGINE_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>

enum class Side {
    Buy,
    Sell
};

struct Order {
    std::int64_t order_id;
    Side side;
    int price;
    int quantity;
};

struct Fill {
    std::int64_t order_id;
    std::int64_t contra_order_id;
    Side side;
    int price;
    int quantity;
};

struct Cancel {
    std::int64_t order_id;
};

struct OrderAck {
    std::int64_t order_id;
    Side side;
    int price;
    int quantity;
};

struct MessageHub {
    virtual ~MessageHub() = default;

    virtual void SendFill(Fill& fill) = 0;
    virtual void SendCancel(Cancel& cancel) = 0;
    virtual void SendOrderAck(OrderAck& ack) = 0;
};

class MatchingEngine {
    struct RestingOrder {
        Order order;
        std::uint64_t sequence;
    };

    using BidBook = std::map<int, std::deque<RestingOrder>, std::greater<int>>;
    using AskBook = std::map<int, std::deque<RestingOrder>>;

    MessageHub* message_hub_;
    BidBook bids_;
    AskBook asks_;
    std::uint64_t next_sequence_ = 0;

public:
    explicit MatchingEngine(MessageHub* message_hub)
        : message_hub_(message_hub)
    {
    }

    void submit_new_order(Order& order)
    {
        Order incoming = order;

        if (incoming.side == Side::Buy) {
            match_buy(incoming);
        } else {
            match_sell(incoming);
        }

        order.quantity = incoming.quantity;
        if (incoming.quantity > 0) {
            rest_order(incoming);
            send_order_ack(incoming);
        }
    }

    void cancel_existing_order(Order& order)
    {
        if (cancel_order(bids_, order.order_id) || cancel_order(asks_, order.order_id)) {
            Cancel cancel{order.order_id};
            message_hub_->SendCancel(cancel);
        }
    }

private:
    void match_buy(Order& incoming)
    {
        while (incoming.quantity > 0 && !asks_.empty()) {
            auto best_level = asks_.begin();
            if (best_level->first > incoming.price) {
                break;
            }

            match_at_level(incoming, best_level->second);
            if (best_level->second.empty()) {
                asks_.erase(best_level);
            }
        }
    }

    void match_sell(Order& incoming)
    {
        while (incoming.quantity > 0 && !bids_.empty()) {
            auto best_level = bids_.begin();
            if (best_level->first < incoming.price) {
                break;
            }

            match_at_level(incoming, best_level->second);
            if (best_level->second.empty()) {
                bids_.erase(best_level);
            }
        }
    }

    void match_at_level(Order& incoming, std::deque<RestingOrder>& resting_orders)
    {
        while (incoming.quantity > 0 && !resting_orders.empty()) {
            RestingOrder& resting = resting_orders.front();
            const int fill_quantity = std::min(incoming.quantity, resting.order.quantity);
            const int fill_price = resting.order.price;

            send_fill(incoming, resting.order, fill_price, fill_quantity);

            incoming.quantity -= fill_quantity;
            resting.order.quantity -= fill_quantity;

            if (resting.order.quantity == 0) {
                resting_orders.pop_front();
            }
        }
    }

    void rest_order(const Order& order)
    {
        RestingOrder resting_order{order, next_sequence_++};
        if (order.side == Side::Buy) {
            bids_[order.price].push_back(resting_order);
        } else {
            asks_[order.price].push_back(resting_order);
        }
    }

    void send_fill(const Order& incoming, const Order& resting, int price, int quantity)
    {
        Fill incoming_fill{incoming.order_id, resting.order_id, incoming.side, price, quantity};
        message_hub_->SendFill(incoming_fill);

        Fill resting_fill{resting.order_id, incoming.order_id, resting.side, price, quantity};
        message_hub_->SendFill(resting_fill);
    }

    void send_order_ack(const Order& order)
    {
        OrderAck ack{order.order_id, order.side, order.price, order.quantity};
        message_hub_->SendOrderAck(ack);
    }

    template <typename Book>
    bool cancel_order(Book& book, std::int64_t order_id)
    {
        for (auto level = book.begin(); level != book.end(); ++level) {
            auto& resting_orders = level->second;
            for (auto order = resting_orders.begin(); order != resting_orders.end(); ++order) {
                if (order->order.order_id == order_id) {
                    resting_orders.erase(order);
                    if (resting_orders.empty()) {
                        book.erase(level);
                    }
                    return true;
                }
            }
        }
        return false;
    }
};

#endif
