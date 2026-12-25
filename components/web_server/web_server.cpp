#include "web_server.h"
#include "device_manager.h"
#include "command_manager.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "esp_http_server.h"
#include "esp_log.h"
#include "cJSON.h"

extern const uint8_t index_html_start[] asm("_binary_index_html_start");
extern const uint8_t index_html_end[] asm("_binary_index_html_end");

extern const uint8_t style_css_start[] asm("_binary_style_css_start");
extern const uint8_t style_css_end[] asm("_binary_style_css_end");

extern const uint8_t app_js_start[] asm("_binary_app_js_start");
extern const uint8_t app_js_end[] asm("_binary_app_js_end");

namespace
{
    constexpr char TAG[] = "web_server";
    constexpr size_t MAX_COMMAND_REQUEST_SIZE = 128;

    httpd_handle_t server = nullptr;

    esp_err_t send_embedded_file(
        httpd_req_t* req,
        const char* content_type,
        const uint8_t* start,
        const uint8_t* end
    )
    {
        esp_err_t err = httpd_resp_set_type(req, content_type);
        if (err != ESP_OK)
        {
            return err;
        }

        const size_t length = static_cast<size_t>(end - start);
        return httpd_resp_send(
            req,
            reinterpret_cast<const char*>(start),
            length
        );
    }

    esp_err_t send_json(
        httpd_req_t* req,
        const char* status,
        const char* body
    )
    {
        esp_err_t err = httpd_resp_set_status(req, status);
        if (err != ESP_OK)
        {
            return err;
        }

        err = httpd_resp_set_type(req, "application/json");
        if (err != ESP_OK)
        {
            return err;
        }

        return httpd_resp_sendstr(req, body);
    }

    esp_err_t root_get_handler(httpd_req_t* req)
    {
        return send_embedded_file(
            req,
            "text/html; charset=utf-8",
            index_html_start,
            index_html_end
        );
    }

    esp_err_t style_get_handler(httpd_req_t* req)
    {
        return send_embedded_file(
            req,
            "text/css; charset=utf-8",
            style_css_start,
            style_css_end
        );
    }

    esp_err_t app_js_get_handler(httpd_req_t* req)
    {
        return send_embedded_file(
            req,
            "application/javascript; charset=utf-8",
            app_js_start,
            app_js_end
        );
    }

    esp_err_t devices_handler(httpd_req_t* request)
    {
        cJSON* devices_json = device_manager_get_devices_json();

        if (devices_json == nullptr)
        {
            httpd_resp_send_err(
                request,
                HTTPD_500_INTERNAL_SERVER_ERROR,
                "Failed to serialize devices"
            );
            return ESP_FAIL;
        }

        char* response = cJSON_PrintUnformatted(devices_json);
        cJSON_Delete(devices_json);

        if (response == nullptr)
        {
            httpd_resp_send_err(
                request,
                HTTPD_500_INTERNAL_SERVER_ERROR,
                "Failed to create JSON response"
            );
            return ESP_FAIL;
        }

        httpd_resp_set_type(request, "application/json");
        esp_err_t result = httpd_resp_sendstr(request, response);
        cJSON_free(response);

        return result;
    }

    const char* command_result_status_name(CommandResultStatus status)
    {
        switch (status)
        {
            case CommandResultStatus::Dispatched: return "dispatched";
            case CommandResultStatus::Transmitted: return "transmitted";
        }

        return "unknown";
    }

