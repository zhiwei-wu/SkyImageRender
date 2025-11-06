# For more information about using CMake with Android Studio, read the
# documentation: https://d.android.com/studio/projects/add-native-code.html

cmake_minimum_required(VERSION 3.22.1)

project("imgrenderer")

# Creates your game shared library. The name must be the same as the
# one used for loading in your Kotlin/Java or AndroidManifest.txt files.
add_library(
        imgrenderer SHARED
        renderer_jni.cpp
        renderer/renderer.cpp
        )

# Searches for a package provided by the game activity dependency
#find_package()

# Configure libraries CMake uses to link your target library.
target_link_libraries(
        imgrenderer
        log
        android
        EGL
        GLESv2
        )