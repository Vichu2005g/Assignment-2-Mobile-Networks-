#include "crow.h"
#include <chrono>
#include <iomanip>
#include <ctime>

//simple product structure
struct Product {
    int id;
    std::string name;
    std::string description;
    double price;
    std::string image;
};

struct CartItem {
    std::string name;
    int quantity;
};

//data for our 4 products
std::vector<Product> products = {
    {1, "Sleek Smartphone", "High-end smartphone with a beautiful display.", 900.0, "/static/images/smartphone.webp"},
    {2, "Ultra Laptop", "Powerful and portable laptop for all your needs.", 1300.0, "/static/images/laptop.webp"},
    {3, "Pro Headphones", "Noise-canceling headphones for immersive sound.", 300.0, "/static/images/headphones.webp"},
    {4, "Smart Luxury Watch", "Elegant smartwatch with health tracking.", 400.0, "/static/images/watch.webp"}
};

//in memory cart to store items until login
std::vector<CartItem> sessionCart;

//helper to decode URL-encoded strings like product names with spaces
std::string url_decode(const std::string& value) {
    std::string result;
    result.reserve(value.size());
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '%' && i + 2 < value.size()) {
            std::string hex = value.substr(i + 1, 2);
            char c = static_cast<char>(std::strtol(hex.c_str(), nullptr, 16));
            result += c;
            i += 2;
        } else if (value[i] == '+') {
            result += ' ';
        } else {
            result += value[i];
        }
    }
    return result;
}

int main() {
    try {
        crow::mustache::set_base("templates");
        crow::mustache::set_global_base("templates");
        crow::SimpleApp app;

        // REQ1 - Default root route
        CROW_ROUTE(app, "/")([]() {
            auto page = crow::mustache::load("index.html");
            return page.render();
        });

        // REQ3 - Product detail route
        CROW_ROUTE(app, "/product/<int>")([](int id) {
            if (id < 1 || id > 4) return crow::response(404);
            auto& p = products[id - 1];
            crow::mustache::context ctx;
            ctx["id"] = p.id;
            ctx["name"] = p.name;
            ctx["description"] = p.description;
            ctx["price"] = p.price;
            ctx["image"] = p.image;
            return crow::response(crow::mustache::load("product.html").render(ctx));
        });

        // REQ4 - Add to cart route (Stores in memory now)
        CROW_ROUTE(app, "/add_to_cart/<int>/<string>").methods(crow::HTTPMethod::POST)([](int quantity, std::string productName) {
            std::string decodedName = url_decode(productName);
            sessionCart.push_back({decodedName, quantity});
            return crow::response(200, "Added to session cart");
        });

        // REQ6a - Checkout page with summary
        CROW_ROUTE(app, "/checkout")([]() {
            crow::mustache::context ctx;
            crow::json::wvalue::list items;
            int index = 0;
            for (const auto& item : sessionCart) {
                crow::json::wvalue cart_item;
                cart_item["name"] = item.name;
                cart_item["quantity"] = item.quantity;
                cart_item["index"] = index++;
                items.push_back(std::move(cart_item));
            }
            ctx["cart_items"] = std::move(items);
            ctx["cart_empty"] = sessionCart.empty();

            crow::response res(crow::mustache::load("checkout.html").render(ctx));
            res.code = 401; // Unauthorized
            return res;
        });

        // Add removal route
        CROW_ROUTE(app, "/remove_from_cart/<int>").methods(crow::HTTPMethod::POST)([](int index) {
            if (index >= 0 && index < (int)sessionCart.size()) {
                sessionCart.erase(sessionCart.begin() + index);
                return crow::response(200, "Removed from session cart");
            }
            return crow::response(400, "Invalid index");
        });

        // REQ6b-d - Handle Login and Commit Cart to File
        CROW_ROUTE(app, "/login")([](const crow::request& req) {
            auto username = req.url_params.get("username");
            auto password = req.url_params.get("password");

            if (username && password && std::string(username) == "admin" && std::string(password) == "password123") {
                //success: write cart to file with timestamp and index
                std::ofstream cartFile("cart.txt", std::ios::app);
                if (cartFile.is_open()) {
                    //get current timestamp
                    auto now = std::chrono::system_clock::now();
                    auto in_time_t = std::chrono::system_clock::to_time_t(now);
                    std::stringstream ss;
                    ss << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d %X");
                    std::string timestamp = ss.str();

                    //count existing lines to determine start index
                    int startIndex = 1;
                    std::ifstream countFile("cart.txt");
                    std::string dummy;
                    while (std::getline(countFile, dummy)) {
                        if (!dummy.empty()) startIndex++;
                    }
                    countFile.close();

                    for (const auto& item : sessionCart) {
                        cartFile << "[" << startIndex++ << "] " << timestamp << " - Product: " << item.name << ", Quantity: " << item.quantity << std::endl;
                    }
                    cartFile.close();
                    sessionCart.clear(); //clear memory after committing to file
                }
                return crow::response(202); //accepted
            } else {
                return crow::response(401); //unauthorized
            }
        });

        // REQ6f - Return shopping cart as plain text
        CROW_ROUTE(app, "/confirm")([]() {
            std::ifstream cartFile("cart.txt");
            std::string content((std::istreambuf_iterator<char>(cartFile)), std::istreambuf_iterator<char>());
            crow::response res(200, content);
            res.set_header("Content-Type", "text/plain");
            return res;
        });

        app.port(27000).multithreaded().run();
    } catch(const std::exception& e) {
        std::cerr << "Exception caught in main: " << e.what() << "\n";
        return 1;
    } catch(...) {
        std::cerr << "Unknown exception caught in main\n";
        return 1;
    }
    return 0;
}

