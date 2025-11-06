package imt.skyimagerender

import android.annotation.SuppressLint
import android.content.Context
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.os.Bundle
import android.util.Log
import android.view.SurfaceHolder
import android.view.SurfaceView
import android.widget.Button
import androidx.activity.enableEdgeToEdge
import androidx.appcompat.app.AppCompatActivity
import androidx.core.view.ViewCompat
import androidx.core.view.WindowInsetsCompat
import imt.skyimagerender.renderer.NativeRenderer
import java.nio.ByteBuffer

class MainActivity : AppCompatActivity() {
    companion object {
        private const val TAG = "MainActivity"
        private const val TOTAL_PICTURES = 2 // 总图片数量，用于边界保护

        init {
            System.loadLibrary("imgrenderer")
            Log.i("imgrenderer", "load lib success")
        }
    }

    private inner class SurfaceCallback : SurfaceHolder.Callback {
        override fun surfaceCreated(holder: SurfaceHolder) {
            Log.i(TAG, "surfaceCreated()");
            initializeRenderer(holder)
        }

        override fun surfaceChanged(hoder: SurfaceHolder, format: Int, width: Int, height: Int) {
            Log.i(TAG, "surfaceChanged(), format=$format, width=$width, height=$height");
            // 当Surface尺寸改变时，重新初始化渲染器
            if (_isActivityVisible && _nativeRenderer._nativeContext == 0L) {
                initializeRenderer(hoder)
            }
        }

        override fun surfaceDestroyed(holder: SurfaceHolder) {
            Log.i(TAG, "surfaceDestroyed()")
            releaseRenderer()
        }
    }

    private lateinit var _nativeRenderer : NativeRenderer
    private var _surfaceHolder: SurfaceHolder? = null
    private var _isActivityVisible = false
    private var _currentPictureIndex: Int = 0 // 当前显示的图片索引

    @SuppressLint("MissingInflatedId")
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        setContentView(R.layout.activity_renderer)
        ViewCompat.setOnApplyWindowInsetsListener(findViewById(R.id.main)) { v, insets ->
            val systemBars = insets.getInsets(WindowInsetsCompat.Type.systemBars())
            v.setPadding(systemBars.left, systemBars.top, systemBars.right, systemBars.bottom)
            insets
        }
        Log.i(TAG, "onCreate()");

        val btn = findViewById<Button>(R.id.renderer_change_btn)
        btn.setOnClickListener {
            // 切换到下一张图片，带边界保护
            _currentPictureIndex = getNextPictureIndex(_currentPictureIndex)
            Log.i(TAG, "Switching to picture index: $_currentPictureIndex")

            val bitmap = getBitmap(_currentPictureIndex)
            val byteBuffer = ByteBuffer.allocate(bitmap.byteCount).apply {
                bitmap.copyPixelsToBuffer(this)
                position(0)
            }
            if (_nativeRenderer._nativeContext != 0L) {
                val screenSize = getScreenSize(this@MainActivity)
                _nativeRenderer.updatePicture(
                    _nativeRenderer, byteBuffer.array(),
                    bitmap.width, bitmap.height, screenSize.first, screenSize.second
                )
            }
        }

        val surfaceView = findViewById<SurfaceView>(R.id.renderer_surface)
        surfaceView.holder.addCallback(SurfaceCallback())
        _nativeRenderer = NativeRenderer()
    }

    override fun onResume() {
        super.onResume()
        Log.i(TAG, "onResume()")
        _isActivityVisible = true

        // 如果Surface已经创建但渲染器未初始化，则重新初始化
        _surfaceHolder?.let { holder ->
            if (_nativeRenderer._nativeContext == 0L) {
                Log.i(TAG, "Re-initializing renderer after resume with picture index: $_currentPictureIndex")
                initializeRenderer(holder)
            }
        }
    }

    override fun onPause() {
        super.onPause()
        Log.i(TAG, "onPause()")
        _isActivityVisible = false

        // 在暂停时释放OpenGL资源，避免上下文丢失
        releaseRenderer()
    }

    override fun onStop() {
        super.onStop()
        Log.i(TAG, "onStop()")
        // 确保资源被释放
        releaseRenderer()
    }

    override fun onDestroy() {
        super.onDestroy()
        Log.i(TAG, "onDestroy()")
        releaseRenderer()
    }

    private fun initializeRenderer(holder: SurfaceHolder) {
        if (_nativeRenderer._nativeContext == 0L) {
            Log.i(TAG, "Initializing renderer with picture index: $_currentPictureIndex")
            val bitmap = getBitmap(_currentPictureIndex)
            val byteBuffer = ByteBuffer.allocate(bitmap.byteCount).apply {
                bitmap.copyPixelsToBuffer(this)
                position(0)
            }

            val screenSize = getScreenSize(this@MainActivity)
            _nativeRenderer.init(
                _nativeRenderer,
                holder.surface,
                byteBuffer.array(),
                bitmap.width,
                bitmap.height,
                screenSize.first,
                screenSize.second
            )
            _surfaceHolder = holder
        }
    }

    private fun releaseRenderer() {
        if (_nativeRenderer._nativeContext != 0L) {
            Log.i(TAG, "Releasing renderer")
            _nativeRenderer.release(_nativeRenderer)
            _nativeRenderer._nativeContext = 0L
        }
        _surfaceHolder = null
    }

    /**
     * 获取下一张图片的索引，带边界保护
     */
    private fun getNextPictureIndex(currentIndex: Int): Int {
        return (currentIndex + 1) % TOTAL_PICTURES
    }

    /**
     * 验证图片索引是否有效，带边界保护
     */
    private fun validatePictureIndex(index: Int): Int {
        return when {
            index < 0 -> 0
            index >= TOTAL_PICTURES -> TOTAL_PICTURES - 1
            else -> index
        }
    }

    fun getScreenSize(context: Context): Pair<Int, Int> {
        val displayMetrics = context.resources.displayMetrics
        val screenWidth = displayMetrics.widthPixels
        val screenHeight = displayMetrics.heightPixels
        return Pair(screenWidth, screenHeight)
    }

    private fun getBitmap(index: Int) : Bitmap{
        // 确保索引在有效范围内
        val safeIndex = validatePictureIndex(index)
        val resId = if (safeIndex % 2 == 0)  R.drawable.picture_1 else R.drawable.picture_2

        val options = BitmapFactory.Options().apply {
            inPreferredConfig = Bitmap.Config.ARGB_8888
        }
        return BitmapFactory.decodeResource(resources, resId, options)
    }
}