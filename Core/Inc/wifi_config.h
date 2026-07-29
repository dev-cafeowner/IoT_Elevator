#ifndef WIFI_CONFIG_H
#define WIFI_CONFIG_H

/*
 * Public-safe defaults.
 *
 * For a real board, copy wifi_config_private.example.h to
 * wifi_config_private.h and set the local values there. The private header is
 * ignored by Git and overrides these defaults when it is present.
 */
#if defined(__has_include)
#if __has_include("wifi_config_private.h")
#include "wifi_config_private.h"
#endif
#endif

#ifndef WIFI_SSID
#define WIFI_SSID "YOUR_WIFI_SSID"
#endif

#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#endif

#endif /* WIFI_CONFIG_H */
