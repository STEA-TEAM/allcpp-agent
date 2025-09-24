#include <iostream>

#include <httplib.h>
#include <magic_enum.hpp>
#include <nlohmann/json.hpp>

using namespace std;

enum class HttpResult {
    Error,
    Failed,
    Success,
};

constexpr auto mainBaseURL = "https://www.allcpp.cn";
constexpr auto userBaseURL = "https://user.allcpp.cn";

const auto setFailedResponse = [](httplib::Response& res, const string& message) {
    res.set_content(
        nlohmann::json({
            {"result", magic_enum::enum_name(HttpResult::Failed)},
            {"message", message}
        }).dump(),
        "application/json"
    );
};

const auto setSuccessResponse = [](httplib::Response& res, const nlohmann::json& data) {
    res.set_content(
        nlohmann::json({
            {"result", magic_enum::enum_name(HttpResult::Success)},
            {"data", data}
        }).dump(),
        "application/json"
    );
};

int main() {
    const std::string hostname = "localhost";
    constexpr int port = 8080;
    httplib::Server server;
    server.Get("/api/v1/ping", [](const httplib::Request&, httplib::Response& res) {
        setSuccessResponse(res, "pong");
    }).Get("/api/v1/event/paging", [](const httplib::Request& req, httplib::Response& res) {
        if (req.has_param("index") && req.has_param("size")) {
            if (auto response = httplib::Client(mainBaseURL).Post(
                "/allcpp/event/eventsjin.do",
                nlohmann::json({
                    {"enabled", 0},
                    {"index", stoull(req.get_param_value("index"))},
                    {"size", stoull(req.get_param_value("size"))},
                    {"city", 0},
                    {"search", ""},
                    {"iswannago", 0},
                    {"evmtype", 0}
                }).dump(),
                "application/json"
            )) {
                if (response->status == httplib::StatusCode::OK_200) {
                    setSuccessResponse(res, nlohmann::json::parse(response->body));
                } else {
                    const auto err = response.error();
                    std::cout << "HTTP error: " << httplib::to_string(err) << std::endl;
                }
            } else {
                const auto err = response.error();
                std::cout << "HTTP error: " << httplib::to_string(err) << std::endl;
            }
        } else {
            res.status = 400;
            setFailedResponse(res, "Invalid parameters");
        }
    }).Get("/api/v1/ticket", [](const httplib::Request& req, httplib::Response& res) {
        if (req.has_param("eventMainId") && req.has_header("cookie")) {
            if (auto response = httplib::Client(mainBaseURL).Get(
                "/allcpp/ticket/getTicketTypeList.do",
                {{"eventMainId", req.get_param_value("eventMainId")}},
                {{"cookie", req.get_header_value("cookie")}},
                httplib::Progress{}
            )) {
                if (response->status == httplib::StatusCode::OK_200) {
                    setSuccessResponse(res, nlohmann::json::parse(response->body));
                } else {
                    const auto err = response.error();
                    std::cout << "HTTP error: " << httplib::to_string(err) << std::endl;
                }
            } else {
                const auto err = response.error();
                std::cout << "HTTP error: " << httplib::to_string(err) << std::endl;
            }
        }
    }).Post("/api/v1/user/login", [](const httplib::Request& req, httplib::Response& res) {
        if (const auto requestBody = nlohmann::json::parse(req.body);
            requestBody.contains("account") && requestBody.contains("password")) {
            if (auto response = httplib::Client(userBaseURL).Post(
                "/api/login/normal",
                format(
                    "account={}&password={}",
                    requestBody["account"].get<string>(),
                    requestBody["password"].get<string>()
                ),
                "application/x-www-form-urlencoded"
            )) {
                if (response->status == httplib::StatusCode::OK_200) {
                    const auto body = nlohmann::json::parse(response->body);
                    res.set_header("Set-Cookie", format("token={};", body["token"].get<string>()));
                    setSuccessResponse(res, body);
                } else {
                    const auto err = response.error();
                    std::cout << "HTTP error: " << httplib::to_string(err) << std::endl;
                }
            } else {
                const auto err = response.error();
                std::cout << "HTTP error: " << httplib::to_string(err) << std::endl;
            }
        } else {
            res.status = 400;
            setFailedResponse(res, "Invalid parameters");
        }
    }).set_exception_handler([](const auto&, auto& res, const exception_ptr& ep) {
        try {
            rethrow_exception(ep);
        } catch (const nlohmann::detail::parse_error&) {
            res.status = 400;
            setFailedResponse(res, "Invalid JSON Request");
        } catch (...) {
            setFailedResponse(res, "Unknown Exception");
        }
    });
    cout << "Server is running on " << hostname << ":" << port << endl;
    server.listen(hostname, port);
    return 0;
}
