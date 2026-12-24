idf_component_register(
    SRCS "ir_command_sink.cpp"
    INCLUDE_DIRS "include"
    REQUIRES command_dispatch ir_transmitter
)
