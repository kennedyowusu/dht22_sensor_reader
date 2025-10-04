idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES dht22 led_controller
)
