idf_component_register(
    SRCS "command_manager.cpp"
    INCLUDE_DIRS "include"
    REQUIRES device_manager command_dispatch
)
