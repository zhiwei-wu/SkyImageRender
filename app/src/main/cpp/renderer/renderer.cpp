//
// Created by 吴志伟 on 2025/3/10.
//
#include <jni.h>
#include <string.h>
#include <math.h>
#include "renderer.h"
#include "../utils/logger.h"

#define TAG "RenderContext"
#define CLAZZ_RENDERER "imt/skyimagerender/renderer/NativeRenderer"

// 顶点着色器
const char* VERTEX_SHADER_SOURCE =
        "attribute vec4 aPosition;\n"
        "attribute vec2 aTexCoord;\n"
        "varying vec2 vTexCoord;\n"
        "uniform mat4 uTextureMatrix;\n"
        "uniform mat4 uPositionMatrix;\n"
        "void main() {\n"
        "   gl_Position = uPositionMatrix * aPosition;\n"
        "   vTexCoord = (uTextureMatrix * vec4(aTexCoord, 0.0, 1.0)).xy;\n"
        "}\n";

// 片段着色器
const char* FRAGMENT_SHADER_SOURCE =
        "precision mediump float;\n"
        "varying vec2 vTexCoord;\n"
        "uniform sampler2D uTexture;\n"
        "void main() {\n"
        "   gl_FragColor = texture2D(uTexture, vTexCoord);\n"
        "}\n";

namespace My_Renderer{

    int RenderContext::registerNativeMethods(JNIEnv* env) {
       jclass clazz = env->FindClass(CLAZZ_RENDERER);
       if (nullptr == clazz) {
           ALOG_E(TAG, "find CLAZZ_RENDERER fail");
           return JNI_ERR;
       }
        ALOG_I(TAG, "find CLAZZ_RENDERER ok");
        if (env->RegisterNatives(clazz, RENDERER_JNI_METHODS, sizeof(RENDERER_JNI_METHODS) / sizeof(RENDERER_JNI_METHODS[0])) < 0) {
            ALOG_E(TAG, "register methods fail!");
            return JNI_ERR;
        }
        ALOG_I(TAG, "RenderContext::registerNativeMethods() success");
        return JNI_OK;
    }

    void RenderContext::init(JNIEnv *env, jobject thiz, jobject native_render, jobject surface,
                             jbyteArray pixelData,
                             jint width, jint height, jint screenWidth, jint screenHeight) {
        ALOG_I(TAG, "%s call", __func__ );

        auto* ctx = new RenderContext();
        ctx->window_ = ANativeWindow_fromSurface(env, surface);
        ANativeWindow_setBuffersGeometry(ctx->window_, width, height, AHARDWAREBUFFER_FORMAT_R8G8B8A8_UNORM);

        // 初始化EGL
        ctx->initEGL();
        // 创建 GL 程序
        ctx->program_ = RenderContext::createProgram();
        glUseProgram(ctx->program_);

        // 加载纹理
        jbyte* pixels = env->GetByteArrayElements(pixelData, nullptr);
        ctx->texture_ = RenderContext::createTexture(reinterpret_cast<uint8_t*>(pixels), width, height);
        env->ReleaseByteArrayElements(pixelData, pixels, 0);

        // 执行渲染
        ctx->renderFrame(static_cast<float>(width), static_cast<float>(height), static_cast<float>(screenWidth), static_cast<float>(screenHeight));

        // 保存上下文指针
        jclass clazz = env->GetObjectClass(native_render);
        if (nullptr == clazz) {
            ALOG_E(TAG, "[%s:%d] %s get native_render clazz fail!", __FILE__, __LINE__, __func__);
            return;
        }
        jfieldID jfieldId = env->GetFieldID(clazz, "_nativeContext", "J");
        env->SetLongField(native_render, jfieldId, reinterpret_cast<jlong>(ctx));
    }

    static RenderContext* getRenderContext(JNIEnv *env, jobject native_render) {
        jclass clazz = env->GetObjectClass(native_render);
        jfieldID jfieldId = env->GetFieldID(clazz, "_nativeContext", "J");
        auto* ctx = reinterpret_cast<RenderContext*>(env->GetLongField(native_render, jfieldId));
        if (nullptr == ctx) {
            ALOG_E(TAG, "%s() fail!!!");
            return nullptr;
        }
        return ctx;
    }

