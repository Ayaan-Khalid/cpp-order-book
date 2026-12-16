#include "order_book.hpp"

#include <cstdint>
#include <exception>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace lob
{
    // Test-only access. These functions return const references so the tests
    // can inspect the book without changing its containers.
    struct OrderBookTestAccess
    {
        static const auto& bids(const OrderBook& book)
        {
            return book.bids_;
        }

        static const auto& asks(const OrderBook& book)
        {
            return book.asks_;
        }

        static const auto& index(const OrderBook& book)
        {
            return book.order_index_;
        }

        static const auto& accounted(const OrderBook& book)
        {
            return book.open_notional_;
        }

        static const auto& caps(const OrderBook& book)
        {
            return book.client_notional_limits_;
        }
    };
}

namespace
{
    using Access = lob::OrderBookTestAccess;

    void check(bool condition, const char* message)
    {
        if (!condition)
        {
            throw std::runtime_error(message);
        }
    }

    lob::Order limit(lob::OrderId id, lob::Side side,
                     lob::Price price, lob::Quantity quantity = 100,
                     lob::ClientId client_id = 1)
    {
        return lob::Order{id, side, lob::OrderType::Limit, price, quantity, client_id};
    }

    void check_empty(const lob::OrderBook& book)
    {
        check(Access::bids(book).empty(), "Bid levels should be empty");
        check(Access::asks(book).empty(), "Ask levels should be empty");
        check(Access::index(book).empty(), "Order index should be empty");
    }

    void test_buy_add_and_cancel()
    {
        lob::OrderBook book;
        auto order = limit(1, lob::Side::Buy, 10150);
        check(book.add_order(order).accepted, "Buy should be accepted");

        // The book must own its own copy of the order.
        order.quantity = 7;
        const auto& stored = Access::bids(book).at(10150).front();
        check(stored.id == 1, "Stored ID is wrong");
        check(stored.side == lob::Side::Buy, "Stored side is wrong");
        check(stored.type == lob::OrderType::Limit, "Stored type is wrong");
        check(stored.price == 10150, "Stored price is wrong");
        check(stored.quantity == 100, "Book should own a separate order copy");
        check(Access::asks(book).empty(), "Buy must not create an ask level");
        check(Access::index(book).size() == 1, "Index should contain one order");

        check(book.cancel_order(1), "Existing buy should cancel");
        check(!book.cancel_order(1), "Repeated cancellation should fail");
        check_empty(book);
    }

    void test_sell_add_and_cancel()
    {
        lob::OrderBook book;
        check(book.add_order(limit(2, lob::Side::Sell, 10200, 75)).accepted,
              "Sell should be accepted");
        const auto& stored = Access::asks(book).at(10200).front();
        check(stored.id == 2 && stored.quantity == 75,
              "Sell order contents are wrong");
        check(Access::bids(book).empty(), "Sell must not create a bid level");
        check(book.cancel_order(2), "Existing sell should cancel");
        check_empty(book);
    }

    void test_duplicate_id()
    {
        lob::OrderBook book;
        check(book.add_order(limit(1, lob::Side::Buy, 100)).accepted, "Setup failed");
        check(!book.add_order(limit(1, lob::Side::Buy, 99)).accepted,
              "Duplicate ID on the same side should fail");
        check(!book.add_order(limit(1, lob::Side::Sell, 110)).accepted,
              "Duplicate ID on the opposite side should fail");
        check(Access::index(book).size() == 1, "Duplicate changed the index");
        check(Access::bids(book).size() == 1, "Duplicate created a price level");
        check(Access::asks(book).empty(), "Rejected duplicate created an ask");
        check(Access::bids(book).at(100).size() == 1,
              "Duplicate changed the original order list");
        check(book.cancel_order(1), "Original order should still cancel");
        check_empty(book);
    }

    void test_zero_quantity()
    {
        lob::OrderBook book;
        check(!book.add_order(limit(1, lob::Side::Buy, 100, 0)).accepted,
              "Zero-quantity buy should fail");
        check(!book.add_order(limit(2, lob::Side::Sell, 110, 0)).accepted,
              "Zero-quantity sell should fail");
        check_empty(book);
        check(book.add_order(limit(1, lob::Side::Buy, 100)).accepted,
              "Rejected input must not reserve its ID");
    }

    void test_market_orders_empty_book()
    {
        lob::OrderBook book;
        check(book.add_order(lob::Order{
                  1, lob::Side::Buy, lob::OrderType::Market, 0, 100}).accepted,
              "Market buy should be accepted even with no sellers");
        check_empty(book);
        check(book.add_order(lob::Order{
                  2, lob::Side::Sell, lob::OrderType::Market, 0, 100}).accepted,
              "Market sell should be accepted even with no buyers");
        check(book.trades().empty(), "Empty-book market orders cannot produce trades");
        check(!book.cancel_order(1) && !book.cancel_order(2),
              "Unfilled market orders must not remain active");
        check_empty(book);
    }

    void test_unknown_cancel()
    {
        lob::OrderBook book;
        check(!book.cancel_order(999), "Unknown ID in empty book should fail");
        check_empty(book);
        check(book.add_order(limit(1, lob::Side::Buy, 100)).accepted, "Setup failed");
        check(!book.cancel_order(999), "Unknown ID in populated book should fail");
        check(Access::index(book).size() == 1,
              "Unknown cancellation changed the index");
        check(book.cancel_order(1), "Unknown cancellation damaged existing order");
        check_empty(book);
    }

    void test_cancel_middle_buy()
    {
        lob::OrderBook book;
        check(book.add_order(limit(1, lob::Side::Buy, 100)).accepted, "Setup failed");
        check(book.add_order(limit(2, lob::Side::Buy, 100)).accepted, "Setup failed");
        check(book.add_order(limit(3, lob::Side::Buy, 100)).accepted, "Setup failed");
        check(book.cancel_order(2), "Middle buy should cancel");
        const auto& orders = Access::bids(book).at(100);
        check(orders.size() == 2, "Exactly two buys should remain");
        check(orders.front().id == 1 && orders.back().id == 3,
              "Cancellation changed the remaining buy order sequence");
        check(Access::index(book).size() == 2, "Cancelled ID remains indexed");
        check(book.cancel_order(1), "First buy should still cancel");
        check(Access::bids(book).at(100).front().id == 3,
              "Last buy should remain at its price level");
        check(book.cancel_order(3), "Last buy should still cancel");
        check_empty(book);
    }

    void test_cancel_middle_sell()
    {
        lob::OrderBook book;
        check(book.add_order(limit(1, lob::Side::Sell, 110)).accepted, "Setup failed");
        check(book.add_order(limit(2, lob::Side::Sell, 110)).accepted, "Setup failed");
        check(book.add_order(limit(3, lob::Side::Sell, 110)).accepted, "Setup failed");
        check(book.cancel_order(2), "Middle sell should cancel");
        const auto& orders = Access::asks(book).at(110);
        check(orders.size() == 2, "Exactly two sells should remain");
        check(orders.front().id == 1 && orders.back().id == 3,
              "Cancellation changed the remaining sell order sequence");
        check(book.cancel_order(3), "Last sell should still cancel");
        check(book.cancel_order(1), "First sell should still cancel");
        check_empty(book);
    }

    void test_price_order_and_fifo()
    {
        lob::OrderBook book;
        check(book.add_order(limit(1, lob::Side::Buy, 100)).accepted, "Setup failed");
        check(book.add_order(limit(2, lob::Side::Buy, 102)).accepted, "Setup failed");
        check(book.add_order(limit(3, lob::Side::Buy, 101)).accepted, "Setup failed");
        check(book.add_order(limit(4, lob::Side::Buy, 101)).accepted, "Setup failed");
        check(book.add_order(limit(5, lob::Side::Sell, 110)).accepted, "Setup failed");
        check(book.add_order(limit(6, lob::Side::Sell, 108)).accepted, "Setup failed");
        check(book.add_order(limit(7, lob::Side::Sell, 109)).accepted, "Setup failed");
        check(book.add_order(limit(8, lob::Side::Sell, 109)).accepted, "Setup failed");

        const auto& bids = Access::bids(book);
        const auto& asks = Access::asks(book);
        check(bids.size() == 3 && asks.size() == 3, "Wrong price level count");
        auto bid = bids.begin();
        check(bid->first == 102, "Highest bid should come first");
        ++bid;
        check(bid->first == 101, "Middle bid price is wrong");
        ++bid;
        check(bid->first == 100, "Lowest bid should come last");
        auto ask = asks.begin();
        check(ask->first == 108, "Lowest ask should come first");
        ++ask;
        check(ask->first == 109, "Middle ask price is wrong");
        ++ask;
        check(ask->first == 110, "Highest ask should come last");

        const auto& buy_queue = bids.at(101);
        check(buy_queue.size() == 2, "Buy queue should have two orders");
        check(buy_queue.front().id == 3 && buy_queue.back().id == 4,
              "Buys at the same price must preserve arrival order");
        const auto& sell_queue = asks.at(109);
        check(sell_queue.size() == 2, "Sell queue should have two orders");
        check(sell_queue.front().id == 7 && sell_queue.back().id == 8,
              "Sells at the same price must preserve arrival order");
    }

    void test_remove_price_level()
    {
        lob::OrderBook book;
        check(book.add_order(limit(1, lob::Side::Buy, 100)).accepted, "Setup failed");
        check(book.add_order(limit(2, lob::Side::Buy, 101)).accepted, "Setup failed");
        check(book.add_order(limit(3, lob::Side::Sell, 110)).accepted, "Setup failed");
        check(book.add_order(limit(4, lob::Side::Sell, 111)).accepted, "Setup failed");
        check(book.cancel_order(2), "Best bid should cancel");
        check(book.cancel_order(3), "Best ask should cancel");
        check(Access::bids(book).count(101) == 0, "Empty bid level remains");
        check(Access::asks(book).count(110) == 0, "Empty ask level remains");
        check(Access::bids(book).size() == 1, "Unrelated bid level was removed");
        check(Access::asks(book).size() == 1, "Unrelated ask level was removed");
        check(Access::bids(book).begin()->first == 100, "Wrong remaining best bid");
        check(Access::asks(book).begin()->first == 111, "Wrong remaining best ask");
        check(book.cancel_order(1), "Remaining buy should cancel");
        check(book.cancel_order(4), "Remaining sell should cancel");
        check_empty(book);
    }

    void test_reuse_id_and_price_level()
    {
        lob::OrderBook book;
        check(book.add_order(limit(1, lob::Side::Buy, 100)).accepted, "Setup failed");
        check(book.cancel_order(1), "Initial cancel failed");
        check(book.add_order(limit(1, lob::Side::Buy, 100)).accepted,
              "Cancelled ID and removed price level should be reusable");
        check(book.cancel_order(1), "Re-added order should cancel");
        check(book.add_order(limit(1, lob::Side::Sell, 110)).accepted,
              "Cancelled ID should be reusable on the opposite side");
        check(book.cancel_order(1), "Reused ID on opposite side should cancel");
        check_empty(book);
    }