    esp_err_t command_handler(httpd_req_t* request)
    {
        if (request->content_len == 0)
        {
            return send_json(
                request,
                "400 Bad Request",
                "{\"error\":\"Request body is required\"}"
            );
        }

        if (request->content_len > MAX_COMMAND_REQUEST_SIZE)
        {
            return send_json(
                request,
                "413 Payload Too Large",
                "{\"error\":\"Request body is too large\"}"
            );
        }

        char body[MAX_COMMAND_REQUEST_SIZE + 1] = {};
        size_t received = 0;

        while (received < request->content_len)
        {
            const int result = httpd_req_recv(
                request,
                body + received,
                request->content_len - received
            );

            if (result <= 0)
            {
                return send_json(
                    request,
                    "400 Bad Request",
                    "{\"error\":\"Could not read request body\"}"
                );
            }

            received += static_cast<size_t>(result);
        }

        cJSON* json = cJSON_ParseWithLength(body, received);
        if (json == nullptr || !cJSON_IsObject(json))
        {
            cJSON_Delete(json);
            return send_json(
                request,
                "400 Bad Request",
                "{\"error\":\"Body must be a JSON object\"}"
            );
        }

        const cJSON* device_id_json =
            cJSON_GetObjectItemCaseSensitive(json, "deviceId");
        const cJSON* command_json =
            cJSON_GetObjectItemCaseSensitive(json, "command");

        if (!cJSON_IsNumber(device_id_json) ||
            !cJSON_IsString(command_json) ||
            device_id_json->valuedouble !=
                static_cast<double>(device_id_json->valueint))
        {
            cJSON_Delete(json);
            return send_json(
                request,
                "400 Bad Request",
                "{\"error\":\"Expected numeric deviceId and string command\"}"
            );
        }

        const int device_id_value = device_id_json->valueint;
        const char* command_name = command_json->valuestring;

        DeviceCommand command;
        const esp_err_t parse_result =
            command_manager_parse(command_name, &command);

        if (parse_result != ESP_OK)
        {
            cJSON_Delete(json);
            return send_json(
                request,
                "400 Bad Request",
                "{\"error\":\"Unknown command\"}"
            );
        }

        if (device_id_value < 0 ||
            device_id_value > static_cast<int>(DeviceId::SetTopBox) ||
            device_manager_get_device(static_cast<DeviceId>(device_id_value)) == nullptr)
        {
            cJSON_Delete(json);
            return send_json(
                request,
                "404 Not Found",
                "{\"error\":\"Device not found\"}"
            );
        }

        CommandRequest command_request = {
            .source = CommandSource::WebServer,
            .device = static_cast<DeviceId>(device_id_value),
            .command = command
        };

        CommandResultStatus result_status = CommandResultStatus::Dispatched;
        const esp_err_t execute_result =
            command_manager_execute(command_request, &result_status);

        cJSON_Delete(json);

        if (execute_result == ESP_ERR_NOT_FOUND)
        {
            return send_json(
                request,
                "404 Not Found",
                "{\"error\":\"Device not found\"}"
            );
        }

        if (execute_result == ESP_ERR_NOT_SUPPORTED)
        {
            return send_json(
                request,
                "422 Unprocessable Entity",
                "{\"error\":\"Command is not supported by this device\"}"
            );
        }

        if (execute_result == ESP_ERR_INVALID_STATE)
        {
            return send_json(
                request,
                "501 Not Implemented",
                "{\"error\":\"Command is supported but not implemented for this device\"}"
            );
        }

        if (execute_result != ESP_OK)
        {
            return send_json(
                request,
                "500 Internal Server Error",
                "{\"error\":\"Command execution failed\"}"
            );
        }

        char response_body[96];
        std::snprintf(
            response_body,
            sizeof(response_body),
            "{\"accepted\":true,\"status\":\"%s\"}",
            command_result_status_name(result_status)
        );

        return send_json(request, "202 Accepted", response_body);
    }

    esp_err_t register_routes(httpd_handle_t handle)
    {
        httpd_uri_t routes[] = {
            {
                .uri = "/",
                .method = HTTP_GET,
                .handler = root_get_handler,
                .user_ctx = nullptr
            },
            {
                .uri = "/style.css",
                .method = HTTP_GET,
                .handler = style_get_handler,
                .user_ctx = nullptr
            },
            {
                .uri = "/app.js",
                .method = HTTP_GET,
                .handler = app_js_get_handler,
                .user_ctx = nullptr
            },
            {
                .uri = "/api/devices",
                .method = HTTP_GET,
                .handler = devices_handler,
                .user_ctx = nullptr
            },
            {
                .uri = "/api/commands",
                .method = HTTP_POST,
                .handler = command_handler,
                .user_ctx = nullptr
            }
        };

        for (const httpd_uri_t& route : routes)
        {
            esp_err_t err = httpd_register_uri_handler(handle, &route);
            if (err != ESP_OK)
            {
                ESP_LOGE(
                    TAG,
                    "Failed to register route %s: %s",
                    route.uri,
                    esp_err_to_name(err)
                );
                return err;
            }
        }

        return ESP_OK;
    }
}

esp_err_t web_server_start()
{
    if (server != nullptr)
    {
        ESP_LOGW(TAG, "Web server is already running");
        return ESP_OK;
    }

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();

    esp_err_t err = httpd_start(&server, &config);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to start web server: %s", esp_err_to_name(err));
        return err;
    }

    err = register_routes(server);
    if (err != ESP_OK)
    {
        httpd_stop(server);
        server = nullptr;
        return err;
    }

    ESP_LOGI(TAG, "Web server started");
    return ESP_OK;
}

esp_err_t web_server_stop()
{
    if (server == nullptr)
    {
        return ESP_OK;
    }

    esp_err_t err = httpd_stop(server);
    if (err == ESP_OK)
    {
        server = nullptr;
    }

    return err;
}
