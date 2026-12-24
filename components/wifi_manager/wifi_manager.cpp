#include "wifi_manager.h"

#include <string.h>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

#include "wifi_credentials.h"

ESP_EVENT_DEFINE_BASE(REMOTE_WIFI_EVENTS);

namespace
{
    constexpr char TAG[] = "wifi_manager";

    struct WifiState
    {
        bool connected = false;
        bool has_ip = false;
        int reconnection_attempts = 0;
        esp_ip4_addr_t ip_address = {};
    };

    WifiState wifi_state;

    void wifi_event_handler(
        void* arg,
        esp_event_base_t event_base,
        int32_t event_id,
        void* event_data
    )
    {
        WifiState* state = static_cast<WifiState*>(arg);

        switch (event_id)
        {
            case WIFI_EVENT_STA_CONNECTED:
                state->connected = true;
                ESP_LOGI(TAG, "Connected to Wi-Fi");
                break;

            case WIFI_EVENT_STA_DISCONNECTED:
            {
                state->connected = false;
                state->has_ip = false;
                state->ip_address = {};
                state->reconnection_attempts++;

                const wifi_event_sta_disconnected_t* disconnect_event =
                static_cast<const wifi_event_sta_disconnected_t*>(event_data);

                ESP_LOGW(
                    TAG,
                    "Disconnected. Reason code: %d",
                    disconnect_event->reason
                );

                esp_err_t err = esp_wifi_connect();

                if (err != ESP_OK)
                {
                    ESP_LOGE(TAG, "Failed to reconnect: %s", esp_err_to_name(err));
                }
                break;
            }
            default:
                break;
        }
    }

    void ip_event_handler(
        void* arg,
        esp_event_base_t event_base,
        int32_t event_id,
        void* event_data
    )
    {
        WifiState* state = static_cast<WifiState*>(arg);

        if (event_id == IP_EVENT_STA_GOT_IP)
        {
            const ip_event_got_ip_t* ip_event =
                static_cast<const ip_event_got_ip_t*>(event_data);

            state->has_ip = true;
            state->ip_address = ip_event->ip_info.ip;

            ESP_ERROR_CHECK(
                esp_event_post(
                    REMOTE_WIFI_EVENTS,
                    REMOTE_WIFI_READY,
                    nullptr,
                    0,
                    portMAX_DELAY
                )
            );

            ESP_LOGI(
                TAG,
                "Got IP: " IPSTR,
                IP2STR(&state->ip_address)
            );
        }
    }
}

esp_err_t wifi_manager_init()
{
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    if (esp_netif_create_default_wifi_sta() == nullptr)
    {
        return ESP_FAIL;
    }

    wifi_init_config_t wifi_init_config = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&wifi_init_config));

    ESP_ERROR_CHECK(
        esp_event_handler_register(
            WIFI_EVENT,
            ESP_EVENT_ANY_ID,
            wifi_event_handler,
            &wifi_state
        )
    );

    ESP_ERROR_CHECK(
        esp_event_handler_register(
            IP_EVENT,
            IP_EVENT_STA_GOT_IP,
            ip_event_handler,
            &wifi_state
        )
    );

    return ESP_OK;
}

esp_err_t wifi_manager_connect()
{
    wifi_config_t wifi_config = {};

    strlcpy(
        reinterpret_cast<char*>(wifi_config.sta.ssid),
        WIFI_SSID,
        sizeof(wifi_config.sta.ssid)
    );

    strlcpy(
        reinterpret_cast<char*>(wifi_config.sta.password),
        WIFI_PASSWORD,
        sizeof(wifi_config.sta.password)
    );

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    ESP_ERROR_CHECK(
        esp_wifi_set_config(WIFI_IF_STA, &wifi_config)
    );

    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_connect());

    return ESP_OK;
}

bool wifi_manager_is_connected()
{
    return wifi_state.connected;
}

bool wifi_manager_has_ip()
{
    return wifi_state.has_ip;
}

esp_ip4_addr_t wifi_manager_get_ip()
{
    return wifi_state.ip_address;
}