    void test_index_locations()
    {
        lob::OrderBook book;
        check(book.add_order(limit(1, lob::Side::Buy, 100)).accepted, "Setup failed");
        check(book.add_order(limit(2, lob::Side::Buy, 100)).accepted, "Setup failed");
        check(book.add_order(limit(3, lob::Side::Sell, 110)).accepted, "Setup failed");
        const auto& index = Access::index(book);
        check(index.size() == 3, "All orders must be indexed");
        const auto& first = index.at(1);
        const auto& second = index.at(2);
        const auto& third = index.at(3);
        check(first.side == lob::Side::Buy && first.price == 100,
              "First buy location has wrong side or price");
        check(second.side == lob::Side::Buy && second.price == 100,
              "Second buy location has wrong side or price");
        check(third.side == lob::Side::Sell && third.price == 110,
              "Sell location has wrong side or price");
        const auto& buys = Access::bids(book).at(100);
        const auto& sells = Access::asks(book).at(110);
        check(first.position == buys.begin(), "First buy iterator is wrong");
        check(second.position == std::next(buys.begin()),
              "Second buy iterator is wrong");
        check(third.position == sells.begin(), "Sell iterator is wrong");
    }
    // The Day 4 scenarios run twice: once with an incoming buy and once
    // with an incoming sell. Trade IDs must always be buy ID, then sell ID.
    lob::Side opposite(lob::Side side)
    {
        return side == lob::Side::Buy ? lob::Side::Sell : lob::Side::Buy;
    }

    const lob::Order& stored_order(const lob::OrderBook& book, lob::OrderId id)
    {
        return *Access::index(book).at(id).position;
    }

    void check_trade(const lob::Trade& trade, lob::Side incoming_side,
                     lob::OrderId incoming_id, lob::OrderId resting_id,
                     lob::Price price, lob::Quantity quantity)
    {
        const auto buy_id = incoming_side == lob::Side::Buy ? incoming_id : resting_id;
        const auto sell_id = incoming_side == lob::Side::Sell ? incoming_id : resting_id;
        check(trade.buy_id == buy_id, "Trade has wrong buy ID");
        check(trade.sell_id == sell_id, "Trade has wrong sell ID");
        check(trade.price == price, "Trade has wrong execution price");
        check(trade.quantity == quantity, "Trade has wrong quantity");
    }

