#pragma once

#include <cstdint>

namespace lob
{
	using Price = int64_t;
	using Quantity = uint64_t;
	using OrderId = uint64_t;

	enum class Side : uint8_t
	{
		Buy,
		Sell
	};

	enum class OrderType : uint8_t
	{
		Limit,
		Market
	};

	struct Order {
		OrderId id;
		Side side;
		OrderType type;
		Price price;
		Quantity quantity;
	};

	struct Trade {
		OrderId buy_id;
		OrderId sell_id;
		Price price;
		Quantity quantity;
	};
}