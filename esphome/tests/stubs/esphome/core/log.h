// Host-test stub for esphome/core/log.h – logs only with VITO_TEST_VERBOSE
#pragma once

#include <cstdio>

#ifdef VITO_TEST_VERBOSE
#define ESP_LOGD(tag, ...) (printf("    [D][%s] ", tag), printf(__VA_ARGS__), printf("\n"))
#define ESP_LOGW(tag, ...) (printf("    [W][%s] ", tag), printf(__VA_ARGS__), printf("\n"))
#else
#define ESP_LOGD(tag, ...) ((void) 0)
#define ESP_LOGW(tag, ...) ((void) 0)
#endif
#define ESP_LOGI ESP_LOGD
#define ESP_LOGE ESP_LOGW