    void test_non_crossing_orders()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price incoming_price = side == lob::Side::Buy ? 99 : 101;
            check(book.add_order(limit(1, opposite(side), 100)).accepted, "Setup failed");
            check(book.add_order(limit(2, side, incoming_price)).accepted, "Order should be accepted");
            check(book.trades().empty(), "Non-crossing orders must not trade");
            check(Access::bids(book).size() == 1 && Access::asks(book).size() == 1,
                  "Non-crossing orders should remain on both sides");
            check(Access::index(book).size() == 2, "Both orders should be indexed");
            check(book.cancel_order(1) && book.cancel_order(2), "Both orders should cancel");
            check_empty(book);
        }
    }

    void test_exact_fill_and_filled_id_reuse()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.add_order(limit(1, opposite(side), 100, 40)).accepted, "Setup failed");
            check(book.add_order(limit(2, side, 100, 40)).accepted, "Crossing order should be accepted");
            check(book.trades().size() == 1, "Exact fill should create one trade");
            check_trade(book.trades().at(0), side, 2, 1, 100, 40);
            check_empty(book);
            check(!book.cancel_order(1) && !book.cancel_order(2),
                  "Fully filled IDs must not remain active");

            // This book only requires IDs to be unique among active orders.
            check(book.add_order(limit(1, opposite(side), 100, 10)).accepted,
                  "Fully filled resting ID should be reusable");
            check(book.add_order(limit(2, side, 100, 10)).accepted,
                  "Fully filled incoming ID should be reusable");
            check(book.trades().size() == 2, "Trade history should accumulate");
            check_trade(book.trades().at(1), side, 2, 1, 100, 10);
            check_empty(book);
        }
    }

    void test_execution_at_resting_price()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price incoming_price = side == lob::Side::Buy ? 105 : 95;
            check(book.add_order(limit(1, opposite(side), 100, 40)).accepted, "Setup failed");
            check(book.add_order(limit(2, side, incoming_price, 40)).accepted, "Crossing order failed");
            check(book.trades().size() == 1, "Expected one trade");
            check_trade(book.trades().at(0), side, 2, 1, 100, 40);
            check_empty(book);
        }
    }

    void test_partial_resting_order()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.add_order(limit(1, opposite(side), 100, 100)).accepted, "Setup failed");
            check(book.add_order(limit(2, side, 100, 40)).accepted, "Crossing order failed");
            check(book.trades().size() == 1, "Expected one trade");
            check_trade(book.trades().at(0), side, 2, 1, 100, 40);
            check(Access::index(book).size() == 1, "Only resting remainder should be indexed");
            check(stored_order(book, 1).quantity == 60, "Resting quantity should be 60");
            check(!book.cancel_order(2), "Filled incoming order must not rest");
            check(book.cancel_order(1), "Partially filled resting order should cancel");
            check_empty(book);
            check(book.trades().size() == 1, "Cancellation must not erase trade history");
        }
    }

    void test_incoming_remainder_and_caller_copy()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price incoming_price = side == lob::Side::Buy ? 105 : 95;
            check(book.add_order(limit(1, opposite(side), 100, 40)).accepted, "Setup failed");
            const auto incoming = limit(2, side, incoming_price, 100);
            check(book.add_order(incoming).accepted, "Partially filled incoming order should be accepted");
            check(incoming.quantity == 100 && incoming.price == incoming_price,
                  "Matching must not modify the caller's order");
            check(book.trades().size() == 1, "Expected one trade");
            check_trade(book.trades().at(0), side, 2, 1, 100, 40);
            check(Access::index(book).size() == 1, "Only incoming remainder should be indexed");
            const auto& remaining = stored_order(book, 2);
            check(remaining.quantity == 60, "Store only unfilled incoming quantity");
            check(remaining.price == incoming_price && remaining.side == side,
                  "Remainder should rest on its original side at its limit price");
            check(Access::index(book).at(2).price == incoming_price,
                  "Remainder index should use its limit price");
            if (side == lob::Side::Buy)
            {
                check(Access::asks(book).empty(), "Filled ask level should be removed");
                check(Access::bids(book).at(incoming_price).front().id == 2,
                      "Buy remainder stored at wrong level");
            }
            else
            {
                check(Access::bids(book).empty(), "Filled bid level should be removed");
                check(Access::asks(book).at(incoming_price).front().id == 2,
                      "Sell remainder stored at wrong level");
            }
            check(!book.cancel_order(1), "Filled resting order must leave the index");
            check(book.cancel_order(2), "Incoming remainder should cancel");
            check_empty(book);
        }
    }

    void test_matching_price_priority()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price best = side == lob::Side::Buy ? 101 : 102;
            const lob::Price middle = side == lob::Side::Buy ? 102 : 101;
            const lob::Price worst = side == lob::Side::Buy ? 103 : 100;
            // Worse price arrives first: price priority must beat arrival time.
            check(book.add_order(limit(1, opposite(side), worst, 30)).accepted, "Setup failed");
            check(book.add_order(limit(2, opposite(side), best, 20)).accepted, "Setup failed");
            check(book.add_order(limit(3, opposite(side), middle, 30)).accepted, "Setup failed");
            check(book.add_order(limit(4, side, worst, 75)).accepted, "Crossing order failed");
            check(book.trades().size() == 3, "Should sweep three price levels");
            check_trade(book.trades().at(0), side, 4, 2, best, 20);
            check_trade(book.trades().at(1), side, 4, 3, middle, 30);
            check_trade(book.trades().at(2), side, 4, 1, worst, 25);
            check(Access::index(book).size() == 1, "Only final resting remainder should remain");
            check(stored_order(book, 1).quantity == 5, "Final resting quantity should be 5");
            check(book.cancel_order(1), "Final resting remainder should cancel");
            check_empty(book);
        }
    }

    void test_matching_time_priority()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            // IDs deliberately differ from arrival order.
            check(book.add_order(limit(30, opposite(side), 100, 20)).accepted, "Setup failed");
            check(book.add_order(limit(10, opposite(side), 100, 30)).accepted, "Setup failed");
            check(book.add_order(limit(20, opposite(side), 100, 40)).accepted, "Setup failed");
            check(book.add_order(limit(99, side, 100, 60)).accepted, "Crossing order failed");
            check(book.trades().size() == 3, "Should trade with three resting orders");
            check_trade(book.trades().at(0), side, 99, 30, 100, 20);
            check_trade(book.trades().at(1), side, 99, 10, 100, 30);
            check_trade(book.trades().at(2), side, 99, 20, 100, 10);
            check(Access::index(book).size() == 1, "Only last resting order should remain");
            check(stored_order(book, 20).quantity == 30, "Wrong final resting quantity");
            check(book.cancel_order(20), "Final resting order should cancel");
            check_empty(book);
        }
    }

    void test_partial_fill_keeps_priority_and_history()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.add_order(limit(1, opposite(side), 100, 100)).accepted, "Setup failed");
            check(book.add_order(limit(2, opposite(side), 100, 100)).accepted, "Setup failed");
            check(book.add_order(limit(3, side, 100, 40)).accepted, "First crossing order failed");
            check(stored_order(book, 1).quantity == 60, "First order should retain 60");
            check(book.add_order(limit(4, side, 100, 80)).accepted, "Second crossing order failed");
            check(book.trades().size() == 3, "History must keep trades from both incoming orders");
            check_trade(book.trades().at(0), side, 3, 1, 100, 40);
            check_trade(book.trades().at(1), side, 4, 1, 100, 60);
            check_trade(book.trades().at(2), side, 4, 2, 100, 20);
            check(Access::index(book).size() == 1, "Only second resting order should remain");
            check(stored_order(book, 2).quantity == 80, "Second order should retain 80");
            check(book.cancel_order(2), "Remaining order should cancel");
            check_empty(book);
        }
    }

    void test_stop_at_limit_price()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price acceptable = side == lob::Side::Buy ? 101 : 102;
            const lob::Price limit_price = side == lob::Side::Buy ? 102 : 101;
            const lob::Price unacceptable = side == lob::Side::Buy ? 103 : 100;
            check(book.add_order(limit(1, opposite(side), acceptable, 40)).accepted, "Setup failed");
            check(book.add_order(limit(2, opposite(side), unacceptable, 100)).accepted, "Setup failed");
            check(book.add_order(limit(3, side, limit_price, 100)).accepted, "Incoming order failed");
            check(book.trades().size() == 1, "Must stop before an unacceptable price");
            check_trade(book.trades().at(0), side, 3, 1, acceptable, 40);
            check(Access::index(book).size() == 2, "Both non-crossing remainders should remain");
            check(stored_order(book, 2).quantity == 100, "Unacceptable resting order was modified");
            check(stored_order(book, 3).quantity == 60, "Incoming remainder should be 60");
            check(book.cancel_order(2) && book.cancel_order(3), "Remaining orders should cancel");
            check_empty(book);
        }
    }

    void test_opposite_side_exhausted()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price best = side == lob::Side::Buy ? 100 : 102;
            const lob::Price incoming_price = side == lob::Side::Buy ? 102 : 100;
            check(book.add_order(limit(1, opposite(side), best, 20)).accepted, "Setup failed");
            check(book.add_order(limit(2, opposite(side), 101, 30)).accepted, "Setup failed");
            check(book.add_order(limit(3, side, incoming_price, 100)).accepted, "Incoming order failed");
            check(book.trades().size() == 2, "Should fill both resting orders");
            check_trade(book.trades().at(0), side, 3, 1, best, 20);
            check_trade(book.trades().at(1), side, 3, 2, 101, 30);
            check(Access::index(book).size() == 1, "Only incoming remainder should be active");
            check(stored_order(book, 3).quantity == 50, "Incoming remainder should be 50");
            if (side == lob::Side::Buy)
            {
                check(Access::asks(book).empty(), "All ask levels should be removed");
            }
            else
            {
                check(Access::bids(book).empty(), "All bid levels should be removed");
            }
            check(book.cancel_order(3), "Remaining incoming order should cancel");
            check_empty(book);
        }
    }

    void test_rejections_before_matching()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            // Establish existing history to catch accidental clearing on rejection.
            check(book.add_order(limit(10, opposite(side), 100, 10)).accepted, "Setup failed");
            check(book.add_order(limit(11, side, 100, 10)).accepted, "Setup failed");
            check(book.trades().size() == 1, "Setup trade is missing");
            check(book.add_order(limit(1, opposite(side), 100, 100)).accepted, "Setup failed");
            const lob::Price crossing_price = side == lob::Side::Buy ? 101 : 99;
            check(!book.add_order(limit(1, side, crossing_price, 50)).accepted,
                  "Duplicate ID must be rejected before matching");
            check(!book.add_order(limit(2, side, crossing_price, 0)).accepted,
                  "Zero quantity must be rejected before matching");
            check(!book.add_order(lob::Order{
                      3, side, static_cast<lob::OrderType>(255), crossing_price, 50}).accepted,
                  "Unsupported order type must be rejected before matching");
            check(!book.cancel_order(999), "Unknown cancellation should fail");
            check(book.trades().size() == 1, "Rejected commands changed trade history");
            check_trade(book.trades().at(0), side, 11, 10, 100, 10);
            check(Access::index(book).size() == 1, "Rejected commands changed active IDs");
            check(stored_order(book, 1).quantity == 100, "Rejected order consumed liquidity");
            check(book.cancel_order(1), "Original resting order should still cancel");
            check_empty(book);
        }
    }

    void test_remainder_can_trade_later()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price remainder_price = side == lob::Side::Buy ? 101 : 99;
            check(book.add_order(limit(1, opposite(side), 100, 40)).accepted, "Setup failed");
            check(book.add_order(limit(2, side, remainder_price, 100)).accepted, "Incoming order failed");
            check(book.add_order(limit(3, opposite(side), remainder_price, 20)).accepted,
                  "Later order should trade with the remainder");
            check(book.trades().size() == 2, "Expected two trades across successive submissions");
            check_trade(book.trades().at(0), side, 2, 1, 100, 40);
            check_trade(book.trades().at(1), opposite(side), 3, 2, remainder_price, 20);
            check(Access::index(book).size() == 1, "Only twice-partially-filled order should remain");
            check(stored_order(book, 2).quantity == 40, "Final remainder should be 40");
            check(book.cancel_order(2), "Twice-partially-filled order should cancel");
            check_empty(book);
        }
    }
    void test_market_exact_fill_ignores_price()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.add_order(limit(1, opposite(side), 100, 40)).accepted, "Setup failed");
            // Deliberately use a price that would not cross as a limit order.
            const lob::Price ignored_price = side == lob::Side::Buy ? 0 : 1000;
            const lob::Order incoming{
                2, side, lob::OrderType::Market, ignored_price, 40
            };
            check(book.add_order(incoming).accepted, "Market order should be accepted");
            check(book.trades().size() == 1, "Expected one market trade");
            check_trade(book.trades().at(0), side, 2, 1, 100, 40);
            check(incoming.quantity == 40 && incoming.price == ignored_price,
                  "Market matching must preserve the caller's order");
            check_empty(book);
        }
    }

    void test_market_partial_resting_order()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.add_order(limit(1, opposite(side), 100, 100)).accepted, "Setup failed");
            check(book.add_order(lob::Order{
                      2, side, lob::OrderType::Market, 0, 40}).accepted,
                  "Market order should be accepted");
            check(book.trades().size() == 1, "Expected one trade");
            check_trade(book.trades().at(0), side, 2, 1, 100, 40);
            check(Access::index(book).size() == 1, "Only resting remainder should be indexed");
            check(stored_order(book, 1).quantity == 60, "Resting remainder should be 60");
            check(!book.cancel_order(2), "Filled market order must not remain active");
            check(book.cancel_order(1), "Resting remainder should remain cancellable");
            check_empty(book);
        }
    }

    void test_market_price_and_time_priority()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price best = side == lob::Side::Buy ? 100 : 102;
            const lob::Price worse = side == lob::Side::Buy ? 102 : 100;
            // Worse price arrives first; IDs do not represent arrival order.
            check(book.add_order(limit(10, opposite(side), worse, 40)).accepted, "Setup failed");
            check(book.add_order(limit(30, opposite(side), best, 20)).accepted, "Setup failed");
            check(book.add_order(limit(20, opposite(side), best, 30)).accepted, "Setup failed");
            check(book.add_order(lob::Order{
                      99, side, lob::OrderType::Market, 0, 75}).accepted,
                  "Market order should sweep resting orders");
            check(book.trades().size() == 3, "Expected three trades across two levels");
            check_trade(book.trades().at(0), side, 99, 30, best, 20);
            check_trade(book.trades().at(1), side, 99, 20, best, 30);
            check_trade(book.trades().at(2), side, 99, 10, worse, 25);
            check(Access::index(book).size() == 1, "Only final resting order should remain");
            check(stored_order(book, 10).quantity == 15, "Final resting remainder should be 15");
            check(book.cancel_order(10), "Final resting remainder should cancel");
            check_empty(book);
        }
    }

    void test_market_discards_unfilled_quantity()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price best = side == lob::Side::Buy ? 100 : 102;
            check(book.add_order(limit(1, opposite(side), best, 20)).accepted, "Setup failed");
            check(book.add_order(limit(2, opposite(side), 101, 30)).accepted, "Setup failed");
            check(book.add_order(lob::Order{
                      3, side, lob::OrderType::Market, 0, 100}).accepted,
                  "Partially filled market order should be accepted");
            check(book.trades().size() == 2, "Available liquidity should create two trades");
            check_trade(book.trades().at(0), side, 3, 1, best, 20);
            check_trade(book.trades().at(1), side, 3, 2, 101, 30);
            check_empty(book);
            check(!book.cancel_order(3), "Unfilled market remainder must not be active");

            check(book.add_order(limit(4, opposite(side), 100, 50)).accepted, "Later order failed");
            check(book.trades().size() == 2,
                  "Discarded market remainder must not trade with future orders");
            check(stored_order(book, 4).quantity == 50, "Later order should remain untouched");
            check(book.cancel_order(4), "Later order should cancel");
            check_empty(book);
        }
    }

    void test_market_preserves_same_side_orders()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price same_side_price = side == lob::Side::Buy ? 90 : 110;
            check(book.add_order(limit(1, side, same_side_price, 100)).accepted, "Setup failed");
            check(book.add_order(limit(2, opposite(side), 100, 40)).accepted, "Setup failed");
            check(book.add_order(lob::Order{
                      3, side, lob::OrderType::Market, 0, 100}).accepted,
                  "Market order should be accepted");
            check(book.trades().size() == 1, "Market order must trade only with opposite side");
            check_trade(book.trades().at(0), side, 3, 2, 100, 40);
            check(Access::index(book).size() == 1, "Only original same-side order should remain");
            check(stored_order(book, 1).quantity == 100,
                  "Market order must not consume or merge into same-side orders");
            check(book.cancel_order(1), "Original same-side order should cancel");
            check_empty(book);
        }
    }

    void test_invalid_market_orders_and_id_reuse()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.add_order(limit(1, opposite(side), 100, 100)).accepted, "Setup failed");
            check(!book.add_order(lob::Order{
                      1, side, lob::OrderType::Market, 0, 50}).accepted,
                  "Duplicate market ID must be rejected before matching");
            check(!book.add_order(lob::Order{
                      2, side, lob::OrderType::Market, 0, 0}).accepted,
                  "Zero-quantity market order must be rejected");
            check(book.trades().empty(), "Rejected market orders must not trade");
            check(Access::index(book).size() == 1, "Rejected markets changed the index");
            check(stored_order(book, 1).quantity == 100, "Rejected markets consumed liquidity");

            check(book.add_order(lob::Order{
                      2, side, lob::OrderType::Market, 0, 100}).accepted,
                  "Rejected market ID should be available for a valid order");
            check(book.trades().size() == 1, "Valid retry should produce a trade");
            check_trade(book.trades().at(0), side, 2, 1, 100, 100);
            check_empty(book);

            check(book.add_order(lob::Order{
                      2, side, lob::OrderType::Market, 0, 50}).accepted,
                  "Filled market ID should be reusable under active-ID uniqueness");
            check(book.trades().size() == 1, "Empty-book retry must not add a trade");
            check_empty(book);
        }
    }
    void test_replace_unknown_order()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(!book.replace_order(999, 100, 50).accepted, "Unknown ID in empty book should fail");
            check_empty(book);
            check(book.add_order(limit(1, side, 100, 100)).accepted, "Setup failed");
            check(!book.replace_order(999, 101, 50).accepted, "Unknown ID in populated book should fail");
            check(Access::index(book).size() == 1, "Unknown replacement changed active IDs");
            const auto& original = stored_order(book, 1);
            check(original.price == 100 && original.quantity == 100 && original.side == side,
                  "Unknown replacement changed an existing order");
            check(book.trades().empty(), "Unknown replacement must not create trades");
            check(book.cancel_order(1), "Original order should still cancel");
            check_empty(book);
        }
    }

    void test_replace_zero_preserves_original()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price crossing_price = side == lob::Side::Buy ? 110 : 90;
            check(book.add_order(limit(1, side, 100, 100)).accepted, "Setup failed");
            check(book.add_order(limit(2, side, 100, 50)).accepted, "Setup failed");
            check(book.add_order(limit(3, opposite(side), crossing_price, 40)).accepted, "Setup failed");
            check(!book.replace_order(1, crossing_price, 0).accepted,
                  "Zero-quantity replacement must fail before cancelling");
            check(Access::index(book).size() == 3, "Rejected replacement changed active IDs");
            check(stored_order(book, 1).price == 100 && stored_order(book, 1).quantity == 100,
                  "Rejected replacement must preserve original price and quantity");
            if (side == lob::Side::Buy)
            {
                const auto& queue = Access::bids(book).at(100);
                check(queue.front().id == 1 && queue.back().id == 2,
                      "Rejected replacement must preserve buy priority");
            }
            else
            {
                const auto& queue = Access::asks(book).at(100);
                check(queue.front().id == 1 && queue.back().id == 2,
                      "Rejected replacement must preserve sell priority");
            }
            check(book.trades().empty(), "Rejected replacement must not trade");
            check(book.cancel_order(1) && book.cancel_order(2) && book.cancel_order(3),
                  "Original orders should remain cancellable");
            check_empty(book);
        }
    }

    void test_replace_quantity_loses_priority()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.add_order(limit(1, side, 100, 100)).accepted, "Setup failed");
            check(book.add_order(limit(2, side, 100, 100)).accepted, "Setup failed");
            check(book.replace_order(1, 100, 20).accepted, "Quantity replacement should succeed");
            check(stored_order(book, 1).quantity == 20, "Replacement quantity should be 20");
            check(book.add_order(lob::Order{
                      3, opposite(side), lob::OrderType::Market, 0, 110}).accepted,
                  "Market order should consume the updated queue");
            check(book.trades().size() == 2, "Expected two trades");
            check_trade(book.trades().at(0), opposite(side), 3, 2, 100, 100);
            check_trade(book.trades().at(1), opposite(side), 3, 1, 100, 10);
            check(stored_order(book, 1).quantity == 10, "Replaced order should retain 10");
            check(Access::index(book).size() == 1, "Only replacement remainder should remain");
            check(book.cancel_order(1), "Replacement remainder should cancel");
            check_empty(book);
        }
    }

    void test_replace_unchanged_terms_loses_priority()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.add_order(limit(1, side, 100, 100)).accepted, "Setup failed");
            check(book.add_order(limit(2, side, 100, 100)).accepted, "Setup failed");
            check(book.replace_order(1, 100, 100).accepted, "Replacement with identical terms should succeed");
            if (side == lob::Side::Buy)
            {
                const auto& queue = Access::bids(book).at(100);
                check(queue.size() == 2 && queue.front().id == 2 && queue.back().id == 1,
                      "Every accepted replacement must reset buy priority");
            }
            else
            {
                const auto& queue = Access::asks(book).at(100);
                check(queue.size() == 2 && queue.front().id == 2 && queue.back().id == 1,
                      "Every accepted replacement must reset sell priority");
            }
            check(Access::index(book).size() == 2, "Replacement must not duplicate an ID");
            check(book.trades().empty(), "Same-side replacement should not trade");
            check(book.cancel_order(1) && book.cancel_order(2), "Both orders should cancel");
            check_empty(book);
        }
    }

    void test_replace_price_moves_level()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price old_price = side == lob::Side::Buy ? 90 : 110;
            const lob::Price new_price = side == lob::Side::Buy ? 95 : 105;
            check(book.add_order(limit(1, side, old_price, 100)).accepted, "Setup failed");
            check(book.add_order(limit(2, side, new_price, 50)).accepted, "Setup failed");
            check(book.replace_order(1, new_price, 60).accepted, "Price replacement should succeed");
            const auto& replacement = stored_order(book, 1);
            check(replacement.id == 1 && replacement.side == side,
                  "Replacement must preserve ID and side");
            check(replacement.type == lob::OrderType::Limit,
                  "Resting replacement must remain a limit order");
            check(replacement.price == new_price && replacement.quantity == 60,
                  "Replacement price or quantity is wrong");
            check(Access::index(book).at(1).price == new_price, "Index still has old price");
            if (side == lob::Side::Buy)
            {
                check(Access::bids(book).count(old_price) == 0, "Empty old bid level remains");
                const auto& queue = Access::bids(book).at(new_price);
                check(queue.size() == 2 && queue.front().id == 2 && queue.back().id == 1,
                      "Replacement should join the back of the destination bid level");
            }
            else
            {
                check(Access::asks(book).count(old_price) == 0, "Empty old ask level remains");
                const auto& queue = Access::asks(book).at(new_price);
                check(queue.size() == 2 && queue.front().id == 2 && queue.back().id == 1,
                      "Replacement should join the back of the destination ask level");
            }
            check(Access::index(book).size() == 2, "Replacement should keep two active IDs");
            check(book.trades().empty(), "Non-crossing replacement should not trade");
            check(book.cancel_order(1) && book.cancel_order(2), "Both orders should cancel");
            check_empty(book);
        }
    }

    void test_replace_can_fill_immediately()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price old_price = side == lob::Side::Buy ? 90 : 110;
            const lob::Price crossing_price = side == lob::Side::Buy ? 105 : 95;
            check(book.add_order(limit(1, side, old_price, 100)).accepted, "Setup failed");
            check(book.add_order(limit(2, opposite(side), 100, 40)).accepted, "Setup failed");
            check(book.replace_order(1, crossing_price, 40).accepted,
                  "A fully filled replacement should return true");
            check(book.trades().size() == 1, "Replacement should execute one trade");
            check_trade(book.trades().at(0), side, 1, 2, 100, 40);
            check_empty(book);
            check(!book.cancel_order(1), "Filled replacement should not remain indexed");
            check(!book.replace_order(1, crossing_price, 10).accepted,
                  "Cannot replace an already filled order");
            check(book.trades().size() == 1, "Rejected replacement changed trade history");
        }
    }

    void test_replace_partial_fill_stores_remainder()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price old_price = side == lob::Side::Buy ? 90 : 110;
            const lob::Price crossing_price = side == lob::Side::Buy ? 105 : 95;
            check(book.add_order(limit(1, side, old_price, 100)).accepted, "Setup failed");
            check(book.add_order(limit(2, opposite(side), 100, 40)).accepted, "Setup failed");
            check(book.replace_order(1, crossing_price, 100).accepted, "Replacement should succeed");
            check(book.trades().size() == 1, "Replacement should execute one trade");
            check_trade(book.trades().at(0), side, 1, 2, 100, 40);
            check(Access::index(book).size() == 1, "Only replacement remainder should remain");
            check(stored_order(book, 1).quantity == 60, "Replacement remainder should be 60");
            check(stored_order(book, 1).price == crossing_price,
                  "Replacement remainder should use its new limit price");
            if (side == lob::Side::Buy)
            {
                check(Access::bids(book).count(old_price) == 0, "Old bid level remains");
                check(Access::asks(book).empty(), "Filled ask level remains");
            }
            else
            {
                check(Access::asks(book).count(old_price) == 0, "Old ask level remains");
                check(Access::bids(book).empty(), "Filled bid level remains");
            }
            check(book.cancel_order(1), "Replacement remainder should cancel");
            check_empty(book);
        }
    }

    void test_replace_after_partial_fill_sets_remaining_quantity()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.add_order(limit(1, side, 100, 100)).accepted, "Setup failed");
            check(book.add_order(limit(2, opposite(side), 100, 40)).accepted, "Setup failed");
            check(stored_order(book, 1).quantity == 60, "Initial remainder should be 60");
            check(book.add_order(limit(3, side, 100, 50)).accepted, "Setup failed");
            check(book.replace_order(1, 100, 25).accepted, "Partially filled order should be replaceable");
            check(stored_order(book, 1).quantity == 25,
                  "New quantity means new remaining quantity, not original total");
            check(book.trades().size() == 1, "Non-crossing replacement changed history");
            check(book.add_order(lob::Order{
                      4, opposite(side), lob::OrderType::Market, 0, 60}).accepted,
                  "Market order should consume updated queue");
            check(book.trades().size() == 3, "History should contain all three trades");
            check_trade(book.trades().at(0), opposite(side), 2, 1, 100, 40);
            check_trade(book.trades().at(1), opposite(side), 4, 3, 100, 50);
            check_trade(book.trades().at(2), opposite(side), 4, 1, 100, 10);
            check(stored_order(book, 1).quantity == 15, "Replacement should retain 15");
            check(Access::index(book).size() == 1, "Only replacement remainder should remain");
            check(book.cancel_order(1), "Replacement remainder should cancel");
            check_empty(book);
        }
    }
    void check_result(const lob::OrderResult& result, lob::RejectReason reason)
    {
        check(result.reason == reason, "Unexpected rejection reason");
        check(result.accepted == (reason == lob::RejectReason::None),
              "Acceptance flag and rejection reason disagree");
    }

    void test_default_maximum_boundary()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check_result(book.add_order(limit(1, side, 100, 1000)), lob::RejectReason::None);
            check_result(book.add_order(limit(2, side, 100, 1001)),
                         lob::RejectReason::QuantityTooLarge);
            check(Access::index(book).size() == 1, "Oversized order changed the index");
            check(stored_order(book, 1).quantity == 1000, "Boundary order should remain unchanged");
            check(book.trades().empty(), "Rejected order must not produce trades");
            check(book.cancel_order(1), "Accepted boundary order should cancel");
            check_empty(book);
        }
    }

    void test_invalid_maximum_preserves_setting()
    {
        lob::OrderBook book;
        check(book.set_max_quantity(100), "Positive maximum should be accepted");
        check(!book.set_max_quantity(0), "Zero maximum must be rejected");
        check_result(book.add_order(limit(1, lob::Side::Buy, 100, 101)),
                     lob::RejectReason::QuantityTooLarge);
        check_empty(book);
        check_result(book.add_order(limit(1, lob::Side::Buy, 100, 100)),
                     lob::RejectReason::None);
        check(book.cancel_order(1), "Order at unchanged maximum should cancel");
        check_empty(book);
    }

    void test_runtime_quantity_limit_changes()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check_result(book.add_order(limit(1, side, 100, 800)), lob::RejectReason::None);
            check(book.set_max_quantity(500), "Lowering maximum should succeed");
            check(stored_order(book, 1).quantity == 800, "Limit change must preserve existing order");
            check_result(book.add_order(limit(2, side, 100, 800)),
                         lob::RejectReason::QuantityTooLarge);
            check_result(book.add_order(limit(3, side, 100, 500)), lob::RejectReason::None);
            check(book.set_max_quantity(900), "Increasing maximum should succeed");
            check_result(book.add_order(limit(4, side, 100, 800)), lob::RejectReason::None);
            check(Access::index(book).size() == 3, "Wrong number of active orders after updates");
            check(book.cancel_order(1) && book.cancel_order(3) && book.cancel_order(4),
                  "Existing and newly accepted orders should remain cancellable");
            check_empty(book);
        }
    }

    void test_oversized_orders_cannot_match()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.set_max_quantity(100), "Setup failed");
            check_result(book.add_order(limit(1, opposite(side), 100, 80)), lob::RejectReason::None);
            check_result(book.add_order(lob::Order{
                             2, side, lob::OrderType::Market, 0, 101}),
                         lob::RejectReason::QuantityTooLarge);
            check_result(book.add_order(limit(3, side, 100, 101)),
                         lob::RejectReason::QuantityTooLarge);
            check(book.trades().empty(), "Oversized orders must be rejected before matching");
            check(Access::index(book).size() == 1, "Rejected oversized orders created index entries");
            check(stored_order(book, 1).quantity == 80, "Rejected oversized orders consumed liquidity");
            check_result(book.add_order(lob::Order{
                             2, side, lob::OrderType::Market, 0, 100}),
                         lob::RejectReason::None);
            check(book.trades().size() == 1, "Accepted retry should produce one trade");
            check_trade(book.trades().at(0), side, 2, 1, 100, 80);
            check_empty(book);
        }
    }

    void test_replacement_respects_updated_maximum()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check_result(book.add_order(limit(1, side, 100, 100)), lob::RejectReason::None);
            check_result(book.add_order(limit(2, side, 100, 100)), lob::RejectReason::None);
            check(book.set_max_quantity(50), "Lowering maximum should succeed");
            check_result(book.replace_order(1, 101, 51), lob::RejectReason::QuantityTooLarge);
            check_result(book.replace_order(1, 101, 0), lob::RejectReason::ZeroQuantity);
            check(stored_order(book, 1).price == 100 && stored_order(book, 1).quantity == 100,
                  "Rejected replacement changed original order");
            if (side == lob::Side::Buy)
            {
                check(Access::bids(book).at(100).front().id == 1,
                      "Rejected replacement lost original buy priority");
            }
            else
            {
                check(Access::asks(book).at(100).front().id == 1,
                      "Rejected replacement lost original sell priority");
            }
            check_result(book.replace_order(1, 100, 40), lob::RejectReason::None);
            check_result(book.add_order(lob::Order{
                             3, opposite(side), lob::OrderType::Market, 0, 50}),
                         lob::RejectReason::None);
            check(book.trades().size() == 1, "Expected one trade after valid replacement");
            check_trade(book.trades().at(0), opposite(side), 3, 2, 100, 50);
            check(stored_order(book, 1).quantity == 40, "Valid replacement should have lost priority");
            check(book.cancel_order(1) && book.cancel_order(2), "Remaining orders should cancel");
            check_empty(book);
        }
    }

    void test_structured_rejection_reasons()
    {
        lob::OrderBook book;
        check(book.set_max_quantity(10), "Setup failed");
        check_result(book.add_order(limit(1, lob::Side::Buy, 100, 0)), lob::RejectReason::ZeroQuantity);
        check_result(book.add_order(lob::Order{
                         1, static_cast<lob::Side>(255), lob::OrderType::Limit, 100, 1}),
                     lob::RejectReason::InvalidSide);
        check_result(book.add_order(lob::Order{
                         1, lob::Side::Buy, static_cast<lob::OrderType>(255), 100, 1}),
                     lob::RejectReason::InvalidOrderType);
        check_empty(book);
        check_result(book.add_order(limit(1, lob::Side::Buy, 100, 1)), lob::RejectReason::None);
        check_result(book.add_order(limit(1, lob::Side::Buy, 100, 1)), lob::RejectReason::DuplicateId);
        check_result(book.replace_order(999, 100, 1), lob::RejectReason::UnknownOrder);
        check_result(book.replace_order(1, 100, 0), lob::RejectReason::ZeroQuantity);
        check_result(book.replace_order(1, 100, 11), lob::RejectReason::QuantityTooLarge);
        check(stored_order(book, 1).quantity == 1, "Rejected requests changed original order");
        check(book.trades().empty(), "Rejected requests must not produce trades");
    }

    void test_results_are_independent()
    {
        lob::OrderBook book;
        check(book.set_max_quantity(1), "Setup failed");
        const auto rejected = book.add_order(limit(1, lob::Side::Buy, 100, 2));
        const auto accepted = book.add_order(limit(1, lob::Side::Buy, 100, 1));
        const auto filled = book.add_order(lob::Order{
            2, lob::Side::Sell, lob::OrderType::Market, 0, 1
        });
        check_result(rejected, lob::RejectReason::QuantityTooLarge);
        check_result(accepted, lob::RejectReason::None);
        check_result(filled, lob::RejectReason::None);
        check(book.trades().size() == 1, "Accepted market order should execute");
        check_empty(book);
    }

    void test_full_width_quantity_limit()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const auto maximum = std::numeric_limits<lob::Quantity>::max();
            check(book.set_max_quantity(maximum), "Full-width maximum should be accepted");
            // Price 1 keeps maximum quantity's notional representable.
            check_result(book.add_order(limit(1, opposite(side), 1, maximum)), lob::RejectReason::None);
            check_result(book.add_order(lob::Order{
                             2, side, lob::OrderType::Market, 0, maximum}),
                         lob::RejectReason::None);
            check(book.trades().size() == 1, "Expected one full-width quantity trade");
            check_trade(book.trades().at(0), side, 2, 1, 1, maximum);
            check_empty(book);
        }
    }
    void test_default_band_allows_price_range()
    {
        lob::OrderBook book;
        const auto lowest = std::numeric_limits<lob::Price>::lowest();
        const auto highest = std::numeric_limits<lob::Price>::max();
        check_result(book.add_order(limit(1, lob::Side::Buy, lowest, 1)), lob::RejectReason::None);
        check_result(book.add_order(limit(2, lob::Side::Sell, highest, 1)), lob::RejectReason::None);
        check(book.trades().empty(), "Extreme non-crossing prices should not trade");
        check(book.cancel_order(1) && book.cancel_order(2), "Extreme-price orders should cancel");
        check_empty(book);
    }

    void test_price_band_inclusive_boundaries()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.set_price_band(95, 105), "Valid band should be accepted");
            check_result(book.add_order(limit(1, side, 95, 1)), lob::RejectReason::None);
            check_result(book.add_order(limit(2, side, 105, 1)), lob::RejectReason::None);
            check_result(book.add_order(limit(3, side, 100, 1)), lob::RejectReason::None);
            check(Access::index(book).size() == 3, "Both boundaries and interior should be accepted");
            check(book.cancel_order(1) && book.cancel_order(2) && book.cancel_order(3),
                  "Accepted band orders should cancel");
            check_empty(book);
        }
    }

    void test_out_of_band_orders_cannot_match()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.set_price_band(95, 105), "Setup failed");
            check_result(book.add_order(limit(1, opposite(side), 100, 100)), lob::RejectReason::None);
            // One of these prices would cross. Both must fail before matching.
            check_result(book.add_order(limit(2, side, 94, 40)), lob::RejectReason::PriceOutsideBand);
            check_result(book.add_order(limit(2, side, 106, 40)), lob::RejectReason::PriceOutsideBand);
            check(book.trades().empty(), "Out-of-band orders must not create trades");
            check(Access::index(book).size() == 1, "Rejected prices must not create active IDs");
            check(stored_order(book, 1).quantity == 100, "Rejected price consumed liquidity");
            check_result(book.add_order(limit(2, side, 100, 40)), lob::RejectReason::None);
            check(book.trades().size() == 1, "Valid retry should trade");
            check_trade(book.trades().at(0), side, 2, 1, 100, 40);
            check(stored_order(book, 1).quantity == 60, "Valid fill should leave 60");
            check(book.cancel_order(1), "Resting remainder should cancel");
            check_empty(book);
        }
    }

    void test_invalid_price_band_preserves_previous_band()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.set_price_band(95, 105), "Setup failed");
            check_result(book.add_order(limit(1, side, 100, 1)), lob::RejectReason::None);
            check(!book.set_price_band(110, 90), "Reversed band must be rejected");
            check(stored_order(book, 1).price == 100, "Rejected band update changed existing order");
            check_result(book.add_order(limit(2, side, 95, 1)), lob::RejectReason::None);
            check_result(book.add_order(limit(3, side, 105, 1)), lob::RejectReason::None);
            check_result(book.add_order(limit(4, side, 94, 1)), lob::RejectReason::PriceOutsideBand);
            check_result(book.add_order(limit(4, side, 106, 1)), lob::RejectReason::PriceOutsideBand);
            check(Access::index(book).size() == 3, "Invalid configuration changed accepted range");
            check(book.cancel_order(1) && book.cancel_order(2) && book.cancel_order(3),
                  "Original and boundary orders should cancel");
            check_empty(book);
        }
    }

    void test_out_of_band_replacement_preserves_order()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.set_price_band(95, 105), "Setup failed");
            check_result(book.add_order(limit(1, side, 100, 100)), lob::RejectReason::None);
            check_result(book.add_order(limit(2, side, 100, 100)), lob::RejectReason::None);
            check_result(book.replace_order(1, 94, 50), lob::RejectReason::PriceOutsideBand);
            check_result(book.replace_order(1, 106, 50), lob::RejectReason::PriceOutsideBand);
            check(stored_order(book, 1).price == 100 && stored_order(book, 1).quantity == 100,
                  "Rejected replacement changed original price or quantity");
            check(Access::index(book).size() == 2, "Rejected replacement changed active IDs");
            check_result(book.add_order(lob::Order{
                             3, opposite(side), lob::OrderType::Market, 0, 100}),
                         lob::RejectReason::None);
            check(book.trades().size() == 1, "Expected one trade with the first resting order");
            check_trade(book.trades().at(0), opposite(side), 3, 1, 100, 100);
            check(stored_order(book, 2).quantity == 100, "Rejected replacement changed original priority");
            check(book.cancel_order(2), "Second resting order should cancel");
            check_empty(book);
        }
    }

    void test_market_price_field_ignores_band()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.set_price_band(95, 105), "Setup failed");
            check_result(book.add_order(limit(1, opposite(side), 100, 40)), lob::RejectReason::None);
            const lob::Price ignored_price = side == lob::Side::Buy ? 0 : 1000;
            check_result(book.add_order(lob::Order{
                             2, side, lob::OrderType::Market, ignored_price, 100}),
                         lob::RejectReason::None);
            check(book.trades().size() == 1, "Market should trade despite its unused price field");
            check_trade(book.trades().at(0), side, 2, 1, 100, 40);
            check_empty(book);
            check_result(book.add_order(lob::Order{
                             3, side, lob::OrderType::Market, 0, 10}),
                         lob::RejectReason::None);
            check(book.trades().size() == 1, "Empty-book market should not create trades");
            check_empty(book);
        }
    }

    void test_runtime_band_changes_preserve_existing_orders()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price original_price = side == lob::Side::Buy ? 90 : 110;
            check(book.set_price_band(90, 110), "Setup failed");
            check_result(book.add_order(limit(1, side, original_price, 100)), lob::RejectReason::None);
            check(book.set_price_band(95, 105), "Band update should succeed");
            check(stored_order(book, 1).price == original_price && stored_order(book, 1).quantity == 100,
                  "Band update must preserve existing orders");
            check_result(book.add_order(limit(2, side, original_price, 10)),
                         lob::RejectReason::PriceOutsideBand);
            check_result(book.replace_order(1, original_price, 50),
                         lob::RejectReason::PriceOutsideBand);
            // This is an entry-price check, not an execution-price collar.
            // Existing orders remain executable after a configuration change.
            check_result(book.add_order(lob::Order{
                             3, opposite(side), lob::OrderType::Market, 0, 40}),
                         lob::RejectReason::None);
            check(book.trades().size() == 1, "Existing out-of-band order should remain executable");
            check_trade(book.trades().at(0), opposite(side), 3, 1, original_price, 40);
            check(stored_order(book, 1).quantity == 60, "Existing order should retain 60");
            check_result(book.replace_order(1, 100, 50), lob::RejectReason::None);
            check(stored_order(book, 1).price == 100 && stored_order(book, 1).quantity == 50,
                  "Replacement inside the new band should succeed");
            check(book.cancel_order(1), "Updated order should cancel");
            check_empty(book);
        }
    }

    void test_single_tick_and_signed_price_bands()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.set_price_band(100, 100), "A one-price band should be valid");
            check_result(book.add_order(limit(1, side, 100, 1)), lob::RejectReason::None);
            check_result(book.add_order(limit(2, side, 99, 1)), lob::RejectReason::PriceOutsideBand);
            check_result(book.add_order(limit(2, side, 101, 1)), lob::RejectReason::PriceOutsideBand);
            check(book.cancel_order(1), "Single-price order should cancel");
            check(book.set_price_band(-5, 5), "Signed price bounds should be supported");
            check_result(book.add_order(limit(3, side, -5, 1)), lob::RejectReason::None);
            check_result(book.add_order(limit(4, side, 0, 1)), lob::RejectReason::None);
            check_result(book.add_order(limit(5, side, 5, 1)), lob::RejectReason::None);
            check_result(book.add_order(limit(6, side, -6, 1)), lob::RejectReason::PriceOutsideBand);
            check_result(book.add_order(limit(6, side, 6, 1)), lob::RejectReason::PriceOutsideBand);
            check(book.cancel_order(3) && book.cancel_order(4) && book.cancel_order(5),
                  "Signed-price orders should cancel");
            check_empty(book);
        }
    }
    void test_default_client_identity()
    {
        lob::OrderBook book;
        // Existing five-field initializers must still select client 1.
        const lob::Order order{1, lob::Side::Buy, lob::OrderType::Limit, 100, 10};
        check(order.client_id == 1, "Default owner should be client 1");
        check_result(book.add_order(order), lob::RejectReason::None);
        check(stored_order(book, 1).client_id == 1, "Stored copy lost default client identity");
        check(book.cancel_order(1), "Default-client order should cancel");
        check_empty(book);
    }

    void test_explicit_client_ownership()
    {
        lob::OrderBook book;
        check_result(book.add_order(limit(1, lob::Side::Buy, 99, 10, 11)), lob::RejectReason::None);
        check_result(book.add_order(limit(2, lob::Side::Sell, 101, 20, 22)), lob::RejectReason::None);
        check(stored_order(book, 1).client_id == 11, "Buy owner should be client 11");
        check(stored_order(book, 2).client_id == 22, "Sell owner should be client 22");
        check(book.trades().empty(), "Non-crossing clients should not trade");
        check(book.cancel_order(1) && book.cancel_order(2), "Both clients' orders should cancel");
        check_empty(book);
    }

    void test_matching_preserves_client_ownership()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check_result(book.add_order(limit(1, opposite(side), 100, 100, 11)), lob::RejectReason::None);
            const auto incoming = limit(2, side, 100, 40, 22);
            check_result(book.add_order(incoming), lob::RejectReason::None);
            check(book.trades().size() == 1, "Different clients should be able to trade");
            check_trade(book.trades().at(0), side, 2, 1, 100, 40);
            check(stored_order(book, 1).client_id == 11 && stored_order(book, 1).quantity == 60,
                  "Partial fill must preserve the resting owner's identity");
            check(incoming.client_id == 22 && incoming.quantity == 40,
                  "Matching must preserve the caller's order and client identity");
            check(Access::index(book).count(2) == 0, "Filled incoming order should not remain active");
            check(book.cancel_order(1), "Owned resting remainder should cancel");
            check_empty(book);
        }
    }

    void test_replacement_preserves_client_ownership()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price original_price = side == lob::Side::Buy ? 90 : 110;
            const lob::Price crossing_price = side == lob::Side::Buy ? 105 : 95;
            check_result(book.add_order(limit(1, side, original_price, 100, 11)), lob::RejectReason::None);
            check_result(book.add_order(limit(3, side, original_price, 50, 33)), lob::RejectReason::None);
            check_result(book.replace_order(1, original_price, 80), lob::RejectReason::None);
            check(stored_order(book, 1).client_id == 11, "Non-crossing replacement changed its owner");
            check_result(book.add_order(limit(2, opposite(side), 100, 40, 22)), lob::RejectReason::None);
            check_result(book.replace_order(1, crossing_price, 100), lob::RejectReason::None);
            check(book.trades().size() == 1, "Crossing replacement should trade");
            check_trade(book.trades().at(0), side, 1, 2, 100, 40);
            check(stored_order(book, 1).client_id == 11 && stored_order(book, 1).quantity == 60,
                  "Replacement remainder must belong to the original client");
            check(stored_order(book, 3).client_id == 33 && stored_order(book, 3).quantity == 50,
                  "Replacement changed another client's order");
            check(book.cancel_order(1) && book.cancel_order(3), "Remaining owned orders should cancel");
            check_empty(book);
        }
    }

    void test_invalid_client_rejected_before_matching()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check_result(book.add_order(limit(1, opposite(side), 100, 100, 11)), lob::RejectReason::None);
            check_result(book.add_order(limit(2, side, 100, 40, 0)), lob::RejectReason::InvalidClient);
            check(book.trades().empty(), "Invalid client must be rejected before trading");
            check(Access::index(book).size() == 1, "Invalid client must not reserve an order ID");
            check(stored_order(book, 1).quantity == 100 && stored_order(book, 1).client_id == 11,
                  "Invalid client changed existing liquidity");
            check_result(book.add_order(limit(2, side, 100, 40, 22)), lob::RejectReason::None);
            check(book.trades().size() == 1, "Valid client should be able to reuse the rejected ID");
            check_trade(book.trades().at(0), side, 2, 1, 100, 40);
            check(book.cancel_order(1), "Resting remainder should cancel");
            check_empty(book);
        }
    }

    void test_order_ids_shared_across_clients()
    {
        lob::OrderBook book;
        check_result(book.add_order(limit(1, lob::Side::Buy, 100, 10, 11)), lob::RejectReason::None);
        check_result(book.add_order(limit(1, lob::Side::Sell, 100, 10, 22)), lob::RejectReason::DuplicateId);
        check(book.trades().empty(), "Duplicate ID from another client must not trade");
        check(stored_order(book, 1).client_id == 11, "Duplicate ID changed the original owner");
        check(book.cancel_order(1), "Original order should cancel");
        check_result(book.add_order(limit(1, lob::Side::Sell, 100, 10, 22)), lob::RejectReason::None);
        check(stored_order(book, 1).client_id == 22, "Released ID should be reusable by another client");
        check(book.cancel_order(1), "Reused order ID should cancel");
        check_empty(book);
    }
}

