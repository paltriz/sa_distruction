LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_MODULE := SADestructionAndroid
LOCAL_SRC_FILES := src/main.cpp src/android_geometry.cpp src/portable_core.c
LOCAL_C_INCLUDES := $(LOCAL_PATH)/include
LOCAL_CPPFLAGS := -std=c++17 -Wall -Wextra -Wno-unused-parameter -Wno-unused-function
LOCAL_CFLAGS := -O2 -Wall -Wextra -Wno-unused-function -mfloat-abi=softfp
LOCAL_LDLIBS := -llog -lm

include $(BUILD_SHARED_LIBRARY)
