#pragma once

#include <cstdint>

namespace lob
{
	using Price = int64_t;
	using Quantity = uint64_t;
	using OrderId = uint64_t;
	using ClientId = uint64_t;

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
		ClientId client_id = 1;
	};

	struct Trade {
		OrderId buy_id;
		OrderId sell_id;
		Price price;
		Quantity quantity;
	};

	enum class RejectReason : std::uint8_t
	{
		None,
		DuplicateId,
		ZeroQuantity,
		QuantityTooLarge,
		InvalidSide,
		InvalidOrderType,
		UnknownOrder,
		PriceOutsideBand,
		InvalidClient
	};

	struct OrderResult
	{
		bool accepted;
		RejectReason reason;
	};

	inline const char* reject_reason_text(RejectReason reason)
	{
		switch (reason)
		{
		case RejectReason::None: return "Accepted";
		case RejectReason::DuplicateId: return "Duplicate order ID";
		case RejectReason::ZeroQuantity: return "Quantity must be positive";
		case RejectReason::QuantityTooLarge: return "Quantity exceeds maximum";
		case RejectReason::InvalidSide: return "Invalid order side";
		case RejectReason::InvalidOrderType: return "Invalid order type";
		case RejectReason::UnknownOrder: return "Order not found";
		case RejectReason::PriceOutsideBand: return "Limit price outside configured band";
		case RejectReason::InvalidClient: return "Client ID must be positive";
		}

		return "Unknown rejection reason";
	}
}