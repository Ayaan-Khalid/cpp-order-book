#include "order_book.hpp"

#include <algorithm>
#include <cassert>
#include <iterator>
#include <limits>
#include <stdexcept>

namespace lob
{
	OrderResult OrderBook::add_order(const Order& order)
	{
		// Validate before matching so rejected orders leave the book and trade log unchanged.
		if (order_index_.find(order.id) != order_index_.end())
		{
			return { false, RejectReason::DuplicateId };
		}

		RejectReason reason = validate_order(order);

		if (reason != RejectReason::None)
		{
			return { false, reason };
		}

		// Match using a local copy, preserving the caller's order
		Order incoming = order;

		if (incoming.side == Side::Buy)
		{
			match_buy(incoming);
		}
		else
		{
			match_sell(incoming);
		}

		// If the order is fully filled or is a market order, do not store it in the book
		if (incoming.quantity == 0 || incoming.type == OrderType::Market)
		{
			return { true, RejectReason::None };
		}
		
		// Store the order in the appropriate side of the book
		if (incoming.side == Side::Buy)
		{
			auto& level = bids_[incoming.price];
			level.push_back(incoming);
			auto position = std::prev(level.end());
			order_index_.emplace(incoming.id, OrderLocation{ incoming.side, incoming.price, position });
		}
		else
		{
			auto& level = asks_[incoming.price];
			level.push_back(incoming);
			auto position = std::prev(level.end());
			order_index_.emplace(incoming.id, OrderLocation{ incoming.side, incoming.price, position });
		}

		// Only the unfilled limit order remainder contributes to open notional.
		open_notional_[incoming.client_id] += validated_notional(incoming.price, incoming.quantity);

		return { true, RejectReason::None };
	}

	bool OrderBook::cancel_order(OrderId order_id)
	{
		// Look up order location
		auto index_it = order_index_.find(order_id);

		// Reject cancellation if order ID not found
		if (index_it == order_index_.end())
		{
			return false;
		}

		const auto& location = index_it->second;
		const auto& resting = *location.position;

		// Release the remaining notional before removing the order
		open_notional_.at(resting.client_id) -= validated_notional(resting.price, resting.quantity);

		// Remove order from list
		if (location.side == Side::Buy)
		{
			auto level_it = bids_.find(location.price);
			level_it->second.erase(location.position);

			// Remove price level if empty
			if (level_it->second.empty())
			{
				bids_.erase(level_it);
			}
		}
		else
		{
			auto level_it = asks_.find(location.price);
			level_it->second.erase(location.position);

			// Remove price level if empty
			if (level_it->second.empty())
			{
				asks_.erase(level_it);
			}
		}

		// Remove ID from index
		order_index_.erase(index_it);

		return true;
	}

	// Return true if the incoming order crosses the book
	bool OrderBook::crosses(const Order& order) const
	{
		if (order.side == Side::Buy)
		{
			return !asks_.empty() && (order.type == OrderType::Market || order.price >= asks_.begin()->first);
		}
		else
		{
			return !bids_.empty() && (order.type == OrderType::Market || order.price <= bids_.begin()->first);
		}
	}

	// Return the list of trades that have occurred
	const std::vector<Trade>& OrderBook::trades() const
	{
		return trades_;
	}

	// Match an incoming buy order against the book
	void OrderBook::match_buy(Order& incoming)
	{
		while (incoming.quantity > 0 && crosses(incoming))
		{
			auto level_it = asks_.begin();
			auto& resting = level_it->second.front();

			Quantity traded_quantity = std::min(incoming.quantity, resting.quantity);

			trades_.push_back(Trade{
				incoming.id,
				resting.id,
				resting.price,
				traded_quantity
				});

			// Release only the filled portion of the resting owner's notional
			open_notional_.at(resting.client_id) -= validated_notional(resting.price, traded_quantity);

			incoming.quantity -= traded_quantity;
			resting.quantity -= traded_quantity;

			if (resting.quantity == 0)
			{
				// The zero-quantity entry has no remaining notional to subtract
				cancel_order(resting.id);
			}
		}
	}

	// Match an incoming sell order against the book
	void OrderBook::match_sell(Order& incoming)
	{
		while (incoming.quantity > 0 && crosses(incoming))
		{
			auto level_it = bids_.begin();
			auto& resting = level_it->second.front();

			Quantity traded_quantity = std::min(incoming.quantity, resting.quantity);

			trades_.push_back(Trade{
				resting.id,
				incoming.id,
				resting.price,
				traded_quantity
				});

			// Release only the filled portion of the resting owner's notional
			open_notional_.at(resting.client_id) -= validated_notional(resting.price, traded_quantity);

			incoming.quantity -= traded_quantity;
			resting.quantity -= traded_quantity;

			if (resting.quantity == 0)
			{
				// The zero-quantity entry has no remaining notional to subtract
				cancel_order(resting.id);
			}
		}
	}

