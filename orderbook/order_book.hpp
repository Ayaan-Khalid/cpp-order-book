#pragma once

#include <functional>
#include <iterator>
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
		OrderResult add_order(const Order& order);
		bool cancel_order(OrderId order_id);
		OrderResult replace_order(OrderId id, Price new_price, Quantity new_quantity);
		bool set_max_quantity(Quantity value);
		bool set_price_band(Price minimum, Price maximum);

		// Disable copying: copied index iterators would still point into the original book
		OrderBook() = default;
		OrderBook(const OrderBook&) = delete;
		OrderBook& operator=(const OrderBook&) = delete;

		const std::vector<Trade>& trades() const;

	private:
		friend struct OrderBookTestAccess;
		using OrderList = std::list<Order>;
		bool crosses(const Order& order) const;
		std::vector<Trade> trades_;
		void match_buy(Order& incoming);
		void match_sell(Order& incoming);
		Quantity max_quantity_ = 1000;
		Price min_price_ = std::numeric_limits<Price>::lowest();
		Price max_price_ = std::numeric_limits<Price>::max();

		RejectReason validate_order(const Order& order) const;

		struct OrderLocation
		{
			Side side;
			Price price;
			OrderList::iterator position;
		};

		std::map<Price, OrderList, std::greater<Price>> bids_;
		std::map<Price, OrderList> asks_;

		std::unordered_map<OrderId, OrderLocation> order_index_;
	};
}