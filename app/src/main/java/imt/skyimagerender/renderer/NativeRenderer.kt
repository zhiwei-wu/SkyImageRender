package imt.skyimagerender.renderer

import android.view.Surface

class NativeRenderer {
    external fun init(nativeRender: NativeRenderer, surface: Surface, pixels: ByteArray,
                      width: Int, height: Int, screenWidth: Int, screenHeight: Int)
    external fun updatePicture(nativeRender: NativeRenderer, pixels: ByteArray,
                      width: Int, height: Int, screenWidth: Int, screenHeight: Int)
    external fun release(nativeRender: NativeRenderer)

    var _nativeContext:Long = 0
}