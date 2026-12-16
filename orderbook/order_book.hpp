#pragma once

#include <functional>
#include <limits>
#include <list>
#include <map>
#include <unordered_map>
#include <vector>

#include "types.hpp"

namespace lob
{
	class OrderBook
	{
	public:
		OrderBook() = default;

		// Disable copying: copied index iterators would point into the original book
		OrderBook(const OrderBook&) = delete;
		OrderBook& operator=(const OrderBook&) = delete;

		OrderResult add_order(const Order& order);
		bool cancel_order(OrderId order_id);
		OrderResult replace_order(OrderId id, Price new_price, Quantity new_quantity);

		bool set_max_quantity(Quantity value);
		bool set_price_band(Price minimum, Price maximum);
		bool set_client_notional_limit(ClientId client_id, Notional limit);

		const std::vector<Trade>& trades() const;
		Notional open_notional(ClientId client_id) const;
		Notional client_notional_limit(ClientId client_id) const;

	private:
		friend struct OrderBookTestAccess;

		using OrderList = std::list<Order>;

		struct OrderLocation
		{
			Side side;
			Price price;
			OrderList::iterator position;
		};

		RejectReason validate_order(const Order& order, Notional released_notional = 0) const;
		bool crosses(const Order& order) const;
		void match_buy(Order& incoming);
		void match_sell(Order& incoming);

		static bool calculate_notional(Price price, Quantity quantity, Notional& result);
		static Notional validated_notional(Price price, Quantity quantity);

		Quantity max_quantity_ = 1000;
		Price min_price_ = std::numeric_limits<Price>::lowest();
		Price max_price_ = std::numeric_limits<Price>::max();

		std::map<Price, OrderList, std::greater<Price>> bids_;
		std::map<Price, OrderList> asks_;
		std::unordered_map<OrderId, OrderLocation> order_index_;
		std::unordered_map<ClientId, Notional> open_notional_;
		std::unordered_map<ClientId, Notional> client_notional_limits_;
		std::vector<Trade> trades_;
	};
}