namespace
{
    // Independently recompute totals from the actual resting orders.
    void check_notional_invariants(const lob::OrderBook& book)
    {
        std::unordered_map<lob::ClientId, lob::Notional> expected;
        std::size_t count = 0;
        const auto inspect = [&](const auto& levels, lob::Side side)
        {
            for (const auto& level : levels)
            {
                check(!level.second.empty(), "Empty price level retained");
                for (const auto& order : level.second)
                {
                    check(order.quantity > 0 && order.type == lob::OrderType::Limit,
                          "Only positive remaining limit quantities may rest");
                    check(order.side == side && order.price == level.first,
                          "Order stored at the wrong side or price");
                    const auto& location = Access::index(book).at(order.id);
                    check(location.side == side && location.price == order.price
                              && &*location.position == &order,
                          "Index must point to the actual resting order");
                    auto magnitude = static_cast<lob::Notional>(order.price);
                    if (order.price < 0)
                    {
                        magnitude = lob::Notional{0} - magnitude;
                    }
                    constexpr auto maximum = std::numeric_limits<lob::Notional>::max();
                    check(magnitude == 0 || order.quantity <= maximum / magnitude,
                          "An unrepresentable order was stored");
                    const auto amount = magnitude * order.quantity;
                    auto& total = expected[order.client_id];
                    check(amount <= maximum - total, "A client's true total overflows");
                    total += amount;
                    ++count;
                }
            }
        };
        inspect(Access::bids(book), lob::Side::Buy);
        inspect(Access::asks(book), lob::Side::Sell);
        check(count == Access::index(book).size(), "Index has extra entries");
        for (const auto& entry : expected)
        {
            check(book.open_notional(entry.first) == entry.second,
                  "Counter differs from the orders' actual remaining notional");
        }
        for (const auto& entry : Access::accounted(book))
        {
            check(entry.second == expected[entry.first], "Counter retained phantom exposure");
            check(entry.second <= book.client_notional_limit(entry.first), "Client cap exceeded");
        }
    }

