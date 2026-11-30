idf_component_register(
    SRCS "rainmaker_extension.c" "rainmaker_control_policy.c" "rainmaker_onboarding.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_rainmaker espressif__network_provisioning
    PRIV_REQUIRES bt esp_event esp_timer esp_wifi
)
