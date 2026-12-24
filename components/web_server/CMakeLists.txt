idf_component_register(
    SRCS "web_server.cpp"
    INCLUDE_DIRS "include"
    REQUIRES
        esp_http_server
        device_manager
        command_manager
        cjson
    EMBED_FILES
        "www/index.html"
        "www/style.css"
        "www/app.js"
)