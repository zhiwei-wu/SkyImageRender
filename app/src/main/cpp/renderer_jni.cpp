
#include <jni.h>
#include <string>

#include "utils/logger.h"
#include "renderer/renderer.h"

#define TAG "XPlayer_Jni"
extern "C" JNIEXPORT jint JNICALL
JNI_OnLoad(JavaVM *vm, void *reserved) {
    JNIEnv *env;
    if (vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) != JNI_OK) {
        ALOG_E(TAG, "jni version error");
        return -1;
    }

    My_Renderer::RenderContext::registerNativeMethods(env);

    ALOG_I(TAG, "JNI_Onload done");

    return JNI_VERSION_1_6;
}