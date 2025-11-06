//
// Created by 吴志伟 on 2025/3/6.
//

#ifndef MY_PLAYER_LOGGER_H
#define MY_PLAYER_LOGGER_H

#include <android/log.h>

#define ALOG_I(TAG, ...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define ALOG_D(TAG, ...) __android_log_print(ANDROID_LOG_DEBUG, TAG, __VA_ARGS__)
#define ALOG_W(TAG, ...) __android_log_print(ANDROID_LOG_WARN, TAG, __VA_ARGS__)
#define ALOG_E(TAG, ...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)

#define VLOG_I(TAG, ...) __android_log_vprint(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define VLOG_D(TAG, ...) __android_log_vprint(ANDROID_LOG_DEBUG, TAG, __VA_ARGS__)
#define VLOG_W(TAG, ...) __android_log_vprint(ANDROID_LOG_WARN, TAG, __VA_ARGS__)
#define VLOG_E(TAG, ...) __android_log_vprint(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)

#endif //MY_PLAYER_LOGGER_H