    void RenderContext::updatePicture(JNIEnv *env, jobject thiz, jobject native_render,
                                      jbyteArray pixelData, jint width, jint height,
                                      jint screenWidth, jint screenHeight) {
        ALOG_I(TAG, "%s()", __func__);
        RenderContext* ctx = getRenderContext(env, native_render);

        glBindTexture(GL_TEXTURE_2D, ctx->texture_);
        jbyte * pixels = env->GetByteArrayElements(pixelData, nullptr);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height,
                     0, GL_RGBA, GL_UNSIGNED_BYTE, reinterpret_cast<uint8_t*>(pixels));
        env->ReleaseByteArrayElements(pixelData, pixels, 0);

        ctx->renderFrame(static_cast<float>(width), static_cast<float>(height), static_cast<float>(screenWidth), static_cast<float>(screenHeight));

        ALOG_I(TAG, "%s() end", __func__);
    }

    void RenderContext::release(JNIEnv *env, jobject thiz, jobject native_render) {
        ALOG_I(TAG, "%s call", __func__ );

        auto* ctx = getRenderContext(env, native_render);
        if (nullptr == ctx) {
            ALOG_E(TAG, "%s() get RenderContext nullptr");
            return;
        }

        glDeleteTextures(1, &ctx->texture_);
        glDeleteProgram(ctx->program_);

        eglDestroySurface(ctx->display_, ctx->surface_);
        eglDestroyContext(ctx->display_, ctx->context_);
        eglTerminate(ctx->display_);

        ANativeWindow_release(ctx->window_);
        delete ctx;
    }

    RenderContext::RenderContext() {
        ALOG_I(TAG, "%s call", __func__);
    }

    void RenderContext::initEGL() {
        // 初始化 EGL
        display_ = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        eglInitialize(display_, nullptr, nullptr);

        // 配置属性
        const EGLint configAttribs[] = {
                EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
                EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
                EGL_BLUE_SIZE, 8,
                EGL_GREEN_SIZE, 8,
                EGL_RED_SIZE, 8,
                EGL_DEPTH_SIZE, 0,
                EGL_NONE
        };
        EGLConfig config;
        EGLint numConfigs;
        eglChooseConfig(display_, configAttribs, &config, 1, &numConfigs);

        // 创建 Surface
        surface_ = eglCreateWindowSurface(display_, config, window_, nullptr);
        // 创建 上下文
        const EGLint contextAttribs[] = {
                EGL_CONTEXT_CLIENT_VERSION, 2,
                EGL_NONE
        };
        context_ = eglCreateContext(display_, config, EGL_NO_CONTEXT, contextAttribs);
        // 绑定上下文
        eglMakeCurrent(display_, surface_, surface_, context_);
    }

    void RenderContext::renderFrame(float bitmapWidth, float bitmapHeight, float screenWidth,
                                    float screenHeight) {
        ALOG_I(TAG, "%s()", __func__);
        // 顶点数据（位置 + 纹理坐标）
        const GLfloat vertices[] = {
            // 位置          // 纹理坐标
            -1.0f,  1.0f,   0.0f, 1.0f,
            -1.0f, -1.0f,   0.0f, 0.0f,
            1.0f, -1.0f,   1.0f, 0.0f,
            1.0f,  1.0f,   1.0f, 1.0f
        };

        const GLushort indices[] = {0, 1, 2, 0, 2, 3};

        GLuint vbo, ibo;
        glGenBuffers(1, &vbo);
        glGenBuffers(1, &ibo);

        // 设置顶点数据
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        // 设置索引数据
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

        // 设置顶点属性
        GLint posLoc = glGetAttribLocation(program_, "aPosition");
        GLint texLoc = glGetAttribLocation(program_, "aTexCoord");

        glEnableVertexAttribArray(posLoc);
        glVertexAttribPointer(posLoc, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GL_FLOAT), (void*)0);

        glEnableVertexAttribArray(texLoc);
        glVertexAttribPointer(texLoc, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GL_FLOAT), (void*)(2 * sizeof(GL_FLOAT)));

        GLint positionMatrix = glGetUniformLocation(program_, "uPositionMatrix");
        if (-1 == positionMatrix) {
            ALOG_E(TAG, "%s() get uPositionMatrix fail!!!", __func__);
            return;
        }
        // 顶点正交投影变换
        float bitmapAspectRatio = static_cast<float>(bitmapWidth / bitmapHeight);
        float screenAspectRatio = static_cast<float>(screenWidth / screenHeight);
        float scaleRatio = bitmapAspectRatio > screenAspectRatio
                ? static_cast<float>(screenWidth / bitmapWidth) : static_cast<float>(screenHeight / bitmapHeight);
        ALOG_I(TAG, "%f - %f, %f - %f", bitmapWidth, bitmapHeight, screenWidth, screenHeight);
        float scaleWidth = bitmapWidth * scaleRatio;
        float scaleHeight = bitmapHeight * scaleRatio;
        float sx = scaleWidth / static_cast<float>(screenWidth);
        float sy = scaleHeight / static_cast<float>(screenHeight) * 1.05f;
        ALOG_I(TAG, "sx=%f sy=%f", sx, sy);
        float pMatrix[16] = {
                // 第一列
                sx, 0, 0,0,
                // 第二列
                0, sy, 0, 0,
                // 第三列
                0,0, 1, 0,
                // 第四列
                0, 0, 0, 1
        };

        glUniformMatrix4fv(positionMatrix, 1, GL_FALSE, pMatrix);

        // 翻转
        GLint textureMatrix = glGetUniformLocation(program_, "uTextureMatrix");
        if (-1 == textureMatrix) {
            ALOG_E(TAG, "%s() get textureMatrix fail!!!", __func__);
            return;
        }
        // 创建4x4垂直翻转矩阵（列主序存储）
        float flipYMatrix[16] = {
                // 第一列
                1.0f, 0.0f, 0.0f, 0.0f,
                // 第二列
                0.0f, -1.0f, 0.0f, 0.0f,
                // 第三列
                0.0f, 0.0f, 1.0f, 0.0f,
                // 第四列
                0.0f, 1.0f, 0.0f, 1.0f
        };
        glUniformMatrix4fv(textureMatrix, 1, GL_FALSE, flipYMatrix);

        // 绘制
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture_);
        glUniform1i(glGetUniformLocation(program_, "uTexture"), 0);

        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr);

        eglSwapBuffers(display_, surface_);

        // 清理资源
        glDeleteBuffers(1, &vbo);
        glDeleteBuffers(1, &ibo);

        ALOG_I(TAG, "%s() end", __func__);
    }

    GLuint RenderContext::createProgram() {
        GLuint vertexShader = compileShader(GL_VERTEX_SHADER, VERTEX_SHADER_SOURCE);
        GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, FRAGMENT_SHADER_SOURCE);

        GLuint program = glCreateProgram();
        glAttachShader(program, vertexShader);
        glAttachShader(program, fragmentShader);
        glLinkProgram(program);

        // 检查链接错误
        GLint success;
        glGetProgramiv(program, GL_LINK_STATUS, &success);
        if (!success) {
            GLchar  infoLog[512];
            glGetProgramInfoLog(program, 512, nullptr, infoLog);
            ALOG_E(TAG, "[%s:%d] %s fail info:%s", __FILE__, __LINE__, __func__ , infoLog);
        }

        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);

        return program;
    }

    GLuint RenderContext::createTexture(const uint8_t *data, int width, int height) {
        GLuint texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        /**
         * target: 通常为 GL_TEXTURE_2D，表示二维纹理。
         * level: 多级渐远纹理的层级（通常为 0）。
         * internalformat: 纹理的内部格式（如 GL_RGBA）。
         * width/height: 纹理的宽度和高度。
         * border: 边框大小（必须为 0）。
         * format: 像素数据的格式（如 GL_RGBA）。
         * type: 像素数据的类型（如 GL_UNSIGNED_BYTE）。
         * pixels: 指向像素数据的指针。
         */
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height,
                     0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        return texture;
    }

    GLuint RenderContext::compileShader(GLenum type, const char *source) {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);

        // 检查编译错误
        GLint success;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (GL_FALSE == success) {
            GLchar infoLog[1024];
            memset(infoLog, 0, sizeof(infoLog));
            glGetShaderInfoLog(shader, 1024, nullptr, infoLog);
            ALOG_E(TAG, "[%s:%d] %s fail info:%s", __FILE__, __LINE__, __func__, infoLog);
            return shader;
        }
        ALOG_I(TAG, "[%s:%d] %s success", __FILE__, __LINE__, __func__);
        return shader;
    }
}