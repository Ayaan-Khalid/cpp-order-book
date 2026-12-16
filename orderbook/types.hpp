#pragma once

#include <cstdint>

namespace lob
{
	using Price = std::int64_t;
	using Quantity = std::uint64_t;
	using OrderId = std::uint64_t;
	using ClientId = std::uint64_t;
	using Notional = std::uint64_t;

	enum class Side : std::uint8_t
	{
		Buy,
		Sell
	};

	enum class OrderType : std::uint8_t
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
		// Keep five-field initializers associated with client 1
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
		InvalidClient,
		NotionalOverflow,
		ClientNotionalLimitExceeded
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
		case RejectReason::NotionalOverflow: return "Notional exceeds supported range";
		case RejectReason::ClientNotionalLimitExceeded: return "Client notional limit exceeded";
		}

		return "Unknown rejection reason";
	}
}