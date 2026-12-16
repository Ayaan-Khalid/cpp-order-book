warning: in the working copy of 'orderbook/order_book_tests.cpp', LF will be replaced by CRLF the next time Git touches it
[1mdiff --git a/orderbook/main.cpp b/orderbook/main.cpp[m
[1mindex 468a09e..c8a0b57 100644[m
[1m--- a/orderbook/main.cpp[m
[1m+++ b/orderbook/main.cpp[m
[36m@@ -1,11 +1,11 @@[m
[32m+[m[32m#include "order_book.hpp"[m
[32m+[m
[32m+[m[32m#include <charconv>[m
 #include <iostream>[m
 #include <sstream>[m
 #include <string>[m
[31m-#include <charconv>[m
 #include <system_error>[m
 [m
[31m-#include "order_book.hpp"[m
[31m-[m
 int main()[m
 {[m
     std::cout << "Order book console. Type HELP for commands.\n";[m
[36m@@ -34,10 +34,26 @@[m [mint main()[m
 [m
         if (command == "QUIT")[m
         {[m
[32m+[m[32m            std::string extra;[m
[32m+[m
[32m+[m[32m            if (input >> extra)[m
[32m+[m[32m            {[m
[32m+[m[32m                std::cout << "Usage: QUIT\n";[m
[32m+[m[32m                continue;[m
[32m+[m[32m            }[m
[32m+[m
             break;[m
         }[m
         else if (command == "HELP")[m
         {[m
[32m+[m[32m            std::string extra;[m
[32m+[m
[32m+[m[32m            if (input >> extra)[m
[32m+[m[32m            {[m
[32m+[m[32m                std::cout << "Usage: HELP\n";[m
[32m+[m[32m                continue;[m
[32m+[m[32m            }[m
[32m+[m
             std::cout << "HELP - Show available commands\n";[m
             std::cout << "QUIT - Exit the program\n";[m
             std::cout << "BUY LIMIT <quantity> @ <price> - Place a limit buy\n";[m
[36m@@ -48,6 +64,8 @@[m [mint main()[m
             std::cout << "CANCEL <order_id> - Cancel an active order\n";[m
             std::cout << "REPLACE <order_id> <quantity> @ <price> - Replace an active order\n";[m
             std::cout << "CLIENT <client_id> - Select the owner of new orders\n";[m
[32m+[m[32m            std::cout << "NOTIONAL - Show the active client's open notional and limit\n";[m
[32m+[m[32m            std::cout << "NOTIONAL_LIMIT <limit> - Set the active client's notional limit\n";[m
         }[m
         else if (command == "CLIENT")[m
         {[m
[36m@@ -79,6 +97,51 @@[m [mint main()[m
             current_client = client;[m
             std::cout << "Active client: " << current_client << '\n';[m
         }[m
[32m+[m[32m        else if (command == "NOTIONAL")[m
[32m+[m[32m        {[m
[32m+[m[32m            std::string extra;[m
[32m+[m
[32m+[m[32m            if (input >> extra)[m
[32m+[m[32m            {[m
[32m+[m[32m                std::cout << "Usage: NOTIONAL\n";[m
[32m+[m[32m                continue;[m
[32m+[m[32m            }[m
[32m+[m
[32m+[m[32m            std::cout << "Client " << current_client[m
[32m+[m[32m                << ": open notional = " << book.open_notional(current_client)[m
[32m+[m[32m                << ", limit = " << book.client_notional_limit(current_client) << '\n';[m
[32m+[m[32m        }[m
[32m+[m[32m        else if (command == "NOTIONAL_LIMIT")[m
[32m+[m[32m        {[m
[32m+[m[32m            std::string limit_text;[m
[32m+[m[32m            std::string extra;[m
[32m+[m
[32m+[m[32m            if (!(input >> limit_text) || (input >> extra))[m
[32m+[m[32m            {[m
[32m+[m[32m                std::cout << "Usage: NOTIONAL_LIMIT <limit>\n";[m
[32m+[m[32m                continue;[m
[32m+[m[32m            }[m
[32m+[m
[32m+[m[32m            lob::Notional limit{};[m
[32m+[m[32m            const auto result = std::from_chars([m
[32m+[m[32m                limit_text.data(),[m[41m [m
[32m+[m[32m                limit_text.data() + limit_text.size(),[m[41m [m
[32m+[m[32m                limit[m
[32m+[m[32m            );[m
[32m+[m
[32m+[m[32m            if (result.ec != std::errc{} || result.ptr != limit_text.data() + limit_text.size())[m
[32m+[m[32m            {[m
[32m+[m[32m                std::cout << "Limit must be a non-negative whole number within uint64_t range.\n";[m
[32m+[m[32m                continue;[m
[32m+[m[32m            }[m
[32m+[m[32m            if (!book.set_client_notional_limit(current_client, limit))[m
[32m+[m[32m            {[m
[32m+[m[32m                std::cout << "Limit cannot be below the client's current open notional.\n";[m
[32m+[m[32m                continue;[m
[32m+[m[32m            }[m
[32m+[m
[32m+[m[32m            std::cout << "Client " << current_client << " notional limit: " << limit << '\n';[m
[32m+[m[32m        }[m
         else if (command == "BUY" || command == "SELL")[m
         {[m
             std::string type;[m
[36m@@ -253,13 +316,13 @@[m [mint main()[m
             lob::OrderId id{};[m
             lob::Quantity quantity{};[m
 [m
[31m-            auto id_result = std::from_chars([m
[32m+[m[32m            const auto id_result = std::from_chars([m
                 id_text.data(),[m
                 id_text.data() + id_text.size(),[m
                 id[m
             );[m
 [m
[31m-            auto quantity_result = std::from_chars([m
[32m+[m[32m            const auto quantity_result = std::from_chars([m
                 quantity_text.data(),[m
                 quantity_text.data() + quantity_text.size(),[m
                 quantity[m
[1mdiff --git a/orderbook/order_book.cpp b/orderbook/order_book.cpp[m
[1mindex e5736ba..548abc2 100644[m
[1m--- a/orderbook/order_book.cpp[m
[1m+++ b/orderbook/order_book.cpp[m
[36m@@ -1,7 +1,10 @@[m
 #include "order_book.hpp"[m
 [m
 #include <algorithm>[m
[32m+[m[32m#include <cassert>[m
 #include <iterator>[m
[32m+[m[32m#include <limits>[m
[32m+[m[32m#include <stdexcept>[m
 [m
 namespace lob[m
 {[m
[36m@@ -53,6 +56,10 @@[m [mnamespace lob[m
 			auto position = std::prev(level.end());[m
 			order_index_.emplace(incoming.id, OrderLocation{ incoming.side, incoming.price, position });[m
 		}[m
[32m+[m
[32m+[m		[32m// Only the unfilled limit order remainder contributes to open notional.[m
[32m+[m		[32mopen_notional_[incoming.client_id] += validated_notional(incoming.price, incoming.quantity);[m
[32m+[m
 		return { true, RejectReason::None };[m
 	}[m
 [m
[36m@@ -68,6 +75,10 @@[m [mnamespace lob[m
 		}[m
 [m
 		const auto& location = index_it->second;[m
[32m+[m		[32mconst auto& resting = *location.position;[m
[32m+[m
[32m+[m		[32m// Release the remaining notional before removing the order[m
[32m+[m		[32mopen_notional_.at(resting.client_id) -= validated_notional(resting.price, resting.quantity);[m
 [m
 		// Remove order from list[m
 		if (location.side == Side::Buy)[m
[36m@@ -135,11 +146,15 @@[m [mnamespace lob[m
 				traded_quantity[m
 				});[m
 [m
[32m+[m			[32m// Release only the filled portion of the resting owner's notional[m
[32m+[m			[32mopen_notional_.at(resting.client_id) -= validated_notional(resting.price, traded_quantity);[m
[32m+[m
 			incoming.quantity -= traded_quantity;[m
 			resting.quantity -= traded_quantity;[m
 [m
 			if (resting.quantity == 0)[m
 			{[m
[32m+[m				[32m// The zero-quantity entry has no remaining notional to subtract[m
 				cancel_order(resting.id);[m
 			}[m
 		}[m
[36m@@ -162,11 +177,15 @@[m [mnamespace lob[m
 				traded_quantity[m
 				});[m
 [m
[32m+[m			[32m// Release only the filled portion of the resting owner's notional[m
[32m+[m			[32mopen_notional_.at(resting.client_id) -= validated_notional(resting.price, traded_quantity);[m
[32m+[m
 			incoming.quantity -= traded_quantity;[m
 			resting.quantity -= traded_quantity;[m
 [m
 			if (resting.quantity == 0)[m
 			{[m
[32m+[m				[32m// The zero-quantity entry has no remaining notional to subtract[m
 				cancel_order(resting.id);[m
 			}[m
 		}[m
[36m@@ -177,18 +196,19 @@[m [mnamespace lob[m
 		OrderId id, Price new_price, Quantity new_quantity)[m
 	{[m
 		auto index_it = order_index_.find(id);[m
[31m-[m
 		if (index_it == order_index_.end())[m
 		{[m
 			return { false, RejectReason::UnknownOrder };[m
 		}[m
 [m
 		Order replacement = *index_it->second.position;[m
[32m+[m		[32mconst Notional released_notional =[m
[32m+[m			[32mvalidated_notional(replacement.price, replacement.quantity);[m
 		replacement.price = new_price;[m
 		replacement.quantity = new_quantity;[m
 [m
[31m-		RejectReason reason = validate_order(replacement);[m
[31m-[m
[32m+[m		[32m// Give credit for the original order without actually removing it yet[m
[32m+[m		[32mconst RejectReason reason = validate_order(replacement, released_notional);[m
 		if (reason != RejectReason::None)[m
 		{[m
 			return { false, reason };[m
[36m@@ -199,7 +219,7 @@[m [mnamespace lob[m
 	}[m
 [m
 	// Validate an order's parameters and return a rejection reason if invalid[m
[31m-	RejectReason OrderBook::validate_order(const Order& order) const[m
[32m+[m	[32mRejectReason OrderBook::validate_order(const Order& order, Notional released_notional) const[m
 	{[m
 		if (order.quantity == 0)[m
 		{[m
[36m@@ -234,10 +254,36 @@[m [mnamespace lob[m
 		{[m
 			return RejectReason::PriceOutsideBand;[m
 		}[m
[32m+[m
[32m+[m		[32m// Validate that the order's notional fits within the client's remaining limit[m
[32m+[m		[32mif (order.type == OrderType::Limit)[m
[32m+[m		[32m{[m
[32m+[m			[32mNotional notional = 0;[m
[32m+[m			[32mif (!calculate_notional(order.price, order.quantity, notional))[m
[32m+[m			[32m{[m
[32m+[m				[32mreturn RejectReason::NotionalOverflow;[m
[32m+[m			[32m}[m
[32m+[m
[32m+[m			[32mconst Notional current = open_notional(order.client_id);[m
[32m+[m			[32massert(released_notional <= current);[m
[32m+[m			[32m// A replacement receives credit for its original remaining notional[m
[32m+[m			[32mconst Notional remaining = current - released_notional;[m
[32m+[m			[32mconstexpr Notional maximum = std::numeric_limits<Notional>::max();[m
[32m+[m
[32m+[m			[32mif (notional > maximum - remaining)[m
[32m+[m			[32m{[m
[32m+[m				[32mreturn RejectReason::NotionalOverflow;[m
[32m+[m			[32m}[m
[32m+[m			[32mif (remaining + notional > client_notional_limit(order.client_id))[m
[32m+[m			[32m{[m
[32m+[m				[32mreturn RejectReason::ClientNotionalLimitExceeded;[m
[32m+[m			[32m}[m
[32m+[m		[32m}[m
[32m+[m
 		return RejectReason::None;[m
 	}[m
 [m
[31m-	// Set the maximum allowed quantity for orders in the book[m
[32m+[m	[32m// Set the maximum quantity for new orders and replacements[m
 	bool OrderBook::set_max_quantity(Quantity value)[m
 	{[m
 		if (value == 0)[m
[36m@@ -249,7 +295,7 @@[m [mnamespace lob[m
 		return true;[m
 	}[m
 [m
[31m-	// Set the minimum and maximum allowed prices for limit orders in the book[m
[32m+[m	[32m// Set the inclusive entry-price band for new and replacement limit orders[m
 	bool OrderBook::set_price_band(Price minimum, Price maximum)[m
 	{[m
 		if (minimum > maximum)[m
[36m@@ -261,4 +307,73 @@[m [mnamespace lob[m
 		max_price_ = maximum;[m
 		return true;[m
 	}[m
[32m+[m
[32m+[m	[32m// Return the total notional value of a client's resting orders[m
[32m+[m	[32mNotional OrderBook::open_notional(ClientId client_id) const[m
[32m+[m	[32m{[m
[32m+[m		[32mauto it = open_notional_.find(client_id);[m
[32m+[m
[32m+[m		[32mif (it == open_notional_.end())[m
[32m+[m		[32m{[m
[32m+[m			[32mreturn 0;[m
[32m+[m		[32m}[m
[32m+[m
[32m+[m		[32mreturn it->second;[m
[32m+[m	[32m}[m
[32m+[m
[32m+[m	[32m// Return the client's configured limit or the maximum representable notional[m
[32m+[m	[32mNotional OrderBook::client_notional_limit(ClientId client_id) const[m
[32m+[m	[32m{[m
[32m+[m		[32mauto it = client_notional_limits_.find(client_id);[m
[32m+[m		[32mreturn it == client_notional_limits_.end()[m
[32m+[m			[32m? std::numeric_limits<Notional>::max() : it->second;[m
[32m+[m	[32m}[m
[32m+[m
[32m+[m	[32m// Set the client limit, rejecting client 0 or a value below its current open notional[m
[32m+[m	[32mbool OrderBook::set_client_notional_limit(ClientId client_id, Notional limit)[m
[32m+[m	[32m{[m
[32m+[m		[32mif (client_id == 0 || limit < open_notional(client_id))[m
[32m+[m		[32m{[m
[32m+[m			[32mreturn false;[m
[32m+[m		[32m}[m
[32m+[m		[32mclient_notional_limits_[client_id] = limit;[m
[32m+[m		[32mreturn true;[m
[32m+[m	[32m}[m
[32m+[m
[32m+[m	[32m// Calculate absolute price x quantity, rejecting overflow[m
[32m+[m	[32mbool OrderBook::calculate_notional([m
[32m+[m		[32mPrice price, Quantity quantity, Notional& result)[m
[32m+[m	[32m{[m
[32m+[m		[32mNotional absolute_price;[m
[32m+[m
[32m+[m		[32mif (price < 0)[m
[32m+[m		[32m{[m
[32m+[m			[32mabsolute_price = static_cast<Notional>(-(price + 1)) + 1;[m
[32m+[m		[32m}[m
[32m+[m		[32melse[m
[32m+[m		[32m{[m
[32m+[m			[32mabsolute_price = static_cast<Notional>(price);[m
[32m+[m		[32m}[m
[32m+[m
[32m+[m		[32mconstexpr Notional maximum = std::numeric_limits<Notional>::max();[m
[32m+[m
[32m+[m		[32mif (absolute_price != 0 && quantity > maximum / absolute_price)[m
[32m+[m		[32m{[m
[32m+[m			[32mreturn false;[m
[32m+[m		[32m}[m
[32m+[m
[32m+[m		[32mresult = absolute_price * quantity;[m
[32m+[m		[32mreturn true;[m
[32m+[m	[32m}[m
[32m+[m
[32m+[m	[32m// Return absolute price x quantity, throwing if it is not representable[m
[32m+[m	[32mNotional OrderBook::validated_notional(Price price, Quantity quantity)[m
[32m+[m	[32m{[m
[32m+[m		[32mNotional result = 0;[m
[32m+[m		[32mif (!calculate_notional(price, quantity, result))[m
[32m+[m		[32m{[m
[32m+[m			[32mthrow std::logic_error("Validated notional unexpectedly overflowed");[m
[32m+[m		[32m}[m
[32m+[m		[32mreturn result;[m
[32m+[m	[32m}[m
 }[m
\ No newline at end of file[m
[1mdiff --git a/orderbook/order_book.hpp b/orderbook/order_book.hpp[m
[1mindex d51489a..e1b9e6b 100644[m
[1m--- a/orderbook/order_book.hpp[m
[1m+++ b/orderbook/order_book.hpp[m
[36m@@ -1,7 +1,6 @@[m
 #pragma once[m
 [m
 #include <functional>[m
[31m-#include <iterator>[m
 #include <limits>[m
 #include <list>[m
 #include <map>[m
[36m@@ -15,31 +14,28 @@[m [mnamespace lob[m
 	class OrderBook[m
 	{[m
 	public:[m
[32m+[m		[32mOrderBook() = default;[m
[32m+[m
[32m+[m		[32m// Disable copying: copied index iterators would point into the original book[m
[32m+[m		[32mOrderBook(const OrderBook&) = delete;[m
[32m+[m		[32mOrderBook& operator=(const OrderBook&) = delete;[m
[32m+[m
 		OrderResult add_order(const Order& order);[m
 		bool cancel_order(OrderId order_id);[m
 		OrderResult replace_order(OrderId id, Price new_price, Quantity new_quantity);[m
[32m+[m
 		bool set_max_quantity(Quantity value);[m
 		bool set_price_band(Price minimum, Price maximum);[m
[31m-[m
[31m-		// Disable copying: copied index iterators would still point into the original book[m
[31m-		OrderBook() = default;[m
[31m-		OrderBook(const OrderBook&) = delete;[m
[31m-		OrderBook& operator=(const OrderBook&) = delete;[m
[32m+[m		[32mbool set_client_notional_limit(ClientId client_id, Notional limit);[m
 [m
 		const std::vector<Trade>& trades() const;[m
[32m+[m		[32mNotional open_notional(ClientId client_id) const;[m
[32m+[m		[32mNotional client_notional_limit(ClientId client_id) const;[m
 [m
 	private:[m
 		friend struct OrderBookTestAccess;[m
[31m-		using OrderList = std::list<Order>;[m
[31m-		bool crosses(const Order& order) const;[m
[31m-		std::vector<Trade> trades_;[m
[31m-		void match_buy(Order& incoming);[m
[31m-		void match_sell(Order& incoming);[m
[31m-		Quantity max_quantity_ = 1000;[m
[31m-		Price min_price_ = std::numeric_limits<Price>::lowest();[m
[31m-		Price max_price_ = std::numeric_limits<Price>::max();[m
 [m
[31m-		RejectReason validate_order(const Order& order) const;[m
[32m+[m		[32musing OrderList = std::list<Order>;[m
 [m
 		struct OrderLocation[m
 		{[m
[36m@@ -48,9 +44,23 @@[m [mnamespace lob[m
 			OrderList::iterator position;[m
 		};[m
 [m
[32m+[m		[32mRejectReason validate_order(const Order& order, Notional released_notional = 0) const;[m
[32m+[m		[32mbool crosses(const Order& order) const;[m
[32m+[m		[32mvoid match_buy(Order& incoming);[m
[32m+[m		[32mvoid match_sell(Order& incoming);[m
[32m+[m
[32m+[m		[32mstatic bool calculate_notional(Price price, Quantity quantity, Notional& result);[m
[32m+[m		[32mstatic Notional validated_notional(Price price, Quantity quantity);[m
[32m+[m
[32m+[m		[32mQuantity max_quantity_ = 1000;[m
[32m+[m		[32mPrice min_price_ = std::numeric_limits<Price>::lowest();[m
[32m+[m		[32mPrice max_price_ = std::numeric_limits<Price>::max();[m
[32m+[m
 		std::map<Price, OrderList, std::greater<Price>> bids_;[m
 		std::map<Price, OrderList> asks_;[m
[31m-[m
 		std::unordered_map<OrderId, OrderLocation> order_index_;[m
[32m+[m		[32mstd::unordered_map<ClientId, Notional> open_notional_;[m
[32m+[m		[32mstd::unordered_map<ClientId, Notional> client_notional_limits_;[m
[32m+[m		[32mstd::vector<Trade> trades_;[m
 	};[m
 }[m
\ No newline at end of file[m
[1mdiff --git a/orderbook/order_book_tests.cpp b/orderbook/order_book_tests.cpp[m
[1mindex 7920198..59f0953 100644[m
[1m--- a/orderbook/order_book_tests.cpp[m
[1m+++ b/orderbook/order_book_tests.cpp[m
[36m@@ -6,6 +6,7 @@[m
 #include <iostream>[m
 #include <iterator>[m
 #include <limits>[m
[32m+[m[32m#include <sstream>[m
 #include <stdexcept>[m
 [m
 namespace lob[m
[36m@@ -28,6 +29,16 @@[m [mnamespace lob[m
         {[m
             return book.order_index_;[m
         }[m
[32m+[m
[32m+[m[32m        static const auto& accounted(const OrderBook& book)[m
[32m+[m[32m        {[m
[32m+[m[32m            return book.open_notional_;[m
[32m+[m[32m        }[m
[32m+[m
[32m+[m[32m        static const auto& caps(const OrderBook& book)[m
[32m+[m[32m        {[m
[32m+[m[32m            return book.client_notional_limits_;[m
[32m+[m[32m        }[m
     };[m
 }[m
 [m
[36m@@ -1096,12 +1107,13 @@[m [mnamespace[m
             lob::OrderBook book;[m
             const auto maximum = std::numeric_limits<lob::Quantity>::max();[m
             check(book.set_max_quantity(maximum), "Full-width maximum should be accepted");[m
[31m-            check_result(book.add_order(limit(1, opposite(side), 100, maximum)), lob::RejectReason::None);[m
[32m+[m[32m            // Price 1 keeps maximum quantity's notional representable.[m
[32m+[m[32m            check_result(book.add_order(limit(1, opposite(side), 1, maximum)), lob::RejectReason::None);[m
             check_result(book.add_order(lob::Order{[m
                              2, side, lob::OrderType::Market, 0, maximum}),[m
                          lob::RejectReason::None);[m
             check(book.trades().size() == 1, "Expected one full-width quantity trade");[m
[31m-            check_trade(book.trades().at(0), side, 2, 1, 100, maximum);[m
[32m+[m[32m            check_trade(book.trades().at(0), side, 2, 1, 1, maximum);[m
             check_empty(book);[m
         }[m
     }[m
[36m@@ -1375,6 +1387,412 @@[m [mnamespace[m
     }[m
 }[m
 [m
[32m+[m[32mnamespace[m
[32m+[m[32m{[m
[32m+[m[32m    // Independently recompute totals from the actual resting orders.[m
[32m+[m[32m    void check_notional_invariants(const lob::OrderBook& book)[m
[32m+[m[32m    {[m
[32m+[m[32m        std::unordered_map<lob::ClientId, lob::Notional> expected;[m
[32m+[m[32m        std::size_t count = 0;[m
[32m+[m[32m        const auto inspect = [&](const auto& levels, lob::Side side)[m
[32m+[m[32m        {[m
[32m+[m[32m            for (const auto& level : levels)[m
[32m+[m[32m            {[m
[32m+[m[32m                check(!level.second.empty(), "Empty price level retained");[m
[32m+[m[32m                for (const auto& order : level.second)[m
[32m+[m[32m                {[m
[32m+[m[32m                    check(order.quantity > 0 && order.type == lob::OrderType::Limit,[m
[32m+[m[32m                          "Only positive remaining limit quantities may rest");[m
[32m+[m[32m                    check(order.side == side && order.price == level.first,[m
[32m+[m[32m                          "Order stored at the wrong side or price");[m
[32m+[m[32m                    const auto& location = Access::index(book).at(order.id);[m
[32m+[m[32m                    check(location.side == side && location.price == order.price[m
[32m+[m[32m                              && &*location.position == &order,[m
[32m+[m[32m                          "Index must point to the actual resting order");[m
[32m+[m[32m                    auto magnitude = static_cast<lob::Notional>(order.price);[m
[32m+[m[32m                    if (order.price < 0)[m
[32m+[m[32m                    {[m
[32m+[m[32m                        magnitude = lob::Notional{0} - magnitude;[m
[32m+[m[32m                    }[m
[32m+[m[32m                    constexpr auto maximum = std::numeric_limits<lob::Notional>::max();[m
[32m+[m[32m                    check(magnitude == 0 || order.quantity <= maximum / magnitude,[m
[32m+[m[32m                          "An unrepresentable order was stored");[m
[32m+[m[32m                    const auto amount = magnitude * order.quantity;[m
[32m+[m[32m                    auto& total = expected[order.client_id];[m
[32m+[m[32m                    check(amount <= maximum - total, "A client's true total overflows");[m
[32m+[m[32m                    total += amount;[m
[32m+[m[32m                    ++count;[m
[32m+[m[32m                }[m
[32m+[m[32m            }[m
[32m+[m[32m        };[m
[32m+[m[32m        inspect(Access::bids(book), lob::Side::Buy);[m
[32m+[m[32m        inspect(Access::asks(book), lob::Side::Sell);[m
[32m+[m[32m        check(count == Access::index(book).size(), "Index has extra entries");[m
[32m+[m[32m        for (const auto& entry : expected)[m
[32m+[m[32m        {[m
[32m+[m[32m            check(book.open_notional(entry.first) == entry.second,[m
[32m+[m[32m                  "Counter differs from the orders' actual remaining notional");[m
[32m+[m[32m        }[m
[32m+[m[32m        for (const auto& entry : Access::accounted(book))[m
[32m+[m[32m        {[m
[32m+[m[32m            check(entry.second == expected[entry.first], "Counter retained phantom exposure");[m
[32m+[m[32m            check(entry.second <= book.client_notional_limit(entry.first), "Client cap exceeded");[m
[32m+[m[32m        }[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    std::string fingerprint(const lob::OrderBook& book)[m
[32m+[m[32m    {[m
[32m+[m[32m        std::ostringstream out;[m
[32m+[m[32m        const auto append = [&](const auto& levels)[m
[32m+[m[32m        {[m
[32m+[m[32m            for (const auto& level : levels)[m
[32m+[m[32m            {[m
[32m+[m[32m                out << "P" << level.first << ':';[m
[32m+[m[32m                for (const auto& order : level.second)[m
[32m+[m[32m                {[m
[32m+[m[32m                    out << order.id << ',' << order.price << ',' << order.quantity[m
[32m+[m[32m                        << ',' << order.client_id << ';';[m
[32m+[m[32m                }[m
[32m+[m[32m            }[m
[32m+[m[32m        };[m
[32m+[m[32m        out << 'B'; append(Access::bids(book));[m
[32m+[m[32m        out << 'A'; append(Access::asks(book));[m
[32m+[m[32m        out << 'T';[m
[32m+[m[32m        for (const auto& trade : book.trades())[m
[32m+[m[32m        {[m
[32m+[m[32m            out << trade.buy_id << ',' << trade.sell_id << ',' << trade.price[m
[32m+[m[32m                << ',' << trade.quantity << ';';[m
[32m+[m[32m        }[m
[32m+[m[32m        const std::map<lob::ClientId, lob::Notional> totals([m
[32m+[m[32m            Access::accounted(book).begin(), Access::accounted(book).end());[m
[32m+[m[32m        const std::map<lob::ClientId, lob::Notional> caps([m
[32m+[m[32m            Access::caps(book).begin(), Access::caps(book).end());[m
[32m+[m[32m        out << 'N';[m
[32m+[m[32m        for (const auto& entry : totals) out << entry.first << ':' << entry.second << ';';[m
[32m+[m[32m        out << 'C';[m
[32m+[m[32m        for (const auto& entry : caps) out << entry.first << ':' << entry.second << ';';[m
[32m+[m[32m        return out.str();[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_defaults_and_lookup()[m
[32m+[m[32m    {[m
[32m+[m[32m        lob::OrderBook book;[m
[32m+[m[32m        constexpr auto maximum = std::numeric_limits<lob::Notional>::max();[m
[32m+[m[32m        check(book.open_notional(11) == 0, "Unknown client must have zero exposure");[m
[32m+[m[32m        check(book.client_notional_limit(11) == maximum, "Default cap must be the type maximum");[m
[32m+[m[32m        check(book.open_notional(0) == 0, "Invalid client must have no exposure");[m
[32m+[m[32m        check(Access::accounted(book).empty() && Access::caps(book).empty(),[m
[32m+[m[32m              "Queries must not insert entries");[m
[32m+[m[32m        check(!book.set_client_notional_limit(0, 100), "Client zero cannot have a cap");[m
[32m+[m[32m        check(Access::caps(book).empty(), "Invalid setter must not insert a cap");[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_cap_updates()[m
[32m+[m[32m    {[m
[32m+[m[32m        for (auto side : {lob::Side::Buy, lob::Side::Sell})[m
[32m+[m[32m        {[m
[32m+[m[32m            lob::OrderBook book;[m
[32m+[m[32m            check(book.set_client_notional_limit(11, 1000), "Initial cap should succeed");[m
[32m+[m[32m            check_result(book.add_order(limit(1, side, 100, 5, 11)), lob::RejectReason::None);[m
[32m+[m[32m            const auto before = fingerprint(book);[m
[32m+[m[32m            check(!book.set_client_notional_limit(11, 499), "Cannot lower cap below exposure");[m
[32m+[m[32m            check(fingerprint(book) == before, "Rejected setter changed state");[m
[32m+[m[32m            check(book.set_client_notional_limit(11, 500), "Cap may equal current exposure");[m
[32m+[m[32m            check(book.set_client_notional_limit(11, 2000), "Cap may be raised");[m
[32m+[m[32m            check(book.cancel_order(1), "Cancellation should succeed");[m
[32m+[m[32m            check(book.set_client_notional_limit(11, 0), "Zero cap allowed at zero exposure");[m
[32m+[m[32m            check_notional_invariants(book);[m
[32m+[m[32m        }[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_clients_and_sides()[m
[32m+[m[32m    {[m
[32m+[m[32m        lob::OrderBook book;[m
[32m+[m[32m        check_result(book.add_order(limit(1, lob::Side::Buy, 100, 3, 11)), lob::RejectReason::None);[m
[32m+[m[32m        check_result(book.add_order(limit(2, lob::Side::Sell, 110, 2, 11)), lob::RejectReason::None);[m
[32m+[m[32m        check_result(book.add_order(limit(3, lob::Side::Buy, 99, 2, 22)), lob::RejectReason::None);[m
[32m+[m[32m        check(book.open_notional(11) == 520, "Both sides must contribute positively");[m
[32m+[m[32m        check(book.open_notional(22) == 198, "Client totals must be independent");[m
[32m+[m[32m        check(book.cancel_order(1), "First order should cancel");[m
[32m+[m[32m        check(book.open_notional(11) == 220 && book.open_notional(22) == 198,[m
[32m+[m[32m              "Cancellation charged the wrong client or amount");[m
[32m+[m[32m        check_notional_invariants(book);[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_cap_before_matching()[m
[32m+[m[32m    {[m
[32m+[m[32m        for (auto side : {lob::Side::Buy, lob::Side::Sell})[m
[32m+[m[32m        {[m
[32m+[m[32m            lob::OrderBook book;[m
[32m+[m[32m            const lob::Price same_side_price = side == lob::Side::Buy ? 99 : 101;[m
[32m+[m[32m            const auto old_amount = static_cast<lob::Notional>(same_side_price) * 2;[m
[32m+[m[32m            check(book.set_client_notional_limit(11, old_amount + 200), "Cap should succeed");[m
[32m+[m[32m            check_result(book.add_order(limit(1, side, same_side_price, 2, 11)), lob::RejectReason::None);[m
[32m+[m[32m            check_result(book.add_order(limit(2, opposite(side), 100, 10, 22)), lob::RejectReason::None);[m
[32m+[m[32m            const auto before = fingerprint(book);[m
[32m+[m[32m            check_result(book.add_order(limit(3, side, 100, 3, 11)),[m
[32m+[m[32m                         lob::RejectReason::ClientNotionalLimitExceeded);[m
[32m+[m[32m            check(fingerprint(book) == before, "Cap rejection changed liquidity, totals, or trades");[m
[32m+[m[32m            check_result(book.add_order(limit(3, side, 100, 2, 11)), lob::RejectReason::None);[m
[32m+[m[32m            check(book.open_notional(11) == old_amount, "Fully filled incoming order must not rest");[m
[32m+[m[32m            check(book.open_notional(22) == 800, "Resting owner must lose the filled notional");[m
[32m+[m[32m            check_notional_invariants(book);[m
[32m+[m[32m        }[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_partial_and_full_resting_fills()[m
[32m+[m[32m    {[m
[32m+[m[32m        for (auto side : {lob::Side::Buy, lob::Side::Sell})[m
[32m+[m[32m        {[m
[32m+[m[32m            lob::OrderBook book;[m
[32m+[m[32m            check_result(book.add_order(limit(1, opposite(side), 100, 10, 11)), lob::RejectReason::None);[m
[32m+[m[32m            check_result(book.add_order(lob::Order{2, side, lob::OrderType::Market, 0, 4, 22}),[m
[32m+[m[32m                         lob::RejectReason::None);[m
[32m+[m[32m            check(book.open_notional(11) == 600 && book.open_notional(22) == 0,[m
[32m+[m[32m                  "Partial fill should release only filled resting exposure");[m
[32m+[m[32m            check_result(book.add_order(lob::Order{3, side, lob::OrderType::Market, 0, 6, 22}),[m
[32m+[m[32m                         lob::RejectReason::None);[m
[32m+[m[32m            check(book.open_notional(11) == 0, "Full fill must release exactly once");[m
[32m+[m[32m            check(!book.cancel_order(1), "Filled ID must be removed");[m
[32m+[m[32m            check_empty(book);[m
[32m+[m[32m            check_notional_invariants(book);[m
[32m+[m[32m        }[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_incoming_remainder()[m
[32m+[m[32m    {[m
[32m+[m[32m        for (auto side : {lob::Side::Buy, lob::Side::Sell})[m
[32m+[m[32m        {[m
[32m+[m[32m            lob::OrderBook book;[m
[32m+[m[32m            const lob::Price incoming_price = side == lob::Side::Buy ? 105 : 95;[m
[32m+[m[32m            check_result(book.add_order(limit(1, opposite(side), 100, 3, 22)), lob::RejectReason::None);[m
[32m+[m[32m            check_result(book.add_order(limit(2, side, incoming_price, 5, 11)), lob::RejectReason::None);[m
[32m+[m[32m            check(book.open_notional(11) == static_cast<lob::Notional>(incoming_price) * 2,[m
[32m+[m[32m                  "Incoming remainder must use its own limit price");[m
[32m+[m[32m            check(book.open_notional(22) == 0, "Filled resting owner should have zero exposure");[m
[32m+[m[32m            check(book.cancel_order(2), "Incoming remainder should cancel");[m
[32m+[m[32m            check(book.open_notional(11) == 0, "Cancelling remainder must clear its exposure");[m
[32m+[m[32m            check_notional_invariants(book);[m
[32m+[m[32m        }[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_market_bypass()[m
[32m+[m[32m    {[m
[32m+[m[32m        for (auto side : {lob::Side::Buy, lob::Side::Sell})[m
[32m+[m[32m        {[m
[32m+[m[32m            lob::OrderBook book;[m
[32m+[m[32m            check(book.set_client_notional_limit(11, 0), "Zero cap should succeed");[m
[32m+[m[32m            check_result(book.add_order(limit(1, opposite(side), 100, 3, 22)), lob::RejectReason::None);[m
[32m+[m[32m            const auto before = fingerprint(book);[m
[32m+[m[32m            check_result(book.add_order(limit(2, side, 100, 3, 11)),[m
[32m+[m[32m                         lob::RejectReason::ClientNotionalLimitExceeded);[m
[32m+[m[32m            check(fingerprint(book) == before, "Immediately filling limit still needs admission capacity");[m
[32m+[m[32m            check_result(book.add_order(lob::Order{2, side, lob::OrderType::Market,[m
[32m+[m[32m                             std::numeric_limits<lob::Price>::lowest(), 5, 11}),[m
[32m+[m[32m                         lob::RejectReason::None);[m
[32m+[m[32m            check(book.open_notional(11) == 0 && book.open_notional(22) == 0,[m
[32m+[m[32m                  "Market order must not reserve notional");[m
[32m+[m[32m            check_empty(book);[m
[32m+[m[32m            check_notional_invariants(book);[m
[32m+[m[32m        }[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_sweep_owners_and_prices()[m
[32m+[m[32m    {[m
[32m+[m[32m        for (auto side : {lob::Side::Buy, lob::Side::Sell})[m
[32m+[m[32m        {[m
[32m+[m[32m            lob::OrderBook book;[m
[32m+[m[32m            const lob::Price next_price = side == lob::Side::Buy ? 101 : 99;[m
[32m+[m[32m            check_result(book.add_order(limit(1, opposite(side), 100, 2, 11)), lob::RejectReason::None);[m
[32m+[m[32m            check_result(book.add_order(limit(2, opposite(side), next_price, 3, 22)), lob::RejectReason::None);[m
[32m+[m[32m            check_result(book.add_order(limit(3, opposite(side), next_price, 4, 11)), lob::RejectReason::None);[m
[32m+[m[32m            check_result(book.add_order(lob::Order{4, side, lob::OrderType::Market, 0, 6, 33}),[m
[32m+[m[32m                         lob::RejectReason::None);[m
[32m+[m[32m            check(book.open_notional(11) == static_cast<lob::Notional>(next_price) * 3,[m
[32m+[m[32m                  "Sweep debited the wrong price or resting owner");[m
[32m+[m[32m            check(book.open_notional(22) == 0 && book.open_notional(33) == 0,[m
[32m+[m[32m                  "Sweep retained filled or incoming exposure");[m
[32m+[m[32m            check_notional_invariants(book);[m
[32m+[m[32m        }[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_replacement_credit_and_rejection()[m
[32m+[m[32m    {[m
[32m+[m[32m        for (auto side : {lob::Side::Buy, lob::Side::Sell})[m
[32m+[m[32m        {[m
[32m+[m[32m            lob::OrderBook book;[m
[32m+[m[32m            check(book.set_client_notional_limit(11, 700), "Cap should succeed");[m
[32m+[m[32m            check_result(book.add_order(limit(1, side, 100, 5, 11)), lob::RejectReason::None);[m
[32m+[m[32m            check_result(book.add_order(limit(2, side, 100, 2, 11)), lob::RejectReason::None);[m
[32m+[m[32m            check_result(book.replace_order(1, 100, 5), lob::RejectReason::None);[m
[32m+[m[32m            check(book.open_notional(11) == 700, "Replacement must credit the original first");[m
[32m+[m[32m            const auto before = fingerprint(book);[m
[32m+[m[32m            check_result(book.replace_order(2, 100, 3), lob::RejectReason::ClientNotionalLimitExceeded);[m
[32m+[m[32m            check(fingerprint(book) == before, "Rejected replacement must preserve priority and totals");[m
[32m+[m[32m            check_result(book.replace_order(1, 100, 3), lob::RejectReason::None);[m
[32m+[m[32m            check(book.open_notional(11) == 500 && stored_order(book, 1).client_id == 11,[m
[32m+[m[32m                  "Shrinking replacement should release exposure and preserve ownership");[m
[32m+[m[32m            check_notional_invariants(book);[m
[32m+[m[32m        }[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_replacement_matching()[m
[32m+[m[32m    {[m
[32m+[m[32m        for (auto side : {lob::Side::Buy, lob::Side::Sell})[m
[32m+[m[32m        {[m
[32m+[m[32m            lob::OrderBook book;[m
[32m+[m[32m            const lob::Price old_price = side == lob::Side::Buy ? 90 : 110;[m
[32m+[m[32m            const lob::Price new_price = side == lob::Side::Buy ? 105 : 95;[m
[32m+[m[32m            check_result(book.add_order(limit(1, side, old_price, 5, 11)), lob::RejectReason::None);[m
[32m+[m[32m            check_result(book.add_order(limit(2, opposite(side), 100, 3, 22)), lob::RejectReason::None);[m
[32m+[m[32m            check_result(book.replace_order(1, new_price, 5), lob::RejectReason::None);[m
[32m+[m[32m            check(book.open_notional(11) == static_cast<lob::Notional>(new_price) * 2,[m
[32m+[m[32m                  "Replacement must count only its remainder at the replacement price");[m
[32m+[m[32m            check(book.open_notional(22) == 0, "Matching replacement must release resting exposure");[m
[32m+[m[32m            check_notional_invariants(book);[m
[32m+[m[32m        }[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_product_overflow_before_matching()[m
[32m+[m[32m    {[m
[32m+[m[32m        for (auto side : {lob::Side::Buy, lob::Side::Sell})[m
[32m+[m[32m        {[m
[32m+[m[32m            lob::OrderBook book;[m
[32m+[m[32m            const auto price = side == lob::Side::Buy[m
[32m+[m[32m                ? std::numeric_limits<lob::Price>::max()[m
[32m+[m[32m                : std::numeric_limits<lob::Price>::lowest();[m
[32m+[m[32m            check_result(book.add_order(limit(1, opposite(side), 1, 10, 22)), lob::RejectReason::None);[m
[32m+[m[32m            const auto before = fingerprint(book);[m
[32m+[m[32m            check_result(book.add_order(limit(2, side, price, 3, 11)), lob::RejectReason::NotionalOverflow);[m
[32m+[m[32m            check(fingerprint(book) == before, "Overflow must reject before matching or reserving ID");[m
[32m+[m[32m            check_result(book.add_order(limit(2, side, 1, 1, 11)), lob::RejectReason::None);[m
[32m+[m[32m            check_notional_invariants(book);[m
[32m+[m[32m        }[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_total_overflow()[m
[32m+[m[32m    {[m
[32m+[m[32m        for (auto side : {lob::Side::Buy, lob::Side::Sell})[m
[32m+[m[32m        {[m
[32m+[m[32m            lob::OrderBook book;[m
[32m+[m[32m            constexpr auto maximum = std::numeric_limits<lob::Notional>::max();[m
[32m+[m[32m            check(book.set_max_quantity(maximum), "Maximum quantity should succeed");[m
[32m+[m[32m            check_result(book.add_order(limit(1, side, 1, maximum, 11)), lob::RejectReason::None);[m
[32m+[m[32m            const auto before = fingerprint(book);[m
[32m+[m[32m            check_result(book.add_order(limit(2, side, 1, 1, 11)), lob::RejectReason::NotionalOverflow);[m
[32m+[m[32m            check(fingerprint(book) == before, "Total overflow changed existing exposure");[m
[32m+[m[32m            check_result(book.add_order(limit(2, side, 1, 1, 22)), lob::RejectReason::None);[m
[32m+[m[32m            check_result(book.add_order(limit(3, side, 0, 1, 11)), lob::RejectReason::None);[m
[32m+[m[32m            check(book.open_notional(11) == maximum && book.open_notional(22) == 1,[m
[32m+[m[32m                  "Maximum exposure must be exact and isolated per client");[m
[32m+[m[32m            check(book.cancel_order(1), "Full-width exposure should cancel");[m
[32m+[m[32m            check(book.open_notional(11) == 0, "Zero-priced order contributes zero");[m
[32m+[m[32m            check_notional_invariants(book);[m
[32m+[m[32m        }[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_replacement_overflow_preserves_original()[m
[32m+[m[32m    {[m
[32m+[m[32m        for (auto side : {lob::Side::Buy, lob::Side::Sell})[m
[32m+[m[32m        {[m
[32m+[m[32m            lob::OrderBook book;[m
[32m+[m[32m            constexpr auto maximum = std::numeric_limits<lob::Notional>::max();[m
[32m+[m[32m            check(book.set_max_quantity(maximum), "Maximum quantity should succeed");[m
[32m+[m[32m            check_result(book.add_order(limit(1, side, 1, maximum - 5, 11)), lob::RejectReason::None);[m
[32m+[m[32m            check_result(book.add_order(limit(2, side, 1, 4, 11)), lob::RejectReason::None);[m
[32m+[m[32m            const auto before = fingerprint(book);[m
[32m+[m[32m            check_result(book.replace_order(1, 1, maximum - 3), lob::RejectReason::NotionalOverflow);[m
[32m+[m[32m            check(fingerprint(book) == before, "Aggregate overflow replacement removed the original");[m
[32m+[m[32m            check_result(book.replace_order(1, 2, maximum - 5), lob::RejectReason::NotionalOverflow);[m
[32m+[m[32m            check(fingerprint(book) == before, "Product overflow replacement changed the original");[m
[32m+[m[32m            check_result(book.replace_order(1, 1, maximum - 6), lob::RejectReason::None);[m
[32m+[m[32m            check(book.open_notional(11) == maximum - 2, "Replacement credit lost precision");[m
[32m+[m[32m            check_notional_invariants(book);[m
[32m+[m[32m        }[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_signed_price_extremes()[m
[32m+[m[32m    {[m
[32m+[m[32m        for (auto side : {lob::Side::Buy, lob::Side::Sell})[m
[32m+[m[32m        {[m
[32m+[m[32m            lob::OrderBook book;[m
[32m+[m[32m            constexpr auto lowest = std::numeric_limits<lob::Price>::lowest();[m
[32m+[m[32m            constexpr auto highest = std::numeric_limits<lob::Price>::max();[m
[32m+[m[32m            constexpr auto maximum = std::numeric_limits<lob::Notional>::max();[m
[32m+[m[32m            check_result(book.add_order(limit(1, side, lowest, 1, 11)), lob::RejectReason::None);[m
[32m+[m[32m            check(book.open_notional(11) == (lob::Notional{1} << 63), "INT64_MIN magnitude is wrong");[m
[32m+[m[32m            check_result(book.add_order(limit(2, side, highest, 1, 11)), lob::RejectReason::None);[m
[32m+[m[32m            check(book.open_notional(11) == maximum, "Signed extremes should sum to UINT64_MAX");[m
[32m+[m[32m            check_result(book.replace_order(1, lowest, 1), lob::RejectReason::None);[m
[32m+[m[32m            const auto before = fingerprint(book);[m
[32m+[m[32m            check_result(book.add_order(limit(3, side, lowest, 2, 22)), lob::RejectReason::NotionalOverflow);[m
[32m+[m[32m            check(fingerprint(book) == before, "INT64_MIN product overflow changed state");[m
[32m+[m[32m            check(book.cancel_order(1), "INT64_MIN order should cancel");[m
[32m+[m[32m            check(book.open_notional(11) == static_cast<lob::Notional>(highest),[m
[32m+[m[32m                  "Cancelling negative price must subtract its magnitude");[m
[32m+[m[32m            check_notional_invariants(book);[m
[32m+[m[32m        }[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_negative_prices_do_not_net()[m
[32m+[m[32m    {[m
[32m+[m[32m        lob::OrderBook book;[m
[32m+[m[32m        check_result(book.add_order(limit(1, lob::Side::Buy, -100, 3, 11)), lob::RejectReason::None);[m
[32m+[m[32m        check_result(book.add_order(limit(2, lob::Side::Sell, 110, 2, 11)), lob::RejectReason::None);[m
[32m+[m[32m        check(book.open_notional(11) == 520, "Negative price must contribute its absolute value");[m
[32m+[m[32m        check_result(book.add_order(lob::Order{3, lob::Side::Sell, lob::OrderType::Market, 0, 1, 22}),[m
[32m+[m[32m                     lob::RejectReason::None);[m
[32m+[m[32m        check(book.open_notional(11) == 420, "Negative-price fill must release magnitude");[m
[32m+[m[32m        check_notional_invariants(book);[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_zero_price_and_zero_cap()[m
[32m+[m[32m    {[m
[32m+[m[32m        for (auto side : {lob::Side::Buy, lob::Side::Sell})[m
[32m+[m[32m        {[m
[32m+[m[32m            lob::OrderBook book;[m
[32m+[m[32m            constexpr auto maximum = std::numeric_limits<lob::Quantity>::max();[m
[32m+[m[32m            check(book.set_max_quantity(maximum), "Maximum quantity should succeed");[m
[32m+[m[32m            check(book.set_client_notional_limit(11, 0), "Zero cap should succeed");[m
[32m+[m[32m            check(book.set_client_notional_limit(22, 0), "Zero cap should succeed");[m
[32m+[m[32m            check_result(book.add_order(limit(1, opposite(side), 0, maximum, 11)), lob::RejectReason::None);[m
[32m+[m[32m            check_result(book.add_order(lob::Order{2, side, lob::OrderType::Market,[m
[32m+[m[32m                             std::numeric_limits<lob::Price>::lowest(), maximum, 22}),[m
[32m+[m[32m                         lob::RejectReason::None);[m
[32m+[m[32m            check_empty(book);[m
[32m+[m[32m            check_notional_invariants(book);[m
[32m+[m[32m        }[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_same_client_matching()[m
[32m+[m[32m    {[m
[32m+[m[32m        for (auto side : {lob::Side::Buy, lob::Side::Sell})[m
[32m+[m[32m        {[m
[32m+[m[32m            lob::OrderBook book;[m
[32m+[m[32m            check(book.set_client_notional_limit(11, 799), "Cap should succeed");[m
[32m+[m[32m            check_result(book.add_order(limit(1, opposite(side), 100, 3, 11)), lob::RejectReason::None);[m
[32m+[m[32m            const auto before = fingerprint(book);[m
[32m+[m[32m            check_result(book.add_order(limit(2, side, 100, 5, 11)),[m
[32m+[m[32m                         lob::RejectReason::ClientNotionalLimitExceeded);[m
[32m+[m[32m            check(fingerprint(book) == before, "Admission must not credit possible future self-fills");[m
[32m+[m[32m            check(book.set_client_notional_limit(11, 800), "Exact admission cap should succeed");[m
[32m+[m[32m            check_result(book.add_order(limit(2, side, 100, 5, 11)), lob::RejectReason::None);[m
[32m+[m[32m            check(book.open_notional(11) == 200, "Self-fill must release resting notional before adding remainder");[m
[32m+[m[32m            check_notional_invariants(book);[m
[32m+[m[32m        }[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m[32m    void test_notional_rejection_messages()[m
[32m+[m[32m    {[m
[32m+[m[32m        check(std::string(lob::reject_reason_text(lob::RejectReason::NotionalOverflow))[m
[32m+[m[32m                  == "Notional exceeds supported range", "Overflow message is wrong");[m
[32m+[m[32m        check(std::string(lob::reject_reason_text(lob::RejectReason::ClientNotionalLimitExceeded))[m
[32m+[m[32m                  == "Client notional limit exceeded", "Client cap message is wrong");[m
[32m+[m[32m    }[m
[32m+[m
[32m+[m
[32m+[m[32m}[m
[32m+[m
 int main()[m
 {[m
     struct TestCase[m
[36m@@ -1443,7 +1861,25 @@[m [mint main()[m
         {"Matching preserves client ownership (both sides)", test_matching_preserves_client_ownership},[m
         {"Replacement preserves original ownership (both sides)", test_replacement_preserves_client_ownership},[m
         {"Invalid client is rejected before matching (both sides)", test_invalid_client_rejected_before_matching},[m
[31m-        {"Active order IDs remain unique across clients", test_order_ids_shared_across_clients}[m
[32m+[m[32m        {"Active order IDs remain unique across clients", test_order_ids_shared_across_clients},[m
[32m+[m[32m        {"Notional defaults and queries have no insertion side effects", test_notional_defaults_and_lookup},[m
[32m+[m[32m        {"Client caps reject invalid updates and accept inclusive boundaries", test_notional_cap_updates},[m
[32m+[m[32m        {"Both sides add positive exposure, independently per client", test_notional_clients_and_sides},[m
[32m+[m[32m        {"Client cap rejection precedes matching and leaves IDs reusable", test_notional_cap_before_matching},[m
[32m+[m[32m        {"Partial and full resting fills release notional exactly once", test_notional_partial_and_full_resting_fills},[m
[32m+[m[32m        {"Incoming remainders use their own limit price", test_notional_incoming_remainder},[m
[32m+[m[32m        {"Markets bypass open-notional caps and release resting exposure", test_notional_market_bypass},[m
[32m+[m[32m        {"Multi-level sweeps debit the correct owners and prices", test_notional_sweep_owners_and_prices},[m
[32m+[m[32m        {"Replacements receive original credit and rejected changes preserve FIFO", test_notional_replacement_credit_and_rejection},[m
[32m+[m[32m        {"Matching replacements account only for their remaining quantities", test_notional_replacement_matching},[m
[32m+[m[32m        {"Individual notional overflow rejects before matching", test_notional_product_overflow_before_matching},[m
[32m+[m[32m        {"Combined client totals cannot overflow", test_notional_total_overflow},[m
[32m+[m[32m        {"Overflowing replacements preserve their original orders", test_notional_replacement_overflow_preserves_original},[m
[32m+[m[32m        {"Signed extreme prices use exact unsigned magnitudes", test_notional_signed_price_extremes},[m
[32m+[m[32m        {"Negative prices do not offset positive notional", test_notional_negative_prices_do_not_net},[m
[32m+[m[32m        {"Zero prices and zero caps support full-width quantities", test_notional_zero_price_and_zero_cap},[m
[32m+[m[32m        {"Same-client matching maintains gross open exposure", test_notional_same_client_matching},[m
[32m+[m[32m        {"Notional rejection reasons have useful messages", test_notional_rejection_messages}[m
     };[m
 [m
     int passed = 0;[m
[1mdiff --git a/orderbook/orderbook.vcxproj b/orderbook/orderbook.vcxproj[m
[1mindex cfd039b..13b7907 100644[m
[1m--- a/orderbook/orderbook.vcxproj[m
[1m+++ b/orderbook/orderbook.vcxproj[m
[36m@@ -140,11 +140,14 @@[m
   </ItemDefinitionGroup>[m
   <ItemGroup>[m
     <ClCompile Include="main.cpp">[m
[32m+[m[32m      <ExcludedFromBuild Condition="'$(Configuration)|$(Platform)'=='Debug|x64'">false</ExcludedFromBuild>[m
[32m+[m[32m      <ExcludedFromBuild Condition="'$(Configuration)|$(Platform)'=='Release|x64'">false</ExcludedFromBuild>[m
[32m+[m[32m    </ClCompile>[m
[32m+[m[32m    <ClCompile Include="order_book.cpp" />[m
[32m+[m[32m    <ClCompile Include="order_book_tests.cpp">[m
       <ExcludedFromBuild Condition="'$(Configuration)|$(Platform)'=='Debug|x64'">true</ExcludedFromBuild>[m
       <ExcludedFromBuild Condition="'$(Configuration)|$(Platform)'=='Release|x64'">true</ExcludedFromBuild>[m
     </ClCompile>[m
[31m-    <ClCompile Include="order_book.cpp" />[m
[31m-    <ClCompile Include="order_book_tests.cpp" />[m
   </ItemGroup>[m
   <ItemGroup>[m
     <ClInclude Include="order_book.hpp" />[m
[1mdiff --git a/orderbook/types.hpp b/orderbook/types.hpp[m
[1mindex 3e9e662..2558cc7 100644[m
[1m--- a/orderbook/types.hpp[m
[1m+++ b/orderbook/types.hpp[m
[36m@@ -4,18 +4,19 @@[m
 [m
 namespace lob[m
 {[m
[31m-	using Price = int64_t;[m
[31m-	using Quantity = uint64_t;[m
[31m-	using OrderId = uint64_t;[m
[31m-	using ClientId = uint64_t;[m
[32m+[m	[32musing Price = std::int64_t;[m
[32m+[m	[32musing Quantity = std::uint64_t;[m
[32m+[m	[32musing OrderId = std::uint64_t;[m
[32m+[m	[32musing ClientId = std::uint64_t;[m
[32m+[m	[32musing Notional = std::uint64_t;[m
 [m
[31m-	enum class Side : uint8_t[m
[32m+[m	[32menum class Side : std::uint8_t[m
 	{[m
 		Buy,[m
 		Sell[m
 	};[m
 [m
[31m-	enum class OrderType : uint8_t[m
[32m+[m	[32menum class OrderType : std::uint8_t[m
 	{[m
 		Limit,[m
 		Market[m
[36m@@ -27,6 +28,7 @@[m [mnamespace lob[m
 		OrderType type;[m
 		Price price;[m
 		Quantity quantity;[m
[32m+[m		[32m// Keep five-field initializers associated with client 1[m
 		ClientId client_id = 1;[m
 	};[m
 [m
[36m@@ -47,7 +49,9 @@[m [mnamespace lob[m
 		InvalidOrderType,[m
 		UnknownOrder,[m
 		PriceOutsideBand,[m
[31m-		InvalidClient[m
[32m+[m		[32mInvalidClient,[m
[32m+[m		[32mNotionalOverflow,[m
[32m+[m		[32mClientNotionalLimitExceeded[m
 	};[m
 [m
 	struct OrderResult[m
[36m@@ -69,6 +73,8 @@[m [mnamespace lob[m
 		case RejectReason::UnknownOrder: return "Order not found";[m
 		case RejectReason::PriceOutsideBand: return "Limit price outside configured band";[m
 		case RejectReason::InvalidClient: return "Client ID must be positive";[m
[32m+[m		[32mcase RejectReason::NotionalOverflow: return "Notional exceeds supported range";[m
[32m+[m		[32mcase RejectReason::ClientNotionalLimitExceeded: return "Client notional limit exceeded";[m
 		}[m
 [m
 		return "Unknown rejection reason";[m