	// Replace an existing order with a new price and quantity
	OrderResult OrderBook::replace_order(
		OrderId id, Price new_price, Quantity new_quantity)
	{
		auto index_it = order_index_.find(id);
		if (index_it == order_index_.end())
		{
			return { false, RejectReason::UnknownOrder };
		}

		Order replacement = *index_it->second.position;
		const Notional released_notional =
			validated_notional(replacement.price, replacement.quantity);
		replacement.price = new_price;
		replacement.quantity = new_quantity;

		// Give credit for the original order without actually removing it yet
		const RejectReason reason = validate_order(replacement, released_notional);
		if (reason != RejectReason::None)
		{
			return { false, reason };
		}

		cancel_order(id);
		return add_order(replacement);
	}

	// Validate an order's parameters and return a rejection reason if invalid
	RejectReason OrderBook::validate_order(const Order& order, Notional released_notional) const
	{
		if (order.quantity == 0)
		{
			return RejectReason::ZeroQuantity;
		}

		if (order.quantity > max_quantity_)
		{
			return RejectReason::QuantityTooLarge;
		}

		if (order.side != Side::Buy && order.side != Side::Sell)
		{
			return RejectReason::InvalidSide;
		}

		if (order.type != OrderType::Limit
			&& order.type != OrderType::Market)
		{
			return RejectReason::InvalidOrderType;
		}

		// Reject invalid client identities
		if (order.client_id == 0)
		{
			return RejectReason::InvalidClient;
		}

		// Validate limit order entry prices against the inclusive configured band
		if (order.type == OrderType::Limit
			&& (order.price < min_price_ || order.price > max_price_))
		{
			return RejectReason::PriceOutsideBand;
		}

		// Validate that the order's notional fits within the client's remaining limit
		if (order.type == OrderType::Limit)
		{
			Notional notional = 0;
			if (!calculate_notional(order.price, order.quantity, notional))
			{
				return RejectReason::NotionalOverflow;
			}

			const Notional current = open_notional(order.client_id);
			assert(released_notional <= current);
			// A replacement receives credit for its original remaining notional
			const Notional remaining = current - released_notional;
			constexpr Notional maximum = std::numeric_limits<Notional>::max();

			if (notional > maximum - remaining)
			{
				return RejectReason::NotionalOverflow;
			}
			if (remaining + notional > client_notional_limit(order.client_id))
			{
				return RejectReason::ClientNotionalLimitExceeded;
			}
		}

		return RejectReason::None;
	}

	// Set the maximum quantity for new orders and replacements
	bool OrderBook::set_max_quantity(Quantity value)
	{
		if (value == 0)
		{
			return false;
		}

		max_quantity_ = value;
		return true;
	}

	// Set the inclusive entry-price band for new and replacement limit orders
	bool OrderBook::set_price_band(Price minimum, Price maximum)
	{
		if (minimum > maximum)
		{
			return false;
		}

		min_price_ = minimum;
		max_price_ = maximum;
		return true;
	}

	// Return the total notional value of a client's resting orders
	Notional OrderBook::open_notional(ClientId client_id) const
	{
		auto it = open_notional_.find(client_id);

		if (it == open_notional_.end())
		{
			return 0;
		}

		return it->second;
	}

	// Return the client's configured limit or the maximum representable notional
	Notional OrderBook::client_notional_limit(ClientId client_id) const
	{
		auto it = client_notional_limits_.find(client_id);
		return it == client_notional_limits_.end()
			? std::numeric_limits<Notional>::max() : it->second;
	}

	// Set the client limit, rejecting client 0 or a value below its current open notional
	bool OrderBook::set_client_notional_limit(ClientId client_id, Notional limit)
	{
		if (client_id == 0 || limit < open_notional(client_id))
		{
			return false;
		}
		client_notional_limits_[client_id] = limit;
		return true;
	}

	// Calculate absolute price x quantity, rejecting overflow
	bool OrderBook::calculate_notional(
		Price price, Quantity quantity, Notional& result)
	{
		Notional absolute_price;

		if (price < 0)
		{
			absolute_price = static_cast<Notional>(-(price + 1)) + 1;
		}
		else
		{
			absolute_price = static_cast<Notional>(price);
		}

		constexpr Notional maximum = std::numeric_limits<Notional>::max();

		if (absolute_price != 0 && quantity > maximum / absolute_price)
		{
			return false;
		}

		result = absolute_price * quantity;
		return true;
	}

	// Return absolute price x quantity, throwing if it is not representable
	Notional OrderBook::validated_notional(Price price, Quantity quantity)
	{
		Notional result = 0;
		if (!calculate_notional(price, quantity, result))
		{
			throw std::logic_error("Validated notional unexpectedly overflowed");
		}
		return result;
	}
}