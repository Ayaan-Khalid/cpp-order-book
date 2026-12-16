#include "order_book.hpp"

#include <charconv>
#include <iostream>
#include <sstream>
#include <string>
#include <system_error>

int main()
{
    std::cout << "Order book console. Type HELP for commands.\n";
    std::string line;
    lob::OrderBook book;
    book.set_price_band(9500, 10500);
    lob::OrderId next_id = 1;
    lob::ClientId current_client = 1;

    while (true)
    {
        std::cout << "> ";

        if (!std::getline(std::cin, line))
        {
            break;
        }

        std::istringstream input(line);
        std::string command;

        if (!(input >> command))
        {
            continue;
        }

        if (command == "QUIT")
        {
            std::string extra;

            if (input >> extra)
            {
                std::cout << "Usage: QUIT\n";
                continue;
            }

            break;
        }
        else if (command == "HELP")
        {
            std::string extra;

            if (input >> extra)
            {
                std::cout << "Usage: HELP\n";
                continue;
            }

            std::cout << "HELP - Show available commands\n";
            std::cout << "QUIT - Exit the program\n";
            std::cout << "BUY LIMIT <quantity> @ <price> - Place a limit buy\n";
            std::cout << "SELL LIMIT <quantity> @ <price> - Place a limit sell\n";
            std::cout << "TRADES - Show all executed trades\n";
            std::cout << "BUY MARKET <quantity> - Place a market buy\n";
            std::cout << "SELL MARKET <quantity> - Place a market sell\n";
            std::cout << "CANCEL <order_id> - Cancel an active order\n";
            std::cout << "REPLACE <order_id> <quantity> @ <price> - Replace an active order\n";
            std::cout << "CLIENT <client_id> - Select the owner of new orders\n";
            std::cout << "NOTIONAL - Show the active client's open notional and limit\n";
            std::cout << "NOTIONAL_LIMIT <limit> - Set the active client's notional limit\n";
        }
        else if (command == "CLIENT")
        {
            std::string client_text;
            std::string extra;

            if (!(input >> client_text) || (input >> extra))
            {
                std::cout << "Usage: CLIENT <client_id>\n";
                continue;
            }

            lob::ClientId client{};

            auto result = std::from_chars(
                client_text.data(),
                client_text.data() + client_text.size(),
                client
            );

            if (result.ec != std::errc{}
                || result.ptr != client_text.data() + client_text.size()
                || client == 0)
            {
                std::cout << "Client ID must be a positive whole number.\n";
                continue;
            }

            current_client = client;
            std::cout << "Active client: " << current_client << '\n';
        }
        else if (command == "NOTIONAL")
        {
            std::string extra;

            if (input >> extra)
            {
                std::cout << "Usage: NOTIONAL\n";
                continue;
            }

            std::cout << "Client " << current_client
                << ": open notional = " << book.open_notional(current_client)
                << ", limit = " << book.client_notional_limit(current_client) << '\n';
        }
        else if (command == "NOTIONAL_LIMIT")
        {
            std::string limit_text;
            std::string extra;

            if (!(input >> limit_text) || (input >> extra))
            {
                std::cout << "Usage: NOTIONAL_LIMIT <limit>\n";
                continue;
            }

            lob::Notional limit{};
            const auto result = std::from_chars(
                limit_text.data(), 
                limit_text.data() + limit_text.size(), 
                limit
            );

            if (result.ec != std::errc{} || result.ptr != limit_text.data() + limit_text.size())
            {
                std::cout << "Limit must be a non-negative whole number within uint64_t range.\n";
                continue;
            }
            if (!book.set_client_notional_limit(current_client, limit))
            {
                std::cout << "Limit cannot be below the client's current open notional.\n";
                continue;
            }

            std::cout << "Client " << current_client << " notional limit: " << limit << '\n';
        }
        else if (command == "BUY" || command == "SELL")
        {
            std::string type;
            std::string quantity_text;
            std::string extra;
            lob::Price price{};
            lob::OrderType order_type;

            if (!(input >> type >> quantity_text))
            {
                std::cout << "Expected an order type and quantity.\n";
                continue;
            }

            if (type == "LIMIT")
            {
                std::string separator;

                if (!(input >> separator >> price) || separator != "@")
                {
                    std::cout << "Usage: BUY|SELL LIMIT <quantity> @ <price>\n";
                    continue;
                }

                order_type = lob::OrderType::Limit;
            }
            else if (type == "MARKET")
            {
                order_type = lob::OrderType::Market;
            }
            else
            {
                std::cout << "Order type must be LIMIT or MARKET.\n";
                continue;
            }

            if (input >> extra)
            {
                std::cout << "Unexpected extra input.\n";
                continue;
            }

            lob::Quantity quantity{};

            auto result = std::from_chars(
                quantity_text.data(),
                quantity_text.data() + quantity_text.size(),
                quantity
            );

            if (result.ec != std::errc{} || result.ptr != quantity_text.data() + quantity_text.size() || quantity == 0)
            {
                std::cout << "Quantity must be a positive whole number.\n";
                continue;
            }

            lob::Side side;

            if (command == "BUY")
            {
                side = lob::Side::Buy;
            }
            else
            {
                side = lob::Side::Sell;
            }

            lob::Order order{
                next_id,
                side,
                order_type,
                price,
                quantity,
                current_client
            };

            const auto submission = book.add_order(order);

            if (submission.accepted)
            {
                std::cout << "Accepted order " << next_id << '\n';
                ++next_id;
            }
            else
            {
                std::cout << "Order rejected: "
                    << lob::reject_reason_text(submission.reason)
                    << '\n';
            }
        }
        else if (command == "TRADES")
        {
            std::string extra;

            if (input >> extra)
            {
                std::cout << "Usage: TRADES\n";
                continue;
            }

            const auto& trades = book.trades();

            if (trades.empty())
            {
                std::cout << "No trades yet.\n";
                continue;
            }

            for (const auto& trade : trades)
            {
                std::cout
                    << "Buy " << trade.buy_id
                    << " | Sell " << trade.sell_id
                    << " | Price " << trade.price
                    << " | Quantity " << trade.quantity
                    << '\n';
            }
        }
        else if (command == "CANCEL")
        {
            std::string id_text;
            std::string extra;

            if (!(input >> id_text) || (input >> extra))
            {
                std::cout << "Usage: CANCEL <order_id>\n";
                continue;
            }

            lob::OrderId id{};

            auto result = std::from_chars(
                id_text.data(),
                id_text.data() + id_text.size(),
                id
            );

            if (result.ec != std::errc{}
                || result.ptr != id_text.data() + id_text.size()
                || id == 0)
            {
                std::cout << "Order ID must be a positive whole number.\n";
                continue;
            }

            if (book.cancel_order(id))
            {
                std::cout << "Cancelled order " << id << '\n';
            }
            else
            {
                std::cout << "Order not found.\n";
            }
        }
        else if (command == "REPLACE")
        {
            std::string id_text;
            std::string quantity_text;
            std::string separator;
            std::string extra;
            lob::Price price{};

            if (!(input >> id_text >> quantity_text >> separator >> price)
                || separator != "@"
                || (input >> extra))
            {
                std::cout
                    << "Usage: REPLACE <order_id> <quantity> @ <price>\n";
                continue;
            }

            lob::OrderId id{};
            lob::Quantity quantity{};

            const auto id_result = std::from_chars(
                id_text.data(),
                id_text.data() + id_text.size(),
                id
            );

            const auto quantity_result = std::from_chars(
                quantity_text.data(),
                quantity_text.data() + quantity_text.size(),
                quantity
            );

            if (id_result.ec != std::errc{}
                || id_result.ptr != id_text.data() + id_text.size()
                || id == 0
                || quantity_result.ec != std::errc{}
                || quantity_result.ptr
                != quantity_text.data() + quantity_text.size()
                || quantity == 0)
            {
                std::cout
                    << "Order ID and quantity must be positive whole numbers.\n";
                continue;
            }

            const auto replacement =
                book.replace_order(id, price, quantity);

            if (replacement.accepted)
            {
                std::cout << "Replaced order " << id << '\n';
            }
            else
            {
                std::cout << "Replacement rejected: "
                    << lob::reject_reason_text(replacement.reason)
                    << '\n';
            }
        }
        else
        {
            std::cout << "Unknown command: " << command << '\n';
        }
    }
    return 0;
}