idf_component_register(
    SRCS "main.cpp"
    INCLUDE_DIRS "."
    REQUIRES wifi_manager web_server ir_receiver ir_transmitter ir_command_sink command_manager command_dispatch
)
