idf_component_register(
    SRCS "button_led_main.c"
         "../../../c-basics/button_led_state_machine/button.c"
    INCLUDE_DIRS "."
                 "../../../c-basics/button_led_state_machine"
    REQUIRES driver esp_timer
)