    std::string fingerprint(const lob::OrderBook& book)
    {
        std::ostringstream out;
        const auto append = [&](const auto& levels)
        {
            for (const auto& level : levels)
            {
                out << "P" << level.first << ':';
                for (const auto& order : level.second)
                {
                    out << order.id << ',' << order.price << ',' << order.quantity
                        << ',' << order.client_id << ';';
                }
            }
        };
        out << 'B'; append(Access::bids(book));
        out << 'A'; append(Access::asks(book));
        out << 'T';
        for (const auto& trade : book.trades())
        {
            out << trade.buy_id << ',' << trade.sell_id << ',' << trade.price
                << ',' << trade.quantity << ';';
        }
        const std::map<lob::ClientId, lob::Notional> totals(
            Access::accounted(book).begin(), Access::accounted(book).end());
        const std::map<lob::ClientId, lob::Notional> caps(
            Access::caps(book).begin(), Access::caps(book).end());
        out << 'N';
        for (const auto& entry : totals) out << entry.first << ':' << entry.second << ';';
        out << 'C';
        for (const auto& entry : caps) out << entry.first << ':' << entry.second << ';';
        return out.str();
    }

    void test_notional_defaults_and_lookup()
    {
        lob::OrderBook book;
        constexpr auto maximum = std::numeric_limits<lob::Notional>::max();
        check(book.open_notional(11) == 0, "Unknown client must have zero exposure");
        check(book.client_notional_limit(11) == maximum, "Default cap must be the type maximum");
        check(book.open_notional(0) == 0, "Invalid client must have no exposure");
        check(Access::accounted(book).empty() && Access::caps(book).empty(),
              "Queries must not insert entries");
        check(!book.set_client_notional_limit(0, 100), "Client zero cannot have a cap");
        check(Access::caps(book).empty(), "Invalid setter must not insert a cap");
    }

