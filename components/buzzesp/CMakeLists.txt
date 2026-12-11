idf_component_register(SRCS "buzzesp.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_driver_ledc esp_driver_gpio
                       PRIV_REQUIRES freertos)
