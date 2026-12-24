#pragma once

#include <stdbool.h>
#include "esp_err.h"
#include "esp_event.h"
#include "esp_netif_ip_addr.h"

esp_err_t wifi_manager_init();
esp_err_t wifi_manager_connect();

bool wifi_manager_is_connected();
bool wifi_manager_has_ip();
esp_ip4_addr_t wifi_manager_get_ip();

ESP_EVENT_DECLARE_BASE(REMOTE_WIFI_EVENTS);

enum RemoteWifiEvent
{
    REMOTE_WIFI_READY
};