    void test_notional_cap_updates()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.set_client_notional_limit(11, 1000), "Initial cap should succeed");
            check_result(book.add_order(limit(1, side, 100, 5, 11)), lob::RejectReason::None);
            const auto before = fingerprint(book);
            check(!book.set_client_notional_limit(11, 499), "Cannot lower cap below exposure");
            check(fingerprint(book) == before, "Rejected setter changed state");
            check(book.set_client_notional_limit(11, 500), "Cap may equal current exposure");
            check(book.set_client_notional_limit(11, 2000), "Cap may be raised");
            check(book.cancel_order(1), "Cancellation should succeed");
            check(book.set_client_notional_limit(11, 0), "Zero cap allowed at zero exposure");
            check_notional_invariants(book);
        }
    }

    void test_notional_clients_and_sides()
    {
        lob::OrderBook book;
        check_result(book.add_order(limit(1, lob::Side::Buy, 100, 3, 11)), lob::RejectReason::None);
        check_result(book.add_order(limit(2, lob::Side::Sell, 110, 2, 11)), lob::RejectReason::None);
        check_result(book.add_order(limit(3, lob::Side::Buy, 99, 2, 22)), lob::RejectReason::None);
        check(book.open_notional(11) == 520, "Both sides must contribute positively");
        check(book.open_notional(22) == 198, "Client totals must be independent");
        check(book.cancel_order(1), "First order should cancel");
        check(book.open_notional(11) == 220 && book.open_notional(22) == 198,
              "Cancellation charged the wrong client or amount");
        check_notional_invariants(book);
    }

    void test_notional_cap_before_matching()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price same_side_price = side == lob::Side::Buy ? 99 : 101;
            const auto old_amount = static_cast<lob::Notional>(same_side_price) * 2;
            check(book.set_client_notional_limit(11, old_amount + 200), "Cap should succeed");
            check_result(book.add_order(limit(1, side, same_side_price, 2, 11)), lob::RejectReason::None);
            check_result(book.add_order(limit(2, opposite(side), 100, 10, 22)), lob::RejectReason::None);
            const auto before = fingerprint(book);
            check_result(book.add_order(limit(3, side, 100, 3, 11)),
                         lob::RejectReason::ClientNotionalLimitExceeded);
            check(fingerprint(book) == before, "Cap rejection changed liquidity, totals, or trades");
            check_result(book.add_order(limit(3, side, 100, 2, 11)), lob::RejectReason::None);
            check(book.open_notional(11) == old_amount, "Fully filled incoming order must not rest");
            check(book.open_notional(22) == 800, "Resting owner must lose the filled notional");
            check_notional_invariants(book);
        }
    }

    void test_notional_partial_and_full_resting_fills()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check_result(book.add_order(limit(1, opposite(side), 100, 10, 11)), lob::RejectReason::None);
            check_result(book.add_order(lob::Order{2, side, lob::OrderType::Market, 0, 4, 22}),
                         lob::RejectReason::None);
            check(book.open_notional(11) == 600 && book.open_notional(22) == 0,
                  "Partial fill should release only filled resting exposure");
            check_result(book.add_order(lob::Order{3, side, lob::OrderType::Market, 0, 6, 22}),
                         lob::RejectReason::None);
            check(book.open_notional(11) == 0, "Full fill must release exactly once");
            check(!book.cancel_order(1), "Filled ID must be removed");
            check_empty(book);
            check_notional_invariants(book);
        }
    }

    void test_notional_incoming_remainder()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price incoming_price = side == lob::Side::Buy ? 105 : 95;
            check_result(book.add_order(limit(1, opposite(side), 100, 3, 22)), lob::RejectReason::None);
            check_result(book.add_order(limit(2, side, incoming_price, 5, 11)), lob::RejectReason::None);
            check(book.open_notional(11) == static_cast<lob::Notional>(incoming_price) * 2,
                  "Incoming remainder must use its own limit price");
            check(book.open_notional(22) == 0, "Filled resting owner should have zero exposure");
            check(book.cancel_order(2), "Incoming remainder should cancel");
            check(book.open_notional(11) == 0, "Cancelling remainder must clear its exposure");
            check_notional_invariants(book);
        }
    }

    void test_notional_market_bypass()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.set_client_notional_limit(11, 0), "Zero cap should succeed");
            check_result(book.add_order(limit(1, opposite(side), 100, 3, 22)), lob::RejectReason::None);
            const auto before = fingerprint(book);
            check_result(book.add_order(limit(2, side, 100, 3, 11)),
                         lob::RejectReason::ClientNotionalLimitExceeded);
            check(fingerprint(book) == before, "Immediately filling limit still needs admission capacity");
            check_result(book.add_order(lob::Order{2, side, lob::OrderType::Market,
                             std::numeric_limits<lob::Price>::lowest(), 5, 11}),
                         lob::RejectReason::None);
            check(book.open_notional(11) == 0 && book.open_notional(22) == 0,
                  "Market order must not reserve notional");
            check_empty(book);
            check_notional_invariants(book);
        }
    }

    void test_notional_sweep_owners_and_prices()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price next_price = side == lob::Side::Buy ? 101 : 99;
            check_result(book.add_order(limit(1, opposite(side), 100, 2, 11)), lob::RejectReason::None);
            check_result(book.add_order(limit(2, opposite(side), next_price, 3, 22)), lob::RejectReason::None);
            check_result(book.add_order(limit(3, opposite(side), next_price, 4, 11)), lob::RejectReason::None);
            check_result(book.add_order(lob::Order{4, side, lob::OrderType::Market, 0, 6, 33}),
                         lob::RejectReason::None);
            check(book.open_notional(11) == static_cast<lob::Notional>(next_price) * 3,
                  "Sweep debited the wrong price or resting owner");
            check(book.open_notional(22) == 0 && book.open_notional(33) == 0,
                  "Sweep retained filled or incoming exposure");
            check_notional_invariants(book);
        }
    }

    void test_notional_replacement_credit_and_rejection()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.set_client_notional_limit(11, 700), "Cap should succeed");
            check_result(book.add_order(limit(1, side, 100, 5, 11)), lob::RejectReason::None);
            check_result(book.add_order(limit(2, side, 100, 2, 11)), lob::RejectReason::None);
            check_result(book.replace_order(1, 100, 5), lob::RejectReason::None);
            check(book.open_notional(11) == 700, "Replacement must credit the original first");
            const auto before = fingerprint(book);
            check_result(book.replace_order(2, 100, 3), lob::RejectReason::ClientNotionalLimitExceeded);
            check(fingerprint(book) == before, "Rejected replacement must preserve priority and totals");
            check_result(book.replace_order(1, 100, 3), lob::RejectReason::None);
            check(book.open_notional(11) == 500 && stored_order(book, 1).client_id == 11,
                  "Shrinking replacement should release exposure and preserve ownership");
            check_notional_invariants(book);
        }
    }

    void test_notional_replacement_matching()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const lob::Price old_price = side == lob::Side::Buy ? 90 : 110;
            const lob::Price new_price = side == lob::Side::Buy ? 105 : 95;
            check_result(book.add_order(limit(1, side, old_price, 5, 11)), lob::RejectReason::None);
            check_result(book.add_order(limit(2, opposite(side), 100, 3, 22)), lob::RejectReason::None);
            check_result(book.replace_order(1, new_price, 5), lob::RejectReason::None);
            check(book.open_notional(11) == static_cast<lob::Notional>(new_price) * 2,
                  "Replacement must count only its remainder at the replacement price");
            check(book.open_notional(22) == 0, "Matching replacement must release resting exposure");
            check_notional_invariants(book);
        }
    }

    void test_notional_product_overflow_before_matching()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            const auto price = side == lob::Side::Buy
                ? std::numeric_limits<lob::Price>::max()
                : std::numeric_limits<lob::Price>::lowest();
            check_result(book.add_order(limit(1, opposite(side), 1, 10, 22)), lob::RejectReason::None);
            const auto before = fingerprint(book);
            check_result(book.add_order(limit(2, side, price, 3, 11)), lob::RejectReason::NotionalOverflow);
            check(fingerprint(book) == before, "Overflow must reject before matching or reserving ID");
            check_result(book.add_order(limit(2, side, 1, 1, 11)), lob::RejectReason::None);
            check_notional_invariants(book);
        }
    }

    void test_notional_total_overflow()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            constexpr auto maximum = std::numeric_limits<lob::Notional>::max();
            check(book.set_max_quantity(maximum), "Maximum quantity should succeed");
            check_result(book.add_order(limit(1, side, 1, maximum, 11)), lob::RejectReason::None);
            const auto before = fingerprint(book);
            check_result(book.add_order(limit(2, side, 1, 1, 11)), lob::RejectReason::NotionalOverflow);
            check(fingerprint(book) == before, "Total overflow changed existing exposure");
            check_result(book.add_order(limit(2, side, 1, 1, 22)), lob::RejectReason::None);
            check_result(book.add_order(limit(3, side, 0, 1, 11)), lob::RejectReason::None);
            check(book.open_notional(11) == maximum && book.open_notional(22) == 1,
                  "Maximum exposure must be exact and isolated per client");
            check(book.cancel_order(1), "Full-width exposure should cancel");
            check(book.open_notional(11) == 0, "Zero-priced order contributes zero");
            check_notional_invariants(book);
        }
    }

    void test_notional_replacement_overflow_preserves_original()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            constexpr auto maximum = std::numeric_limits<lob::Notional>::max();
            check(book.set_max_quantity(maximum), "Maximum quantity should succeed");
            check_result(book.add_order(limit(1, side, 1, maximum - 5, 11)), lob::RejectReason::None);
            check_result(book.add_order(limit(2, side, 1, 4, 11)), lob::RejectReason::None);
            const auto before = fingerprint(book);
            check_result(book.replace_order(1, 1, maximum - 3), lob::RejectReason::NotionalOverflow);
            check(fingerprint(book) == before, "Aggregate overflow replacement removed the original");
            check_result(book.replace_order(1, 2, maximum - 5), lob::RejectReason::NotionalOverflow);
            check(fingerprint(book) == before, "Product overflow replacement changed the original");
            check_result(book.replace_order(1, 1, maximum - 6), lob::RejectReason::None);
            check(book.open_notional(11) == maximum - 2, "Replacement credit lost precision");
            check_notional_invariants(book);
        }
    }

    void test_notional_signed_price_extremes()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            constexpr auto lowest = std::numeric_limits<lob::Price>::lowest();
            constexpr auto highest = std::numeric_limits<lob::Price>::max();
            constexpr auto maximum = std::numeric_limits<lob::Notional>::max();
            check_result(book.add_order(limit(1, side, lowest, 1, 11)), lob::RejectReason::None);
            check(book.open_notional(11) == (lob::Notional{1} << 63), "INT64_MIN magnitude is wrong");
            check_result(book.add_order(limit(2, side, highest, 1, 11)), lob::RejectReason::None);
            check(book.open_notional(11) == maximum, "Signed extremes should sum to UINT64_MAX");
            check_result(book.replace_order(1, lowest, 1), lob::RejectReason::None);
            const auto before = fingerprint(book);
            check_result(book.add_order(limit(3, side, lowest, 2, 22)), lob::RejectReason::NotionalOverflow);
            check(fingerprint(book) == before, "INT64_MIN product overflow changed state");
            check(book.cancel_order(1), "INT64_MIN order should cancel");
            check(book.open_notional(11) == static_cast<lob::Notional>(highest),
                  "Cancelling negative price must subtract its magnitude");
            check_notional_invariants(book);
        }
    }

    void test_notional_negative_prices_do_not_net()
    {
        lob::OrderBook book;
        check_result(book.add_order(limit(1, lob::Side::Buy, -100, 3, 11)), lob::RejectReason::None);
        check_result(book.add_order(limit(2, lob::Side::Sell, 110, 2, 11)), lob::RejectReason::None);
        check(book.open_notional(11) == 520, "Negative price must contribute its absolute value");
        check_result(book.add_order(lob::Order{3, lob::Side::Sell, lob::OrderType::Market, 0, 1, 22}),
                     lob::RejectReason::None);
        check(book.open_notional(11) == 420, "Negative-price fill must release magnitude");
        check_notional_invariants(book);
    }

    void test_notional_zero_price_and_zero_cap()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            constexpr auto maximum = std::numeric_limits<lob::Quantity>::max();
            check(book.set_max_quantity(maximum), "Maximum quantity should succeed");
            check(book.set_client_notional_limit(11, 0), "Zero cap should succeed");
            check(book.set_client_notional_limit(22, 0), "Zero cap should succeed");
            check_result(book.add_order(limit(1, opposite(side), 0, maximum, 11)), lob::RejectReason::None);
            check_result(book.add_order(lob::Order{2, side, lob::OrderType::Market,
                             std::numeric_limits<lob::Price>::lowest(), maximum, 22}),
                         lob::RejectReason::None);
            check_empty(book);
            check_notional_invariants(book);
        }
    }

    void test_notional_same_client_matching()
    {
        for (auto side : {lob::Side::Buy, lob::Side::Sell})
        {
            lob::OrderBook book;
            check(book.set_client_notional_limit(11, 799), "Cap should succeed");
            check_result(book.add_order(limit(1, opposite(side), 100, 3, 11)), lob::RejectReason::None);
            const auto before = fingerprint(book);
            check_result(book.add_order(limit(2, side, 100, 5, 11)),
                         lob::RejectReason::ClientNotionalLimitExceeded);
            check(fingerprint(book) == before, "Admission must not credit possible future self-fills");
            check(book.set_client_notional_limit(11, 800), "Exact admission cap should succeed");
            check_result(book.add_order(limit(2, side, 100, 5, 11)), lob::RejectReason::None);
            check(book.open_notional(11) == 200, "Self-fill must release resting notional before adding remainder");
            check_notional_invariants(book);
        }
    }

    void test_notional_rejection_messages()
    {
        check(std::string(lob::reject_reason_text(lob::RejectReason::NotionalOverflow))
                  == "Notional exceeds supported range", "Overflow message is wrong");
        check(std::string(lob::reject_reason_text(lob::RejectReason::ClientNotionalLimitExceeded))
                  == "Client notional limit exceeded", "Client cap message is wrong");
    }


}

