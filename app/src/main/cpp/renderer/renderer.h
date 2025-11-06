//
// Created by 吴志伟 on 2025/3/10.
//

#ifndef MY_PLAYER_PRACTICE_H
#define MY_PLAYER_PRACTICE_H

#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <jni.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>

namespace My_Renderer {

    class RenderContext {
    public:
        RenderContext();

        static int registerNativeMethods(JNIEnv *env);

        static void init(JNIEnv *env, jobject thiz, jobject native_render, jobject surface,
                         jbyteArray pixelData,
                         jint width, jint height, jint screenWidth, jint screenHeight);
        static void updatePicture(JNIEnv *env, jobject thiz, jobject native_render, jbyteArray pixelData,
                         jint width, jint height, jint screenWidth, jint screenHeight);

        static void release(JNIEnv *env, jobject thiz, jobject native_render);

        static GLuint createProgram();

        static GLuint createTexture(const uint8_t *data, int width, int height);

        static GLuint compileShader(GLenum type, const char *source);

        void initEGL();

        void renderFrame(float bitmapWidth, float bitmapHeight, float screenWidth,
                         float screenHeight);

    private:
        EGLDisplay display_;
        EGLSurface surface_;
        EGLContext context_;
        ANativeWindow *window_;
        GLuint program_;
        GLuint texture_;
    };

    const JNINativeMethod RENDERER_JNI_METHODS[] = {
            {"init",    "(Limt/skyimagerender/renderer/NativeRenderer;Landroid/view/Surface;[BIIII)V", (void *) My_Renderer::RenderContext::init},
            {"updatePicture", "(Limt/skyimagerender/renderer/NativeRenderer;[BIIII)V", (void*) My_Renderer::RenderContext::updatePicture},
            {"release", "(Limt/skyimagerender/renderer/NativeRenderer;)V",                           (void *) My_Renderer::RenderContext::release}
    };
}

#endif //MY_PLAYER_PRACTICE_H