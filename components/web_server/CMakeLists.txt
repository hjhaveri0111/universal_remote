idf_component_register(
    SRCS "web_server.cpp"
    INCLUDE_DIRS "include"
    REQUIRES
        esp_http_server
        device_manager
        command_manager
        command_dispatch
        cjson
    EMBED_FILES
        "www/index.html"
        "www/style.css"
        "www/app.js"
)