int main()
{
    struct TestCase
    {
        const char* name;
        void (*run)();
    };

    const TestCase tests[] = {
        {"Buy add, copy ownership, and cancel", test_buy_add_and_cancel},
        {"Sell add and cancel", test_sell_add_and_cancel},
        {"Duplicate IDs rejected across both sides", test_duplicate_id},
        {"Zero quantity rejected", test_zero_quantity},
        {"Market orders accepted without resting in an empty book", test_market_orders_empty_book},
        {"Unknown cancellation leaves book unchanged", test_unknown_cancel},
        {"Cancel middle buy without damaging other orders", test_cancel_middle_buy},
        {"Cancel middle sell without damaging other orders", test_cancel_middle_sell},
        {"Price sorting and arrival order", test_price_order_and_fifo},
        {"Empty price levels removed; other levels preserved", test_remove_price_level},
        {"Cancelled IDs and removed levels can be reused", test_reuse_id_and_price_level},
        {"Index stores correct sides, prices, and iterators", test_index_locations},
        {"Non-crossing orders do not trade (both sides)", test_non_crossing_orders},
        {"Exact fills, cleanup, and filled ID reuse (both sides)", test_exact_fill_and_filled_id_reuse},
        {"Trades execute at resting prices (both sides)", test_execution_at_resting_price},
        {"Partial resting orders remain cancellable (both sides)", test_partial_resting_order},
        {"Incoming remainders and caller copy preserved (both sides)", test_incoming_remainder_and_caller_copy},
        {"Matching follows best price across levels (both sides)", test_matching_price_priority},
        {"Matching follows arrival order at same price (both sides)", test_matching_time_priority},
        {"Partial fills keep priority and trade history (both sides)", test_partial_fill_keeps_priority_and_history},
        {"Matching stops at the incoming limit (both sides)", test_stop_at_limit_price},
        {"Matching stops safely when opposite side empties (both sides)", test_opposite_side_exhausted},
        {"Rejected orders cannot match or change history (both sides)", test_rejections_before_matching},
        {"Stored incoming remainder can trade later (both sides)", test_remainder_can_trade_later},
        {"Market exact fills ignore supplied prices (both sides)", test_market_exact_fill_ignores_price},
        {"Market partial fills preserve resting remainders (both sides)", test_market_partial_resting_order},
        {"Market matching follows price-time priority (both sides)", test_market_price_and_time_priority},
        {"Unfilled market quantity is discarded permanently (both sides)", test_market_discards_unfilled_quantity},
        {"Market orders preserve same-side orders (both sides)", test_market_preserves_same_side_orders},
        {"Market validation and ID reuse (both sides)", test_invalid_market_orders_and_id_reuse},
        {"Unknown replacement leaves book unchanged (both sides)", test_replace_unknown_order},
        {"Zero-quantity replacement preserves original and priority (both sides)", test_replace_zero_preserves_original},
        {"Quantity replacement loses time priority (both sides)", test_replace_quantity_loses_priority},
        {"Identical replacement also loses priority (both sides)", test_replace_unchanged_terms_loses_priority},
        {"Price replacement moves levels and updates index (both sides)", test_replace_price_moves_level},
        {"Replacement can execute immediately and fully fill (both sides)", test_replace_can_fill_immediately},
        {"Partially filled replacement stores its remainder (both sides)", test_replace_partial_fill_stores_remainder},
        {"Replacement quantity means new remaining quantity (both sides)", test_replace_after_partial_fill_sets_remaining_quantity},
        {"Default quantity maximum is inclusive (both sides)", test_default_maximum_boundary},
        {"Invalid maximum update preserves previous setting", test_invalid_maximum_preserves_setting},
        {"Runtime maximum updates preserve existing orders (both sides)", test_runtime_quantity_limit_changes},
        {"Oversized limit and market orders cannot execute (both sides)", test_oversized_orders_cannot_match},
        {"Replacement validates maximum before cancellation (both sides)", test_replacement_respects_updated_maximum},
        {"Structured results explain rejection reasons", test_structured_rejection_reasons},
        {"Each submission keeps its own result", test_results_are_independent},
        {"Maximum quantity supports the full 64-bit range (both sides)", test_full_width_quantity_limit},
        {"Default band allows the full signed price range", test_default_band_allows_price_range},
        {"Price band includes both boundaries (both sides)", test_price_band_inclusive_boundaries},
        {"Out-of-band orders cannot match (both sides)", test_out_of_band_orders_cannot_match},
        {"Invalid band update preserves the previous configuration (both sides)", test_invalid_price_band_preserves_previous_band},
        {"Out-of-band replacement preserves order and priority (both sides)", test_out_of_band_replacement_preserves_order},
        {"Market order price fields bypass the entry band (both sides)", test_market_price_field_ignores_band},
        {"Runtime band updates preserve existing executable orders (both sides)", test_runtime_band_changes_preserve_existing_orders},
        {"Single-price and signed-price bands work (both sides)", test_single_tick_and_signed_price_bands},
        {"Existing order initializers default to client 1", test_default_client_identity},
        {"Stored orders retain their explicit client owners", test_explicit_client_ownership},
        {"Matching preserves client ownership (both sides)", test_matching_preserves_client_ownership},
        {"Replacement preserves original ownership (both sides)", test_replacement_preserves_client_ownership},
        {"Invalid client is rejected before matching (both sides)", test_invalid_client_rejected_before_matching},
        {"Active order IDs remain unique across clients", test_order_ids_shared_across_clients},
        {"Notional defaults and queries have no insertion side effects", test_notional_defaults_and_lookup},
        {"Client caps reject invalid updates and accept inclusive boundaries", test_notional_cap_updates},
        {"Both sides add positive exposure, independently per client", test_notional_clients_and_sides},
        {"Client cap rejection precedes matching and leaves IDs reusable", test_notional_cap_before_matching},
        {"Partial and full resting fills release notional exactly once", test_notional_partial_and_full_resting_fills},
        {"Incoming remainders use their own limit price", test_notional_incoming_remainder},
        {"Markets bypass open-notional caps and release resting exposure", test_notional_market_bypass},
        {"Multi-level sweeps debit the correct owners and prices", test_notional_sweep_owners_and_prices},
        {"Replacements receive original credit and rejected changes preserve FIFO", test_notional_replacement_credit_and_rejection},
        {"Matching replacements account only for their remaining quantities", test_notional_replacement_matching},
        {"Individual notional overflow rejects before matching", test_notional_product_overflow_before_matching},
        {"Combined client totals cannot overflow", test_notional_total_overflow},
        {"Overflowing replacements preserve their original orders", test_notional_replacement_overflow_preserves_original},
        {"Signed extreme prices use exact unsigned magnitudes", test_notional_signed_price_extremes},
        {"Negative prices do not offset positive notional", test_notional_negative_prices_do_not_net},
        {"Zero prices and zero caps support full-width quantities", test_notional_zero_price_and_zero_cap},
        {"Same-client matching maintains gross open exposure", test_notional_same_client_matching},
        {"Notional rejection reasons have useful messages", test_notional_rejection_messages}
    };

    int passed = 0;
    int failed = 0;
    for (const auto& test : tests)
    {
        try
        {
            test.run();
            ++passed;
            std::cout << "[PASS] " << test.name << '\n';
        }
        catch (const std::exception& error)
        {
            ++failed;
            std::cout << "[FAIL] " << test.name << ": " << error.what() << '\n';
        }
    }

    std::cout << '\n' << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
