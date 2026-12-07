package com.ps4theme.studio

import android.app.Activity
import android.app.AlertDialog
import android.content.Intent
import android.content.DialogInterface
import android.content.res.ColorStateList
import android.view.ContextThemeWrapper
import android.graphics.BitmapFactory
import android.graphics.Color
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.RectF
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.media.MediaPlayer
import android.net.Uri
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.os.Environment
import android.provider.OpenableColumns
import android.provider.MediaStore
import android.os.Build
import android.provider.Settings
import android.text.InputType
import android.text.TextWatcher
import android.text.Editable
import android.view.Gravity
import android.view.View
import android.view.MotionEvent
import android.view.ScaleGestureDetector
import android.widget.Button
import android.widget.ArrayAdapter
import android.widget.CheckBox
import android.widget.Spinner
import android.widget.EditText
import android.widget.FrameLayout
import android.widget.HorizontalScrollView
import android.widget.ImageView
import android.widget.LinearLayout
import android.widget.PopupMenu
import android.widget.CheckedTextView
import android.widget.ScrollView
import android.widget.TextView
import android.widget.SeekBar
import org.json.JSONArray
import org.json.JSONObject
import java.io.File
import java.io.FileOutputStream
import java.io.FileInputStream
import java.io.RandomAccessFile
import java.util.zip.ZipInputStream
import java.time.Instant
import java.util.Locale
import java.security.MessageDigest
import com.ps4theme.studio.audio.Mp3ToKvagConverter
import com.ps4theme.studio.audio.Mp3ToVagpConverter
import com.ps4theme.studio.audio.NativeVagEngine

/**
 * PS4 Theme Studio Mobile 1.02 static theme editor.
 * Preserves the legacy XMB preview and migrates projects into Download/Theme Studio Files/theme files.
 * Imports prepared ATRAC9/VAG assets and restores the native KVAG-to-ATRAC9 converter.
 * The native audio converter handles KVAG/IMA SSI music sources. The package engine also exports a structurally/digest-verified debug fPKG candidate; this is not a Sony retail-signed package or an installation guarantee.
 */
class MainActivity : Activity() {
    companion object {
        private const val PICK_IMAGE = 4101
        private const val PICK_BACKGROUND = 4102
        private const val PICK_THEME_ASSET = 4103
        private const val PICK_AUDIO_AT9 = 4104
        private const val PICK_VAG_CURSOR = 4105
        private const val PICK_VAG_DECIDE = 4106
        private const val PICK_VAG_CANCEL = 4107
        private const val PICK_AUDIO_KVAG = 4108
        private const val PICK_THEME_ICON = 4109
        private const val PICK_DEMO_IMAGE = 4110
        private const val PICK_AUDIO_MP3 = 4111
        private const val PICK_NAVIGATION_MP3 = 4112
        private const val MAX_IMPORT_BYTES = 100L * 1024L * 1024L
        private const val MAX_BACKGROUND_BYTES = 30L * 1024L * 1024L
        private const val MAX_SOUND_BYTES = 100L * 1024L * 1024L
        private const val MAX_AUDIO_OUTPUT_BYTES = 64L * 1024L * 1024L
        private const val APP_VERSION = "1.02"
        private const val DEFAULT_PROVIDER = "PS4 Theme Studio"
        private val CONTENT_ASSET_KEYS = listOf(
            "content_browser", "content_disc", "content_discoverlay", "content_folder", "content_gallery",
            "content_library", "content_livefromps", "content_shareplay", "content_tvvideo", "content_usbmusic"
        )
        private val FUNCTION_ASSET_KEYS = listOf(
            "function_notification", "function_community", "function_friend", "function_event", "function_message",
            "function_party", "function_trophy", "function_setting", "function_power"
        )
        private const val PREFS = "appearance"
        private const val KEY_PALETTE = "palette"
        private const val KEY_CUSTOM_ACCENT = "custom_accent"
        private const val KEY_CUSTOM_BG = "custom_bg"
        private const val KEY_BACKGROUND_FILE = "background_file"
        private const val KEY_CARD_OPACITY = "card_opacity_percent"
        private const val KEY_APP_LANGUAGE = "app_language"
        private const val KEY_STORAGE_MIGRATED = "storage_layout_v1_migrated"
        private const val KEY_VAG_STORAGE_MIGRATED = "vag_storage_layout_v1_migrated"
    }

    private data class AppPalette(
        val key: String,
        val name: String,
        val background: Int,
        val card: Int,
        val stroke: Int,
        val accent: Int,
        val text: Int,
        val muted: Int
    )

    private val palettes = listOf(
        AppPalette("ocean", "Océano", 0xFF080916.toInt(), 0xFF151A30.toInt(), 0xFF303A5D.toInt(), 0xFF58D6FF.toInt(), 0xFFF3F6FF.toInt(), 0xFF9AA8C7.toInt()),
        AppPalette("violet", "Violeta", 0xFF10091B.toInt(), 0xFF21152F.toInt(), 0xFF48315F.toInt(), 0xFFC69BFF.toInt(), 0xFFFFF7FF.toInt(), 0xFFC0AECF.toInt()),
        AppPalette("emerald", "Esmeralda", 0xFF071610.toInt(), 0xFF10251C.toInt(), 0xFF28513B.toInt(), 0xFF65E6A2.toInt(), 0xFFF0FFF6.toInt(), 0xFFA2CDB4.toInt()),
        AppPalette("crimson", "Carmesí", 0xFF19090E.toInt(), 0xFF2A141C.toInt(), 0xFF5A2A3A.toInt(), 0xFFFF829F.toInt(), 0xFFFFF3F6.toInt(), 0xFFD4AAB7.toInt()),
        AppPalette("amber", "Ámbar", 0xFF171107.toInt(), 0xFF29200F.toInt(), 0xFF59451F.toInt(), 0xFFFFC857.toInt(), 0xFFFFF9EA.toInt(), 0xFFD0BC91.toInt())
    )

    private enum class ImageFitMode { CENTER_CROP, CONTAIN }
    private enum class AudioBrowserMode { MP3_KVAG, MP3_VAGP, AT9_IMPORT, KVAG_IMPORT, VAGP_IMPORT }

    /** PS4 theme.xml color fields use 8-digit ARGB values (#AARRGGBB). */
    private data class ThemeColorOption(
        val tag: String,
        val title: String,
        val description: String,
        val defaultValue: String
    )

    private val themePaletteNames = listOf(
        "Azul (predeterminado)", "Rosa", "Rojo", "Azul marino",
        "Gris oscuro", "Dorado", "Azul acero claro", "Morado"
    )

    private val themeColorOptions = listOf(
        ThemeColorOption("fontcolor", "Color del texto", "Texto de los elementos del sistema", "#FFFFFFFF"),
        ThemeColorOption("fontshadowcolor", "Sombra del texto", "Sombra de las letras cuando el estilo Standard está activo", "#00000000"),
        ThemeColorOption("focuscolor", "Color de enfoque", "Resaltado de elementos seleccionados", "#FF1E9BFF"),
        ThemeColorOption("homescreen-dimmer", "Oscurecimiento del inicio", "Filtro de color sobre la zona superior del menú principal", "#00000000"),
        ThemeColorOption("functionscreen-dimmer", "Oscurecimiento de funciones", "Filtro de color sobre la pantalla de funciones", "#00000000"),
        ThemeColorOption("titlename-dimmer", "Oscurecimiento del título", "Filtro detrás del nombre de la aplicación", "#00000000")
    )

    private data class DecodedGalleryImage(
        val bitmap: Bitmap,
        val originalWidth: Int,
        val originalHeight: Int
    )

    private data class PixelArtRenderResult(
        val bitmap: Bitmap,
        val multiplier: Int,
        val sourceCropWidth: Int,
        val sourceCropHeight: Int
    )

    /** Interactive crop viewport: drag to pan and pinch/slider to zoom. */
    private inner class ImageCropViewport(
        context: android.content.Context,
        private val bitmap: Bitmap,
        private val targetAspect: Float,
        private val preservePixelArt: Boolean
    ) : View(context) {
        private var pixelArtMode = preservePixelArt
        private val imagePaint = Paint(Paint.ANTI_ALIAS_FLAG or (if (preservePixelArt) 0 else Paint.FILTER_BITMAP_FLAG)).apply {
            isFilterBitmap = !preservePixelArt
            isAntiAlias = !preservePixelArt
        }
        private val borderPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
            color = Color.WHITE; style = Paint.Style.STROKE; strokeWidth = dp(2).toFloat()
        }
        private val shadePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0x99000000.toInt() }
        private var zoom = 1f
        private var offsetX = 0f
        private var offsetY = 0f
        private var lastX = 0f
        private var lastY = 0f
        private var dragging = false
        private val minZoom = 1f
        private val maxZoom = 5f
        private val scaleDetector = ScaleGestureDetector(context, object : ScaleGestureDetector.SimpleOnScaleGestureListener() {
            override fun onScale(detector: ScaleGestureDetector): Boolean {
                val old = zoom
                zoom = (zoom * detector.scaleFactor).coerceIn(minZoom, maxZoom)
                val factor = zoom / old
                val focusX = detector.focusX
                val focusY = detector.focusY
                offsetX = focusX - (focusX - offsetX) * factor
                offsetY = focusY - (focusY - offsetY) * factor
                constrainOffsets(); invalidate(); return true
            }
        })

        override fun onMeasure(widthMeasureSpec: Int, heightMeasureSpec: Int) {
            val width = MeasureSpec.getSize(widthMeasureSpec)
            val height = (width / targetAspect).toInt().coerceAtLeast(dp(100))
            setMeasuredDimension(width, height)
        }

        override fun onSizeChanged(w: Int, h: Int, oldw: Int, oldh: Int) {
            super.onSizeChanged(w, h, oldw, oldh)
            if (oldw == 0 || oldh == 0) {
                offsetX = (w - scaledWidth()).takeIf { it.isFinite() }?.div(2f) ?: 0f
                offsetY = (h - scaledHeight()).takeIf { it.isFinite() }?.div(2f) ?: 0f
                constrainOffsets()
            }
        }
        private fun baseScale(): Float = maxOf(width.toFloat() / bitmap.width, height.toFloat() / bitmap.height)
        private fun scaledWidth(): Float = bitmap.width * baseScale() * zoom
        private fun scaledHeight(): Float = bitmap.height * baseScale() * zoom
        private fun constrainOffsets() {
            val sw = scaledWidth(); val sh = scaledHeight()
            val centerX = (width - sw) / 2f; val centerY = (height - sh) / 2f
            offsetX = if (sw <= width) centerX else offsetX.coerceIn(width - sw, 0f)
            offsetY = if (sh <= height) centerY else offsetY.coerceIn(height - sh, 0f)
        }
        fun setZoomFromSlider(progress: Int) {
            zoom = 1f + (progress.coerceIn(0, 100) / 100f) * (maxZoom - minZoom)
            if (width > 0 && height > 0) {
                val sw = scaledWidth(); val sh = scaledHeight()
                offsetX = (width - sw) / 2f; offsetY = (height - sh) / 2f
                constrainOffsets(); invalidate()
            }
        }
        fun zoomProgress(): Int = (((zoom - minZoom) / (maxZoom - minZoom)) * 100f).toInt()
        fun setPixelArtMode(enabled: Boolean) {
            pixelArtMode = enabled
            imagePaint.isFilterBitmap = !enabled
            imagePaint.isAntiAlias = !enabled
            invalidate()
        }
        fun centerImage() { zoom = 1f; offsetX = (width - scaledWidth()) / 2f; offsetY = (height - scaledHeight()) / 2f; invalidate() }
        fun cropRect(): RectF {
            require(bitmap.width > 0 && bitmap.height > 0) { "La imagen de origen no tiene dimensiones válidas." }
            val scale = baseScale() * zoom
            require(scale.isFinite() && scale > 0f) { "No se pudo calcular la escala del recorte." }
            // Keep the starting edge at least one source pixel before the image end.
            // Otherwise coerceIn(left + 1, width) receives min > max for a 1px edge.
            val maxLeft = (bitmap.width - 1).toFloat()
            val maxTop = (bitmap.height - 1).toFloat()
            val left = (-offsetX / scale).takeIf { it.isFinite() }?.coerceIn(0f, maxLeft) ?: 0f
            val top = (-offsetY / scale).takeIf { it.isFinite() }?.coerceIn(0f, maxTop) ?: 0f
            val rightValue = ((width - offsetX) / scale).takeIf { it.isFinite() } ?: bitmap.width.toFloat()
            val bottomValue = ((height - offsetY) / scale).takeIf { it.isFinite() } ?: bitmap.height.toFloat()
            val right = rightValue.coerceIn(left + 1f, bitmap.width.toFloat())
            val bottom = bottomValue.coerceIn(top + 1f, bitmap.height.toFloat())
            return RectF(left, top, right, bottom)
        }
        override fun onDraw(canvas: Canvas) {
            super.onDraw(canvas)
            if (width == 0 || height == 0) return
            canvas.drawColor(Color.BLACK)
            val dst = RectF(offsetX, offsetY, offsetX + scaledWidth(), offsetY + scaledHeight())
            val radius = dp(if (targetAspect < 1f) 26 else 7).toFloat()
            val frame = RectF(0f, 0f, width.toFloat(), height.toFloat())
            val clipPath = android.graphics.Path().apply {
                addRoundRect(frame, radius, radius, android.graphics.Path.Direction.CW)
            }
            val save = canvas.save(); canvas.clipPath(clipPath)
            canvas.drawBitmap(bitmap, null, dst, imagePaint)
            canvas.restoreToCount(save)
            canvas.drawRoundRect(RectF(1f, 1f, width - 1f, height - 1f), radius, radius, borderPaint)
        }
        override fun onTouchEvent(event: MotionEvent): Boolean {
            scaleDetector.onTouchEvent(event)
            when (event.actionMasked) {
                MotionEvent.ACTION_DOWN -> { lastX = event.x; lastY = event.y; dragging = true; parent?.requestDisallowInterceptTouchEvent(true); return true }
                MotionEvent.ACTION_POINTER_DOWN -> { dragging = false; return true }
                MotionEvent.ACTION_MOVE -> {
                    if (!scaleDetector.isInProgress && dragging && event.pointerCount == 1) {
                        offsetX += event.x - lastX; offsetY += event.y - lastY
                        lastX = event.x; lastY = event.y; constrainOffsets(); invalidate()
                    } else if (event.pointerCount > 1) { dragging = false }
                    return true
                }
                MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> { dragging = false; parent?.requestDisallowInterceptTouchEvent(false); return true }
            }
            return true
        }
    }

    /** Prepared PS4 sound assets; source filenames are arbitrary, output names are fixed by the theme format. */
    private data class SoundAssetTarget(
        val requestCode: Int,
        val title: String,
        val outputName: String,
        val extension: String,
        val isHomeMusic: Boolean = false
    )

    private val soundAssetTargets = listOf(
        SoundAssetTarget(PICK_AUDIO_AT9, "Música de inicio", "bgm_home.at9", "at9", true),
        SoundAssetTarget(PICK_VAG_CURSOR, "Movimiento del cursor", "se_cursor.vag", "vag"),
        SoundAssetTarget(PICK_VAG_DECIDE, "Confirmar / seleccionar", "se_decide.vag", "vag"),
        SoundAssetTarget(PICK_VAG_CANCEL, "Cancelar / regresar", "se_cancel.vag", "vag")
    )

    /** PS4 slot map: MIMI-TYPH for content files, PS4 theme format for function files. */
    private data class ThemeAssetTarget(
        val key: String,
        val relativeDir: String,
        val title: String,
        val expectedSize: String,
        val outputWidth: Int,
        val outputHeight: Int,
        val fitMode: ImageFitMode = ImageFitMode.CONTAIN,
        val create660Variant: Boolean = false,
        val fileName: String = key,
        val alternateSuffix: String? = if (create660Variant) "_4k" else null,
        val alternateWidth: Int = 660,
        val alternateHeight: Int = 660
    )

    private var activeProject: File? = null
    private var currentPageKey: String = "permission"
    private val scrollPositions = mutableMapOf<String, Int>()
    private val expandedSectionStates = mutableMapOf<String, Boolean>()
    private var pendingAssetTarget: ThemeAssetTarget? = null
    private var previewMode: String = "functions"
    private lateinit var content: LinearLayout
    private lateinit var status: TextView
    private val notificationHandler = Handler(Looper.getMainLooper())
    private var activeNotification: View? = null
    private var notificationHideTask: Runnable? = null
    private var audioBrowserReturnPage: String = "home"
    private var audioBrowserTarget: SoundAssetTarget? = null
    private var audioBrowserMode: AudioBrowserMode? = null
    private val audioBrowserSelectedFiles = linkedSetOf<String>()
    private var audioPreviewPlayer: MediaPlayer? = null
    private var audioPreviewTemp: File? = null
    private var audioPreviewStatus: TextView? = null
    private var audioPreviewStopButton: Button? = null
    private var audioPreviewGeneration = 0
    private var audioBrowserScanGeneration = 0

    private fun preferences() = getSharedPreferences(PREFS, MODE_PRIVATE)

    private fun palette(): AppPalette {
        val key = preferences().getString(KEY_PALETTE, "ocean") ?: "ocean"
        val base = palettes.firstOrNull { it.key == key } ?: palettes.first()
        val customAccent = preferences().getString(KEY_CUSTOM_ACCENT, null)
        val customBg = preferences().getString(KEY_CUSTOM_BG, null)
        val opacityPercent = preferences().getInt(KEY_CARD_OPACITY, 90).coerceIn(45, 100)
        val cardAlpha = (Color.alpha(base.card) * opacityPercent / 100).coerceIn(0, 255)
        val adjustedCard = Color.argb(cardAlpha, Color.red(base.card), Color.green(base.card), Color.blue(base.card))
        return base.copy(
            card = adjustedCard,
            accent = customAccent?.let { runCatching { Color.parseColor(it) }.getOrNull() } ?: base.accent,
            background = customBg?.let { runCatching { Color.parseColor(it) }.getOrNull() } ?: base.background
        )
    }

    private fun downloadsDir(): File =
        Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOWNLOADS)

    private fun themeStudioDir(): File = File(downloadsDir(), "Theme Studio Files")
    private fun projectsDir(): File = File(themeStudioDir(), "theme files")
    private fun gp4ThemeRootDir(): File = File(themeStudioDir(), "GP4 Theme Files")
    private fun pkgThemesRootDir(): File = File(themeStudioDir(), "PKG Themes")
    private fun vagFilesRootDir(): File = File(themeStudioDir(), "VAG Files")
    private fun vagNavigationDir(): File = File(vagFilesRootDir(), "VAG Navigation")
    private fun vagMusicThemeDir(): File = File(vagFilesRootDir(), "VAG Music Theme")
    // This folder is intentionally NOT created by ensureStorageLayout(). It is generated only on demand.
    private fun resourcesDir(): File = File(themeStudioDir(), "Recursos")
    private fun resourcesBackupRootDir(): File = File(themeStudioDir(), "Respaldos de recursos")

    private fun safeOutputFolderName(name: String): String =
        name.replace(Regex("[^A-Za-z0-9._ -]"), "_").trim().trim('.', ' ').take(80).ifBlank { "Theme" }

    private fun gp4OutputDir(project: File): File = File(gp4ThemeRootDir(), safeOutputFolderName(project.name))
    private fun pkgOutputDir(project: File): File = File(pkgThemesRootDir(), safeOutputFolderName(project.name))

    /** Creates the shared output tree and copies legacy projects without deleting their originals. */
    private fun ensureStorageLayout(): Boolean {
        val directories = listOf(
            themeStudioDir(), projectsDir(), gp4ThemeRootDir(), pkgThemesRootDir(),
            vagNavigationDir(), vagMusicThemeDir()
        )
        for (dir in directories) {
            if (!dir.exists() && !dir.mkdirs()) return false
            if (!dir.isDirectory || !dir.canWrite()) return false
        }

        // Preserve files created by earlier builds using the old lowercase/misspelled paths.
        if (!preferences().getBoolean(KEY_VAG_STORAGE_MIGRATED, false)) {
            val legacyVagRoot = File(themeStudioDir(), "vag files")
            val copied = copyMissingFiles(File(legacyVagRoot, "vag navegation"), vagNavigationDir()) &&
                copyMissingFiles(File(legacyVagRoot, "vag navigation"), vagNavigationDir()) &&
                copyMissingFiles(File(legacyVagRoot, "vag music theme"), vagMusicThemeDir())
            if (copied) preferences().edit().putBoolean(KEY_VAG_STORAGE_MIGRATED, true).apply()
        }

        if (!preferences().getBoolean(KEY_STORAGE_MIGRATED, false)) {
            var migrationOk = true
            val legacyRoot = File(downloadsDir(), "Themes Files")
            if (legacyRoot.isDirectory) {
                val legacyProjects = legacyRoot.listFiles()?.filter { it.isDirectory && isValidProject(it) } ?: emptyList()
                for (source in legacyProjects) {
                    val destination = File(projectsDir(), source.name)
                    if (!destination.exists()) {
                        val copied = runCatching { source.copyRecursively(destination, overwrite = false) }.getOrDefault(false)
                        if (!copied) {
                            destination.deleteRecursively()
                            migrationOk = false
                        }
                    }
                }
                val oldSettings = File(legacyRoot, ".app-settings")
                val newSettings = File(themeStudioDir(), ".app-settings")
                if (oldSettings.isDirectory && !newSettings.exists()) {
                    val copied = runCatching { oldSettings.copyRecursively(newSettings, overwrite = false) }.getOrDefault(false)
                    if (!copied) {
                        newSettings.deleteRecursively()
                        migrationOk = false
                    }
                }
                val savedBackground = preferences().getString(KEY_BACKGROUND_FILE, null)
                if (savedBackground != null) {
                    val oldSettingsPath = oldSettings.absolutePath + File.separator
                    if (savedBackground.startsWith(oldSettingsPath)) {
                        val relative = savedBackground.removePrefix(oldSettingsPath)
                        val migratedBackground = File(newSettings, relative)
                        if (migratedBackground.isFile) {
                            preferences().edit().putString(KEY_BACKGROUND_FILE, migratedBackground.absolutePath).apply()
                        }
                    }
                }
            }
            if (migrationOk) preferences().edit().putBoolean(KEY_STORAGE_MIGRATED, true).apply()
        }
        return true
    }

    private fun copyMissingFiles(source: File, destination: File): Boolean {
        if (!source.isDirectory) return true
        return try {
            source.walkTopDown().filter { it.isFile }.forEach { file ->
                val relative = file.relativeTo(source).path
                val target = File(destination, relative)
                if (!target.exists()) {
                    val parent = target.parentFile
                    if (parent != null && !parent.exists() && !parent.mkdirs()) return false
                    file.copyTo(target, overwrite = false)
                }
            }
            true
        } catch (_: Exception) { false }
    }

    private fun hasStorageAccess(): Boolean = Environment.isExternalStorageManager()

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        applySystemBars()
        if (preferences().getString(KEY_APP_LANGUAGE, null).isNullOrBlank()) {
            val system = Locale.getDefault().language
            val initial = if (supportedLanguages().any { it.first == system }) system else "en"
            showLanguagePicker(firstLaunch = true, suggested = initial)
        } else {
            showPermissionOrHome()
        }
    }

    private fun supportedLanguages(): List<Pair<String, String>> = listOf(
        "es" to "Español", "en" to "English", "pt" to "Português (Brasil)",
        "fr" to "Français", "de" to "Deutsch", "it" to "Italiano",
        "ru" to "Русский", "ja" to "日本語", "ko" to "한국어",
        "zh" to "简体中文", "ar" to "العربية", "id" to "Bahasa Indonesia",
        "hi" to "हिन्दी"
    )

    private fun showLanguagePicker(firstLaunch: Boolean = false, suggested: String? = null) {
        val languages = supportedLanguages()
        val current = preferences().getString(KEY_APP_LANGUAGE, suggested ?: "es") ?: "es"
        val selected = languages.indexOfFirst { it.first == current }.coerceAtLeast(0)
        val builder = dialogBuilder().setTitle(if (firstLaunch) tr("Elegir idioma") else tr("Idioma de la aplicación"))
            .setSingleChoiceItems(languages.map { it.second }.toTypedArray(), selected) { dialog, which ->
                preferences().edit().putString(KEY_APP_LANGUAGE, languages[which].first).apply()
                dialog.dismiss()
                applySystemBars()
                if (firstLaunch) showPermissionOrHome() else showSettings()
            }
        if (!firstLaunch) builder.setNegativeButton("Cancelar", null)
        builder.setCancelable(!firstLaunch).show()
    }

    /** Loads the bundled translations once. The catalog is kept separate from UI logic. */
    private val localizationCatalog: JSONObject by lazy {
        runCatching {
            assets.open("localization/strings.json").bufferedReader(Charsets.UTF_8).use {
                JSONObject(it.readText())
            }
        }.getOrElse { JSONObject() }
    }

    private fun tr(text: String): String {
        val lang = preferences().getString(KEY_APP_LANGUAGE, "es") ?: "es"
        if (lang == "es" || text.isEmpty()) return text
        val languages = localizationCatalog.optJSONObject("languages") ?: return text
        val dictionary = languages.optJSONObject(lang) ?: JSONObject()
        val englishDictionary = languages.optJSONObject("en") ?: JSONObject()
        val exact = dictionary.optString(text, "").ifEmpty { englishDictionary.optString(text, "") }
        if (exact.isNotEmpty()) return exact

        // Dynamic messages can combine variable values with complete UI phrases.
        // Try the selected language first, then English so newly added/error paths
        // never silently fall back to Spanish in a translated interface.
        var translated = text
        for (source in listOf(dictionary, englishDictionary)) {
            val phraseKeys = mutableListOf<String>()
            val phraseIterator = source.keys()
            while (phraseIterator.hasNext()) phraseKeys.add(phraseIterator.next())
            for (key in phraseKeys.filter { it.length >= 8 && it.any(Char::isWhitespace) }.sortedByDescending { it.length }) {
                val replacement = source.optString(key, "")
                if (replacement.isNotEmpty()) translated = translated.replace(key, replacement)
            }
        }

        // Keep filenames, sizes, paths, and native error details intact while
        // translating their surrounding explanatory text.
        val allFragments = localizationCatalog.optJSONObject("fragments") ?: JSONObject()
        for (source in listOf(allFragments.optJSONObject(lang) ?: JSONObject(), allFragments.optJSONObject("en") ?: JSONObject())) {
            val keys = mutableListOf<String>()
            val iterator = source.keys()
            while (iterator.hasNext()) keys.add(iterator.next())
            for (key in keys.sortedByDescending { it.length }) {
                val replacement = source.optString(key, "")
                if (replacement.isNotEmpty()) translated = translated.replace(key, replacement)
            }
        }
        return translated
    }

    /** AlertDialog.Builder adapter so titles, messages, buttons, and choice lists use the selected language. */
    private inner class LocalizedAlertDialogBuilder : AlertDialog.Builder(
        ContextThemeWrapper(this@MainActivity, R.style.ThemeStudioDialog)
    ) {
        /** Applies the currently selected app palette to native dialogs after Android creates them. */
        override fun show(): AlertDialog {
            val dialog = super.show()
            styleAppDialog(dialog)
            return dialog
        }

        override fun setTitle(title: CharSequence?): AlertDialog.Builder =
            super.setTitle(title?.let { tr(it.toString()) })

        override fun setMessage(message: CharSequence?): AlertDialog.Builder =
            super.setMessage(message?.let { tr(it.toString()) })

        override fun setPositiveButton(
            text: CharSequence?, listener: DialogInterface.OnClickListener?
        ): AlertDialog.Builder = super.setPositiveButton(text?.let { tr(it.toString()) }, listener)

        override fun setNegativeButton(
            text: CharSequence?, listener: DialogInterface.OnClickListener?
        ): AlertDialog.Builder = super.setNegativeButton(text?.let { tr(it.toString()) }, listener)

        override fun setNeutralButton(
            text: CharSequence?, listener: DialogInterface.OnClickListener?
        ): AlertDialog.Builder = super.setNeutralButton(text?.let { tr(it.toString()) }, listener)

        override fun setItems(
            items: Array<out CharSequence>?, listener: DialogInterface.OnClickListener?
        ): AlertDialog.Builder = super.setItems(
            items?.map { tr(it.toString()) as CharSequence }?.toTypedArray(), listener
        )

        override fun setSingleChoiceItems(
            items: Array<out CharSequence>?, checkedItem: Int,
            listener: DialogInterface.OnClickListener?
        ): AlertDialog.Builder = super.setSingleChoiceItems(
            items?.map { tr(it.toString()) as CharSequence }?.toTypedArray(), checkedItem, listener
        )
    }

    override fun onPause() {
        stopAudioPreview()
        super.onPause()
    }

    override fun onDestroy() {
        audioBrowserScanGeneration++
        stopAudioPreview()
        super.onDestroy()
    }

    override fun onResume() {
        super.onResume()
        applySystemBars()
        if (hasStorageAccess() && ::content.isInitialized) {
            val project = activeProject
            when {
                currentPageKey == "settings" -> showSettings()
                currentPageKey.startsWith("editor:") && project != null && isValidProject(project) -> openProject(project)
                currentPageKey == "audio_music" -> showMusicAudioConverter()
                currentPageKey == "audio_navigation" -> showNavigationAudioConverter()
                currentPageKey.startsWith("audio_browser:") && audioBrowserMode != null ->
                    showAudioBrowser(audioBrowserMode!!, audioBrowserTarget, keepReturnPage = true, preserveSelection = true)
                else -> showHome()
            }
        }
    }

    @Suppress("DEPRECATION")
    override fun onBackPressed() {
        if (currentPageKey.startsWith("audio_browser:")) leaveAudioBrowser()
        else super.onBackPressed()
    }

    private fun applySystemBars() {
        val p = palette()
        window.statusBarColor = p.background
        window.navigationBarColor = p.background
        window.decorView.systemUiVisibility = 0
    }

    private fun showPermissionOrHome() {
        if (hasStorageAccess()) {
            showHome()
        } else {
            currentPageKey = "permission"
            val page = basePage()
            addTopBar(page, "PS4 Theme Studio", showSettingsButton = false)
            page.addView(subtitle("Primero necesitamos preparar la carpeta de proyectos."), top(8))
            page.addView(infoCard(
                "Permiso de almacenamiento",
                "Para guardar y volver a abrir tus proyectos en Download/Theme Studio Files/, Android requiere habilitar el acceso especial a archivos. No se necesita internet."
            ), top(18))
            page.addView(actionButton("Conceder acceso al almacenamiento", true) { requestStorageAccess() }, top(18))
            page.addView(label("El permiso se puede retirar en los ajustes de Android cuando quieras.", 12, palette().muted), top(12))
            setContentView(wrap(page))
        }
    }

    private fun requestStorageAccess() {
        try {
            val intent = Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION).apply {
                data = Uri.parse("package:$packageName")
            }
            startActivity(intent)
        } catch (_: Exception) {
            try {
                startActivity(Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION))
            } catch (e: Exception) {
                toast("No se pudo abrir el permiso de almacenamiento: ${e.message}")
            }
        }
    }

    /** Home dashboard: fast access to projects and the two intentionally separate VAG workflows. */
    private fun showHome() {
        if (!hasStorageAccess()) {
            showPermissionOrHome()
            return
        }
        if (!ensureStorageLayout()) {
            showError()
            return
        }

        currentPageKey = "home"
        val root = projectsDir()
        val projects = findProjects(root)
        activeProject = null
        val page = basePage()
        addTopBar(page, "PS4 Theme Studio")
        page.addView(studioHero(), top(14))
        if (projects.isEmpty()) {
            page.addView(sectionTitle("COMIENZA AQUÍ"), top(22))
            page.addView(actionButton("↻  Recargar temas", false) { showHome() }, top(9))
            page.addView(actionButton("＋  Crear tema", true) { showCreateDialog() }, top(9))
            page.addView(actionButton("♫  Convertidores VAG", false) { showVagConverterChooser() }, top(9))
            page.addView(infoCard(
                "Tu galería está vacía",
                "Crea tu primer tema estático o prepara archivos de audio para tus temas."
            ), top(14))
        } else {
            val quickActions = LinearLayout(this).apply {
                orientation = LinearLayout.HORIZONTAL
                gravity = Gravity.CENTER_VERTICAL
            }
            quickActions.addView(actionButton("＋ Crear tema", true) { showCreateDialog() },
                LinearLayout.LayoutParams(0, dp(43), 1f).apply { rightMargin = dp(5) })
            quickActions.addView(actionButton("♫ Convertidores VAG", false) { showVagConverterChooser() },
                LinearLayout.LayoutParams(0, dp(43), 1f).apply { leftMargin = dp(5) })
            page.addView(quickActions, top(15))
            page.addView(sectionTitle("MIS TEMAS"), top(22))
            val savedThemeLabel = if (projects.size == 1) tr("tema guardado") else tr("temas guardados")
            page.addView(label("${projects.size} $savedThemeLabel", 12, palette().muted), top(5))
            page.addView(actionButton("↻  Recargar temas", false) { showHome() }, top(7))
            for (project in projects) {
                val manifest = readManifest(project)
                val name = manifest.optString("themeName", project.name)
                val updated = manifest.optString("updatedUtc", "")
                page.addView(projectCard(name, project.absolutePath, updated) { openProject(project) }, top(9))
            }
        }

        page.addView(sectionTitle("RECURSOS PARA TUS TEMAS"), top(22))
        page.addView(infoCard(
            "Paquete de imágenes PS4",
            "Genera cuatro carpetas con el pack de recursos actualizado: 9 iconos de funciones, 10 iconos transparentes de aplicaciones PS4, una imagen base para fondos de 1920 × 1080 y un icono de tema ICON0_PNG de 512 × 512. No se crea hasta que pulses el botón. Si regeneras, se reemplazará todo el contenido anterior después de guardar y verificar una copia de seguridad."
        ), top(8))
        page.addView(actionButton("📦  Generar / regenerar recursos", false) {
            showResourceGenerationDialog()
        }, top(8))

        page.addView(infoCard("Biblioteca local", root.absolutePath), top(20))
        status = label("Almacenamiento listo · ${palette().name}", 11, palette().accent)
        page.addView(status, top(10))
        setContentView(wrap(page))
    }

    /** Focused visual header that follows the app's selected color palette. */
    private fun studioHero(): LinearLayout {
        val p = palette()
        return LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(18), dp(18), dp(18), dp(18))
            background = GradientDrawable(
                GradientDrawable.Orientation.TL_BR,
                intArrayOf(p.card, p.background)
            ).apply {
                cornerRadius = dp(22).toFloat()
                setStroke(dp(1), p.stroke)
            }
            addView(label("CREADOR MÓVIL · TEMAS ESTÁTICOS", 10, p.accent, true))
            addView(label("Tu menú PS4,\ntu estilo.", 27, p.text, true).apply {
                setLineSpacing(dp(1).toFloat(), 1f)
            }, top(6))
            addView(label("Diseña y prepara temas estáticos para tu PS4.", 12, p.muted), top(5))
        }
    }

    /** Reusable card; the two audio profiles stay visually and technically distinct. */
    private fun audioToolCard(
        icon: String,
        eyebrow: String,
        heading: String,
        description: String,
        profile: String,
        stored: String,
        action: String,
        accent: Int,
        onClick: () -> Unit
    ): LinearLayout = LinearLayout(this).apply {
        orientation = LinearLayout.VERTICAL
        setPadding(dp(15), dp(14), dp(15), dp(13))
        background = GradientDrawable().apply {
            cornerRadius = dp(18).toFloat()
            setColor(palette().card)
            setStroke(dp(1), accent)
        }
        val header = LinearLayout(this@MainActivity).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }
        val iconView = TextView(this@MainActivity).apply {
            text = icon
            textSize = 27f
            gravity = Gravity.CENTER
            setTextColor(accent)
            background = GradientDrawable().apply {
                shape = GradientDrawable.OVAL
                setColor(Color.argb(34, Color.red(accent), Color.green(accent), Color.blue(accent)))
            }
        }
        header.addView(iconView, LinearLayout.LayoutParams(dp(50), dp(50)))
        val headings = LinearLayout(this@MainActivity).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(11), 0, 0, 0)
            addView(label(eyebrow, 9, accent, true))
            addView(label(heading, 17, palette().text, true), top(1))
        }
        header.addView(headings, LinearLayout.LayoutParams(0, -2, 1f))
        addView(header)
        addView(label(description, 12, palette().muted), top(8))
        val meta = LinearLayout(this@MainActivity).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(dp(9), dp(6), dp(9), dp(6))
            background = GradientDrawable().apply {
                cornerRadius = dp(9).toFloat()
                setColor(Color.argb(24, Color.red(accent), Color.green(accent), Color.blue(accent)))
            }
            addView(label(profile, 10, accent, true), LinearLayout.LayoutParams(0, -2, 1f))
            addView(label(stored, 10, palette().muted))
        }
        addView(meta, top(10))
        addView(actionButton(action, false, onClick), top(9))
    }

    private fun addTopBar(page: LinearLayout, heading: String, showSettingsButton: Boolean = true) {
        val bar = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }
        val menuButton = actionButton("☰ Menú", false) { }.apply {
            textSize = 14f
            contentDescription = tr("Abrir menú Temas y Crear")
            minimumWidth = dp(84)
        }
        menuButton.setOnClickListener { showNavigationMenu(menuButton) }
        bar.addView(menuButton, LinearLayout.LayoutParams(dp(84), dp(48)))
        bar.addView(label(heading, 21, palette().text, true).apply {
            maxLines = 1
            setPadding(dp(10), 0, dp(4), 0)
        }, LinearLayout.LayoutParams(0, -2, 1f))
        if (showSettingsButton) {
            val settingsButton = actionButton("⚙", false) { showSettings() }.apply {
                textSize = 21f
                contentDescription = tr("Configuración")
                minimumWidth = dp(50)
            }
            bar.addView(settingsButton, LinearLayout.LayoutParams(dp(50), dp(48)))
        }
        page.addView(bar)
    }

    /** Menú principal con estilo oscuro y acento coherente con la paleta de la aplicación. */
    private fun showNavigationMenu(anchor: View) {
        val popup = PopupMenu(ContextThemeWrapper(this, R.style.ThemeStudioPopup), anchor)
        popup.menu.add(tr("⌂  Mis temas")).setOnMenuItemClickListener {
            showHome()
            true
        }
        popup.menu.add(tr("＋  Crear tema")).setOnMenuItemClickListener {
            showCreateDialog()
            true
        }
        popup.menu.add(tr("♫  Convertidores VAG")).setOnMenuItemClickListener {
            showVagConverterChooser()
            true
        }
        popup.menu.add(tr("📦  Generar / regenerar recursos")).setOnMenuItemClickListener {
            showResourceGenerationDialog()
            true
        }
        popup.menu.add(tr("⚙  Configuración")).setOnMenuItemClickListener {
            showSettings()
            true
        }
        popup.show()
    }

    /** Explain the destructive part of regeneration and obtain explicit user confirmation. */
    private fun showResourceGenerationDialog() {
        if (!hasStorageAccess()) {
            requestStorageAccess()
            return
        }
        val target = resourcesDir()
        val exists = target.exists()
        if (exists && !target.isDirectory) {
            showError()
            return
        }
        val message = buildString {
            append("Destino:\n")
            append(target.absolutePath)
            append("\n\nEl paquete incluye cuatro carpetas: 9 iconos de funciones (100 × 100), 10 iconos transparentes de aplicaciones PS4 (660 × 660), una imagen base para fondos (1920 × 1080) y un icono de tema ICON0_PNG (512 × 512).")
            if (exists) {
                append("\n\nIMPORTANTE: la regeneración reemplazará TODO lo que haya dentro de Recursos, incluidos archivos que hayas añadido o modificado.")
                append("\n\nAntes de reemplazarla, la aplicación copiará la carpeta completa en:\n")
                append(resourcesBackupRootDir().absolutePath)
                append("\n\nSi la copia no puede completarse y verificarse, la regeneración se cancelará y la carpeta actual se conservará.")
            } else {
                append("\n\nLa carpeta Recursos todavía no existe. Se creará ahora y no se modificará ninguna otra carpeta.")
            }
        }
        val dialog = dialogBuilder()
            .setTitle(if (exists) "Generar / regenerar recursos" else "Generar recursos")
            .setMessage(message)
            .setNegativeButton("Cancelar", null)
            .setPositiveButton(if (exists) "Crear copia y regenerar" else "Generar recursos") { _, _ ->
                generateResourcesPackage()
            }
            .create()
        dialog.setOnShowListener {
            dialog.getButton(AlertDialog.BUTTON_POSITIVE)?.setTextColor(palette().accent)
            dialog.getButton(AlertDialog.BUTTON_NEGATIVE)?.setTextColor(palette().muted)
            dialog.window?.setBackgroundDrawable(GradientDrawable().apply {
                cornerRadius = dp(18).toFloat()
                setColor(palette().card)
                setStroke(dp(1), palette().stroke)
            })
        }
        dialog.show()
    }

    /** Run extraction and backup off the UI thread so large user-added folders do not freeze the app. */
    private fun generateResourcesPackage() {
        if (!ensureStorageLayout()) {
            showError()
            return
        }
        val target = resourcesDir()
        if (target.exists() && !target.isDirectory) {
            showError()
            return
        }
        val progress = dialogBuilder()
            .setTitle("Generando recursos")
            .setMessage("Preparando los archivos y verificando la copia de seguridad. No cierres la aplicación.")
            .setCancelable(false)
            .create()
        progress.show()

        Thread {
            val result = runCatching { generateResourcesPackageOnDisk() }
            runOnUiThread {
                progress.dismiss()
                result.onSuccess { generated ->
                    val backupNote = generated.second?.let { "\nCopia de seguridad: ${it.absolutePath}" } ?: ""
                    dialogBuilder()
                        .setTitle("Recursos generados")
                        .setMessage("Se generaron ${generated.first} archivos en:\n${resourcesDir().absolutePath}$backupNote")
                        .setPositiveButton("Aceptar", null)
                        .show()
                }.onFailure { error ->
                    showError()
                }
            }
        }.apply { name = "ps4-theme-resource-generator" }.start()
    }

    /** Disk-only transaction: stage first, verify backup, then replace the old folder. */
    private fun generateResourcesPackageOnDisk(): Pair<Int, File?> {
        val parent = themeStudioDir()
        val target = resourcesDir()
        val stamp = java.text.SimpleDateFormat("yyyyMMdd_HHmmss_SSS", Locale.ROOT).format(java.util.Date())
        val staging = File(parent, ".Recursos_generando_$stamp")
        var backup: File? = null
        try {
            if (staging.exists() && !staging.deleteRecursively()) {
                throw IllegalStateException("No se pudo limpiar la carpeta temporal de generación.")
            }
            if (!staging.mkdirs()) throw IllegalStateException("No se pudo crear la carpeta temporal de recursos.")

            val extractedFiles = extractBundledResources(staging)
            if (extractedFiles <= 0) throw IllegalStateException("El paquete integrado no contiene archivos válidos.")

            // Back up an existing directory before removing or replacing anything.
            if (target.exists()) {
                if (!target.isDirectory) throw IllegalStateException("La ruta Recursos no es una carpeta.")
                val backupRoot = resourcesBackupRootDir()
                if (!backupRoot.exists() && !backupRoot.mkdirs()) {
                    throw IllegalStateException("No se pudo crear la carpeta de respaldos. La carpeta Recursos original se conservó.")
                }
                backup = File(backupRoot, "Recursos_$stamp")
                if (!target.copyRecursively(backup, overwrite = false)) {
                    backup.deleteRecursively()
                    backup = null
                    throw IllegalStateException("No se pudo completar la copia de seguridad. La carpeta Recursos original se conservó.")
                }
                if (!sameDirectoryContents(target, backup)) {
                    backup.deleteRecursively()
                    backup = null
                    throw IllegalStateException("La copia de seguridad no superó la verificación SHA-256. No se reemplazó la carpeta original.")
                }
            }

            if (target.exists() && !target.deleteRecursively()) {
                throw IllegalStateException("La copia de seguridad está guardada, pero no se pudo retirar la carpeta anterior. Respaldo: ${backup?.absolutePath ?: "no disponible"}")
            }
            if (!staging.renameTo(target)) {
                val copied = runCatching { staging.copyRecursively(target, overwrite = false) }.getOrDefault(false)
                val installedAndVerified = copied && sameDirectoryContents(staging, target)
                if (!installedAndVerified) {
                    target.deleteRecursively()
                    val saved = backup
                    if (saved != null && saved.isDirectory) {
                        val restored = runCatching { saved.copyRecursively(target, overwrite = false) }.getOrDefault(false)
                        if (!restored || !sameDirectoryContents(saved, target)) {
                            throw IllegalStateException("Falló la instalación y la restauración automática. La copia de seguridad original sigue guardada en: ${saved.absolutePath}")
                        }
                    }
                    throw IllegalStateException("No se pudo verificar la carpeta nueva. Se restauró la carpeta anterior desde la copia de seguridad, cuando existía.")
                }
                staging.deleteRecursively()
            }

            val count = target.walkTopDown().count { it.isFile }
            return count to backup
        } catch (e: Exception) {
            staging.deleteRecursively()
            throw e
        }
    }

    /** Safe ZIP extraction: reject absolute paths and traversal entries. */
    private fun extractBundledResources(destination: File): Int {
        val root = destination.canonicalFile
        var fileCount = 0
        assets.open("ps4_theme_studio_resources.zip").use { raw ->
            ZipInputStream(java.io.BufferedInputStream(raw)).use { zip ->
                val buffer = ByteArray(16 * 1024)
                while (true) {
                    val entry = zip.nextEntry ?: break
                    val normalized = entry.name.replace('\\', '/')
                    if (normalized.startsWith("/") || normalized.split('/').any { it == ".." }) {
                        throw IllegalStateException("El paquete contiene una ruta no permitida.")
                    }
                    val output = File(root, normalized).canonicalFile
                    if (output.path != root.path && !output.path.startsWith(root.path + File.separator)) {
                        throw IllegalStateException("El paquete intenta escribir fuera de la carpeta Recursos.")
                    }
                    if (entry.isDirectory) {
                        if (!output.exists() && !output.mkdirs()) throw IllegalStateException("No se pudo crear ${entry.name}")
                    } else {
                        val parentDir = output.parentFile ?: throw IllegalStateException("Ruta de archivo inválida.")
                        if (!parentDir.exists() && !parentDir.mkdirs()) throw IllegalStateException("No se pudo crear una subcarpeta de recursos.")
                        FileOutputStream(output).use { out ->
                            while (true) {
                                val read = zip.read(buffer)
                                if (read < 0) break
                                out.write(buffer, 0, read)
                            }
                        }
                        fileCount++
                    }
                    zip.closeEntry()
                }
            }
        }
        return fileCount
    }

    /** Compare relative paths and SHA-256 file hashes so a partial/corrupt backup is never accepted. */
    private fun sameDirectoryContents(source: File, copy: File): Boolean {
        if (!source.isDirectory || !copy.isDirectory) return false
        fun snapshot(root: File): Map<String, String>? = try {
            val result = linkedMapOf<String, String>()
            root.walkTopDown().filter { it.isFile }.forEach { file ->
                val digest = MessageDigest.getInstance("SHA-256")
                file.inputStream().use { input ->
                    val buffer = ByteArray(16 * 1024)
                    while (true) {
                        val read = input.read(buffer)
                        if (read < 0) break
                        digest.update(buffer, 0, read)
                    }
                }
                val hash = digest.digest().joinToString("") { byte ->
                    Integer.toHexString(byte.toInt() and 0xFF).padStart(2, '0')
                }
                result[file.relativeTo(root).invariantSeparatorsPath] = "${file.length()}:$hash"
            }
            result
        } catch (_: Exception) { null }
        val original = snapshot(source) ?: return false
        val copied = snapshot(copy) ?: return false
        return original == copied
    }

    private fun showVagConverterChooser() {
        val options = arrayOf("KVAG · Música de fondo del tema", "VAGp · Sonidos de navegación")
        val dialog = dialogBuilder()
            .setTitle("¿Qué convertidor quieres usar?")
            .setItems(options) { _, which ->
                if (which == 0) showMusicAudioConverter() else showNavigationAudioConverter()
            }
            .setNegativeButton("Cancelar", null)
            .create()
        dialog.setOnShowListener {
            dialog.getButton(AlertDialog.BUTTON_NEGATIVE)?.setTextColor(palette().accent)
            dialog.window?.setBackgroundDrawable(GradientDrawable().apply {
                cornerRadius = dp(18).toFloat()
                setColor(palette().card)
                setStroke(dp(1), palette().stroke)
            })
        }
        dialog.show()
    }

    private fun showMusicAudioConverter() {
        if (!ensureStorageLayout()) {
            toast("No se pudo preparar Theme Studio Files/VAG Files/VAG Music Theme/.")
            return
        }
        val returnProject = activeProject
        currentPageKey = "audio_music"
        val files = vagMusicThemeDir().listFiles()?.filter {
            it.isFile && (it.extension.equals("vag", true) || it.extension.equals("kvag", true)) &&
                runCatching { validateKvagInput(it) }.isSuccess
        }?.sortedByDescending { it.lastModified() } ?: emptyList()

        val page = basePage()
        addTopBar(page, "Música del tema")
        page.addView(actionButton("‹  Volver", false) {
            if (returnProject != null && isValidProject(returnProject)) openProject(returnProject) else showHome()
        }, top(8))
        page.addView(subtitle("MP3 → KVAG / IMA SSI · 44.1 kHz estéreo"), top(4))
        page.addView(audioToolCard(
            icon = "♫",
            eyebrow = "PERFIL MUSICAL",
            heading = "VAG Music Theme",
            description = "Este convertidor crea KVAG para música de fondo. El formato VAGp de navegación no se admite aquí. Para instalar la música en un tema, abre el editor y usa VAG → AT9.",
            profile = "KVAG · IMA SSI · 44.1 kHz · estéreo",
            stored = "${files.size} ${tr("archivos")}",
            action = "＋  Seleccionar MP3",
            accent = 0xFFFFC857.toInt()
        ) { launchMp3Picker() }, top(12))
        page.addView(sectionTitle("BIBLIOTECA VAG MUSIC THEME"), top(22))
        page.addView(label(vagMusicThemeDir().absolutePath, 10, palette().muted), top(3))
        page.addView(actionButton("↻  Recargar archivos", false) { showMusicAudioConverter() }, top(7))
        if (files.isEmpty()) {
            page.addView(infoCard(
                "Todavía no hay música KVAG",
                "Selecciona una pista MP3. El resultado se guardará aquí y seguirá disponible para tus temas."
            ), top(8))
        } else {
            for (file in files) {
                val row = LinearLayout(this).apply {
                    orientation = LinearLayout.HORIZONTAL
                    gravity = Gravity.CENTER_VERTICAL
                    setPadding(dp(12), dp(8), dp(8), dp(8))
                    background = GradientDrawable().apply {
                        cornerRadius = dp(13).toFloat()
                        setColor(palette().card)
                        setStroke(dp(1), palette().stroke)
                    }
                }
                row.addView(label("♫  ${file.name}\n${file.length()} bytes · KVAG", 12, palette().text, true),
                    LinearLayout.LayoutParams(0, -2, 1f))
                row.addView(actionButton("Eliminar", false) {
                    dialogBuilder().setTitle("Eliminar KVAG")
                        .setMessage("¿Eliminar ${file.name}? Esta acción no modifica los temas que ya tengan su AT9.")
                        .setNegativeButton("Cancelar", null)
                        .setPositiveButton("Eliminar") { _, _ ->
                            if (file.delete()) {
                                toast("KVAG eliminado.")
                                showMusicAudioConverter()
                            } else toast("No se pudo eliminar el archivo.")
                        }.show()
                }, LinearLayout.LayoutParams(-2, dp(40)))
                page.addView(row, top(7))
            }
        }
        setContentView(wrap(page))
    }

    private fun showNavigationAudioConverter() {
        if (!ensureStorageLayout()) {
            toast("No se pudo preparar Theme Studio Files/VAG Files/VAG Navigation/.")
            return
        }
        val returnProject = activeProject
        currentPageKey = "audio_navigation"
        val files = vagNavigationDir().listFiles()?.filter {
            it.isFile && it.extension.equals("vag", true) &&
                runCatching { validateVagpInput(it) }.isSuccess
        }?.sortedByDescending { it.lastModified() } ?: emptyList()

        val page = basePage()
        addTopBar(page, "Sonidos de navegación")
        page.addView(actionButton("‹  Volver", false) {
            if (returnProject != null && isValidProject(returnProject)) openProject(returnProject) else showHome()
        }, top(8))
        page.addView(audioToolCard(
            icon = "⌁",
            eyebrow = "EFECTOS DEL SISTEMA",
            heading = "Convertidor VAGp",
            description = "Selecciona varios MP3 y conviértelos en archivos independientes para los sonidos de la interfaz. No genera KVAG ni ATRAC9.",
            profile = "VAGp · HEVAG · 48 kHz · estéreo",
            stored = "${files.size} ${tr("archivos")}",
            action = "＋  Seleccionar uno o varios MP3",
            accent = 0xFF58D6FF.toInt()
        ) { launchNavigationMp3Picker() }, top(12))
        page.addView(sectionTitle("DESTINOS DENTRO DEL TEMA"), top(20))
        val roles = listOf(
            "se_cursor.vag" to "Mover el cursor",
            "se_decide.vag" to "Aceptar / confirmar",
            "se_cancel.vag" to "Cancelar / regresar"
        )
        for ((fileName, role) in roles) {
            page.addView(infoCard(fileName, role), top(6))
        }
        page.addView(sectionTitle("BIBLIOTECA VAG NAVIGATION"), top(20))
        page.addView(label(vagNavigationDir().absolutePath, 10, palette().muted), top(3))
        page.addView(actionButton("↻  Recargar archivos", false) { showNavigationAudioConverter() }, top(7))
        if (files.isEmpty()) {
            page.addView(infoCard(
                "Todavía no hay sonidos VAGp",
                "Los MP3 convertidos aparecerán aquí. Después podrás asignarlos a Cursor, Confirmar o Cancelar desde el editor del tema."
            ), top(8))
        } else {
            for (file in files) {
                val row = LinearLayout(this).apply {
                    orientation = LinearLayout.HORIZONTAL
                    gravity = Gravity.CENTER_VERTICAL
                    setPadding(dp(12), dp(8), dp(8), dp(8))
                    background = GradientDrawable().apply {
                        cornerRadius = dp(13).toFloat()
                        setColor(palette().card)
                        setStroke(dp(1), palette().stroke)
                    }
                }
                row.addView(label("⌁  ${file.name}\n${file.length()} bytes · VAGp", 12, palette().text, true),
                    LinearLayout.LayoutParams(0, -2, 1f))
                row.addView(actionButton("Eliminar", false) {
                    dialogBuilder().setTitle("Eliminar VAGp")
                        .setMessage("¿Eliminar ${file.name}?")
                        .setNegativeButton("Cancelar", null)
                        .setPositiveButton("Eliminar") { _, _ ->
                            if (file.delete()) {
                                toast("VAGp eliminado.")
                                showNavigationAudioConverter()
                            } else toast("No se pudo eliminar el archivo.")
                        }.show()
                }, LinearLayout.LayoutParams(-2, dp(40)))
                page.addView(row, top(7))
            }
        }
        setContentView(wrap(page))
    }

    private fun showCreateDialog() {
        val input = EditText(this).apply {
            hint = tr("Ej. Metal Sonic Theme")
            inputType = InputType.TYPE_CLASS_TEXT or InputType.TYPE_TEXT_FLAG_CAP_SENTENCES
            setSingleLine(true)
        }
        dialogBuilder()
            .setTitle("Crear tema nuevo")
            .setMessage("La aplicación creará una carpeta con este nombre dentro de Download/Theme Studio Files/theme files/.")
            .setView(input)
            .setNegativeButton("Cancelar", null)
            .setPositiveButton("Crear") { _, _ -> createProject(input.text.toString()) }
            .show()
    }

    private fun createProject(rawName: String) {
        if (!hasStorageAccess()) {
            showPermissionOrHome()
            return
        }
        val name = rawName.trim().replace(Regex("\\s+"), " ")
        if (name.isEmpty() || name.length > 64 || name == "." || name == ".." ||
            !name.matches(Regex("[A-Za-z0-9 _.-]+")) || name.startsWith(".")) {
            toast("Usa de 1 a 64 caracteres: letras, números, espacios, guion, punto o guion bajo.")
            return
        }

        val base = projectsDir()
        if (!base.exists() && !base.mkdirs()) {
            toast("No se pudo crear Download/Theme Studio Files/theme files/.")
            return
        }
        val project = File(base, name)
        try {
            val canonicalBase = base.canonicalFile
            val canonicalProject = project.canonicalFile
            if (canonicalProject.parentFile != canonicalBase) {
                toast("Nombre de carpeta no válido.")
                return
            }
            if (project.exists()) {
                toast("Ya existe un proyecto llamado «$name». Abre ese proyecto o utiliza otro nombre.")
                return
            }
            val dirs = listOf(
                "sce_sys",
                "sound",
                "texture/background",
                "texture/function_icon",
                "texture/content_icon"
            )
            if (!project.mkdirs()) throw IllegalStateException("No se pudo crear la carpeta del tema.")
            for (relative in dirs) {
                val dir = File(project, relative)
                if (!dir.mkdirs() && !dir.isDirectory) throw IllegalStateException("No se pudo crear $relative")
            }

            File(project, "theme.xml").writeText(defaultThemeXml(name), Charsets.UTF_8)
            val now = Instant.now().toString()
            val defaultTitleId = "CUSA00000"
            val defaultContentId = suggestedContentId(defaultTitleId, name)
            val packageMetadata = JSONObject()
                .put("titleId", defaultTitleId)
                .put("contentId", defaultContentId)
                .put("provider", DEFAULT_PROVIDER)
                .put("title", name)
            val manifest = JSONObject()
                .put("format", "ps4-theme-studio-project")
                .put("schemaVersion", 3)
                .put("appVersion", APP_VERSION)
                .put("themeName", name)
                .put("createdUtc", now)
                .put("updatedUtc", now)
                .put("themeType", "static")
                .put("imports", JSONArray())
                .put("packageMetadata", packageMetadata)
                .put("editorAssets", JSONObject())
                .put("packageImages", JSONObject().put("iconMode", "pending").put("demoMode", "pending"))
            File(project, "project.json").writeText(manifest.toString(2), Charsets.UTF_8)

            // Generate a genuine PSF 1.1 metadata file when the native engine is available.
            val sfoResult = NativePkgEngine.generateParamSfo(
                project.absolutePath, name, defaultTitleId, defaultContentId, DEFAULT_PROVIDER
            )
            openProject(project)
            if (sfoResult.startsWith("OK|")) {
                toast("Proyecto creado. PARAM.SFO generado; puedes editar sus IDs y creador.")
            } else {
                toast("Proyecto creado. PARAM.SFO pendiente.")
            }
        } catch (e: Exception) {
            project.deleteRecursively()
            toast("No se pudo crear el proyecto: ${e.message}")
        }
    }

    private fun openProject(project: File) {
        if (!isValidProject(project)) {
            toast("La carpeta no contiene un proyecto PS4 Theme Studio válido.")
            showHome()
            return
        }
        activeProject = project
        currentPageKey = "editor:${project.absolutePath}"
        val manifest = readManifest(project)
        val name = manifest.optString("themeName", project.name)
        val page = basePage()
        addTopBar(page, name)
        page.addView(actionButton("‹  Mis temas", false) { showHome() }, top(8))
        page.addView(subtitle("Editor de temas · Previsualización estilo Modded Warfare"), top(4))

        // One continuous PS4 dashboard canvas, with the two preview modes switched from a toolbar.
        page.addView(ps4MenuPreview(project, previewMode), top(12))

        val modeBar = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER
        }
        modeBar.addView(actionButton("Vista de fondos", previewMode == "content") {
            previewMode = "content"
            openProject(project)
        }, LinearLayout.LayoutParams(0, dp(44), 1f).apply { rightMargin = dp(4) })
        modeBar.addView(actionButton("Vista de funciones", previewMode == "functions") {
            previewMode = "functions"
            openProject(project)
        }, LinearLayout.LayoutParams(0, dp(44), 1f).apply { leftMargin = dp(4) })
        page.addView(modeBar, top(8))

        page.addView(label(
            if (previewMode == "content")
                "Toca directamente un icono de aplicaciones para sustituir su imagen."
            else
                "Toca directamente un icono de funciones para sustituir su imagen.",
            12, palette().muted
        ), top(5))

        // Compact, collapsible editor sections keep the preview visible and reduce scrolling.
        val (backgroundPanel, backgroundBody) = collapsibleSection(
            "FONDOS", "Fondo principal y fondo de funciones", false
        )
        page.addView(backgroundPanel, top(10))

        // Controls analogous to the original desktop creator, adapted to a narrow touch screen.
        val backgroundControls = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(12), dp(10), dp(12), dp(10))
            background = GradientDrawable().apply {
                cornerRadius = dp(14).toFloat()
                setColor(palette().card)
                setStroke(dp(1), palette().stroke)
            }
        }
        val bgButtons = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        bgButtons.addView(actionButton("Cambiar fondo principal", false) {
            chooseThemeAsset(ThemeAssetTarget("background_home", "texture/background", "Fondo principal", "1920 × 1080 px", 1920, 1080, ImageFitMode.CENTER_CROP, fileName = "homescreen"))
        }, LinearLayout.LayoutParams(0, dp(44), 1f).apply { rightMargin = dp(4) })
        bgButtons.addView(actionButton("Cambiar fondo funciones", false) {
            chooseThemeAsset(ThemeAssetTarget("background_functions", "texture/background", "Fondo de funciones", "1920 × 1080 px", 1920, 1080, ImageFitMode.CENTER_CROP, fileName = "functionscreen"))
        }, LinearLayout.LayoutParams(0, dp(44), 1f).apply { leftMargin = dp(4) })
        backgroundControls.addView(bgButtons, top(5))
        backgroundBody.addView(label(
            "Los fondos principal y de funciones son opcionales. Para compilar un tema, solo necesitas configurar PIC1_PNG e ICON0_PNG.",
            11, palette().muted
        ), top(5))
        backgroundBody.addView(backgroundControls, top(5))

        // PS4 system colors are stored in theme.xml and travel unchanged into the GP4/PFS/PKG.
        val (colorsPanel, colorsBody) = collapsibleSection(
            "COLORES DEL TEMA", "Paleta del sistema, texto, enfoque y filtros de pantalla", false
        )
        page.addView(colorsPanel, top(8))
        val currentPalette = readThemeXmlTag(project, "themecolor", "0").toIntOrNull()?.coerceIn(0, 7) ?: 0
        colorsBody.addView(infoCard(
            "Color principal de PS4",
            "${currentPalette} · ${themePaletteNames[currentPalette]}"
        ), top(7))
        colorsBody.addView(actionButton("Cambiar color del sistema", false) {
            showThemePaletteDialog(project)
        }, top(5))
        for (option in themeColorOptions) {
            val value = readThemeXmlTag(project, option.tag, option.defaultValue)
            val parsed = runCatching { Color.parseColor(value) }.getOrDefault(Color.TRANSPARENT)
            val colorRow = LinearLayout(this).apply {
                orientation = LinearLayout.HORIZONTAL
                gravity = Gravity.CENTER_VERTICAL
                setPadding(dp(9), dp(8), dp(8), dp(8))
                background = GradientDrawable().apply {
                    cornerRadius = dp(12).toFloat()
                    setColor(palette().card)
                    setStroke(dp(1), palette().stroke)
                }
            }
            val swatch = View(this).apply {
                background = GradientDrawable().apply {
                    cornerRadius = dp(8).toFloat()
                    setColor(parsed)
                    setStroke(dp(1), palette().muted)
                }
            }
            colorRow.addView(swatch, LinearLayout.LayoutParams(dp(38), dp(38)).apply { rightMargin = dp(9) })
            val colorLabels = LinearLayout(this).apply {
                orientation = LinearLayout.VERTICAL
                layoutParams = LinearLayout.LayoutParams(0, -2, 1f)
            }
            colorLabels.addView(label(option.title, 12, palette().text, true))
            colorLabels.addView(label("$value · ${option.description}", 9, palette().muted), top(1))
            colorRow.addView(colorLabels)
            colorRow.addView(actionButton("Editar", false) {
                showThemeColorPicker(project, option)
            }, LinearLayout.LayoutParams(-2, dp(40)).apply { leftMargin = dp(5) })
            colorsBody.addView(colorRow, top(6))
        }
        colorsBody.addView(label(
            "Los seis campos de color usan ARGB (#AARRGGBB): AA controla la transparencia y RR/GG/BB los canales rojo, verde y azul. Los cambios se guardan en theme.xml y se incluyen al generar el tema.",
            10, palette().muted
        ), top(8))

        // Package-level PS4 metadata images: editable icon and demonstration banner.
        val (packagePanel, packageBody) = collapsibleSection(
            "IMÁGENES DEL TEMA", "Icono del tema y captura de demostración", false
        )
        page.addView(packagePanel, top(8))
        val packageImages = manifest.optJSONObject("packageImages") ?: JSONObject()
        val iconMode = packageImages.optString("iconMode", "pending")
        val demoMode = packageImages.optString("demoMode", "pending")
        val iconFile = File(project, "sce_sys/icon0.png")
        val demoFile = File(project, "sce_sys/pic1.png")

        packageBody.addView(infoCard(
            "Icono del tema · ICON0_PNG",
            if (iconMode == "custom" && iconFile.isFile)
                "Configurado · ${packageImages.optString("iconSourceName", "imagen seleccionada")} · ${iconFile.length()} bytes · 512 × 512 px"
            else
                "Pendiente · selecciona y encuadra una imagen para ICON0_PNG (512 × 512 px)."
        ), top(8))
        packageBody.addView(actionButton("Elegir imagen para ICON0_PNG", true) {
            confirmPackageImageSelection(PICK_THEME_ICON)
        }, top(5))

        packageBody.addView(infoCard(
            "Imagen de demostración · PIC1_PNG",
            if (demoMode == "custom" && demoFile.isFile)
                "Configurada · ${packageImages.optString("demoSourceName", "imagen seleccionada")} · ${demoFile.length()} bytes · 1920 × 1080 px"
            else
                "Pendiente · selecciona y encuadra una imagen para PIC1_PNG (1920 × 1080 px)."
        ), top(10))
        packageBody.addView(actionButton("Elegir imagen para PIC1_PNG", true) {
            confirmPackageImageSelection(PICK_DEMO_IMAGE)
        }, top(5))
        packageBody.addView(label(
            "Ambas imágenes son obligatorias para compilar. Se aceptan imágenes de cualquier tamaño, incluso pixel art: podrás ampliarlas, moverlas, acercarlas y elegir el recorte que se guardará. PIC1_PNG también actualiza texture/preview.png.",
            11, palette().muted
        ), top(6))

        // Prepared audio import plus optional native KVAG -> ATRAC9 conversion.
        val (audioPanel, audioBody) = collapsibleSection(
            "AUDIO DEL TEMA", "Música de inicio y sonidos de navegación", false
        )
        page.addView(audioPanel, top(8))
        val nativeAudioReady = NativeAudioEngine.isAvailable()
        val nativeVagReady = NativeVagEngine.isAvailable()
        audioBody.addView(label(
            buildString {
                append(if (nativeAudioReady) "Conversor VAG → AT9 disponible." else "Motor ATRAC9 no disponible.")
                append(if (nativeVagReady) " Conversor MP3 → KVAG disponible." else " Motor MP3 → KVAG no disponible.")
                append(" Los motores son independientes; ATRAC9 y PKG no se modifican al crear KVAG.")
            },
            11, if (nativeAudioReady && nativeVagReady) palette().accent else palette().muted
        ), top(5))
        for (target in soundAssetTargets) {
            val installed = File(project, "sound/${target.outputName}")
            val pendingText = if (target.isHomeMusic)
                "Pendiente · importa AT9 o convierte KVAG (.vag)"
            else
                "Pendiente · selecciona un archivo .${target.extension}"
            audioBody.addView(infoCard(
                "${tr(target.title)} · ${target.outputName}",
                if (installed.isFile) "Configurado · ${installed.length()} bytes" else pendingText
            ), top(8))
            val soundButtons = LinearLayout(this).apply {
                orientation = LinearLayout.HORIZONTAL
                gravity = Gravity.CENTER_VERTICAL
            }
            if (target.isHomeMusic) {
                soundButtons.addView(actionButton(
                    if (installed.isFile) "Cambiar AT9" else "Importar AT9",
                    true
                ) { launchSoundPicker(target) }, LinearLayout.LayoutParams(0, dp(46), 1f).apply { rightMargin = dp(4) })
                soundButtons.addView(actionButton("VAG → AT9", false) {
                    launchKvagPicker()
                }, LinearLayout.LayoutParams(0, dp(46), 1f).apply { leftMargin = dp(4) })
            } else {
                soundButtons.addView(actionButton(
                    if (installed.isFile) "Cambiar VAG" else "Elegir VAG",
                    true
                ) { launchSoundPicker(target) }, LinearLayout.LayoutParams(0, dp(46), 1f).apply { rightMargin = dp(5) })
            }
            audioBody.addView(soundButtons, top(5))
            if (target.isHomeMusic) {
                audioBody.addView(label(
                    "Para convertir MP3 a KVAG, abre Convertidores VAG desde el inicio. Después selecciona aquí el KVAG para convertirlo a AT9.",
                    10, palette().muted
                ), top(3))
            }
            if (installed.isFile) {
                audioBody.addView(actionButton("Quitar ${target.outputName}", false) {
                    confirmRemoveSoundAsset(project, target)
                }, top(4))
            }
        }
        audioBody.addView(label(
            "Música: KVAG/IMA SSI en VAG Music Theme → VAG → AT9 → bgm_home.at9. Navegación: VAGp/HEVAG desde VAG Navigation → se_cursor.vag, se_decide.vag y se_cancel.vag. Son formatos distintos y no se intercambian.",
            11, palette().muted
        ), top(8))

        val (resetPanel, resetBody) = collapsibleSection(
            "RESTABLECER RECURSOS", "Volver a los iconos y fondos originales", false
        )
        page.addView(resetPanel, top(8))
        val resetScroll = HorizontalScrollView(this).apply {
            isHorizontalScrollBarEnabled = false
            overScrollMode = View.OVER_SCROLL_NEVER
        }
        val resetRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        resetRow.addView(actionButton("Restablecer iconos de contenido", false) {
            clearThemeAssets(project, CONTENT_ASSET_KEYS)
        }, LinearLayout.LayoutParams(-2, dp(42)).apply { rightMargin = dp(6) })
        resetRow.addView(actionButton("Restablecer iconos de funciones", false) {
            clearThemeAssets(project, FUNCTION_ASSET_KEYS)
        }, LinearLayout.LayoutParams(-2, dp(42)).apply { rightMargin = dp(6) })
        resetRow.addView(actionButton("Restablecer fondo principal", false) {
            clearThemeAssets(project, listOf("background_home"))
        }, LinearLayout.LayoutParams(-2, dp(42)).apply { rightMargin = dp(6) })
        resetRow.addView(actionButton("Restablecer fondo funciones", false) {
            clearThemeAssets(project, listOf("background_functions"))
        }, LinearLayout.LayoutParams(-2, dp(42)))
        resetScroll.addView(resetRow)
        resetBody.addView(resetScroll, top(4))

        val (extraPanel, extraBody) = collapsibleSection(
            "FUNCIONES ADICIONALES", "Iconos de Comunidades y Eventos", false
        )
        page.addView(extraPanel, top(8))
        extraBody.addView(label("Comunidades y Eventos también tienen iconos propios en el formato PS4. Se editan aquí porque no aparecen en todas las variantes del menú.", 11, palette().muted), top(4))
        val extraFunctions = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        extraFunctions.addView(actionButton("Cambiar Comunidades", false) {
            themeAssetTargetFor("function_community")?.let { chooseThemeAsset(it) }
        }, LinearLayout.LayoutParams(0, dp(42), 1f).apply { rightMargin = dp(4) })
        extraFunctions.addView(actionButton("Cambiar Eventos", false) {
            themeAssetTargetFor("function_event")?.let { chooseThemeAsset(it) }
        }, LinearLayout.LayoutParams(0, dp(42), 1f).apply { leftMargin = dp(4) })
        extraBody.addView(extraFunctions, top(5))

        val (identityPanel, identityBody) = collapsibleSection(
            "IDENTIDAD DEL TEMA", "Title ID, Content ID, creador y PARAM.SFO", false
        )
        page.addView(identityPanel, top(8))
        val metadata = manifest.optJSONObject("packageMetadata") ?: JSONObject()
        val titleId = metadata.optString("titleId", "CUSA00000")
        val contentId = metadata.optString("contentId", suggestedContentId(titleId, name))
        val provider = metadata.optString("provider", DEFAULT_PROVIDER).ifBlank { DEFAULT_PROVIDER }
        val sfoFile = File(project, "sce_sys/param.sfo")
        identityBody.addView(infoCard(
            tr("Identificador y creador"),
            "${tr("Title ID")}: $titleId\n${tr("Content ID")}: $contentId\n${tr("Creador / Provider")}: $provider"
        ), top(8))
        identityBody.addView(actionButton("Editar ID y nombre del creador", true) { showThemeIdentityDialog(project) }, top(10))
        identityBody.addView(infoCard(
            "PARAM.SFO",
            if (sfoFile.isFile) "Generado · ${sfoFile.length()} bytes · sce_sys/param.sfo" else "Pendiente · todavía no existe el archivo binario"
        ), top(8))
        val (compilerPanel, compilerBody) = collapsibleSection(
            "COMPILADOR", "Generar PARAM.SFO, GP4 opcional o PKG", false
        )
        page.addView(compilerPanel, top(8))
        compilerBody.addView(label("Genera los metadatos, el manifiesto GP4 o el paquete PKG del tema.", 11, palette().muted), top(4))
        compilerBody.addView(actionButton("1 · Generar PARAM.SFO", false) {
            val result = regenerateParamSfo(project, showToast = false)
            if (result.startsWith("OK|")) {
                toast("PARAM.SFO generado correctamente.")
                openProject(project)
            } else {
                toast("No se pudo generar PARAM.SFO: ${result.removePrefix("ERROR|")}")
            }
        }, top(8))
        compilerBody.addView(actionButton("2 · Generar GP4 (opcional)", false) {
            generateGp4ForProject(project)
        }, top(7))
        compilerBody.addView(actionButton("3 · Generar PKG", true) {
            buildPkgCandidateForProject(project)
        }, top(7))
        compilerBody.addView(label("Generar GP4 guarda el archivo .gp4 en GP4 Theme Files. Generar PKG construye el GP4 internamente y no conserva ese manifiesto por separado.", 10, palette().muted), top(6))

        val (filesPanel, filesBody) = collapsibleSection(
            "ARCHIVOS DEL PROYECTO", "Ubicación y estructura interna del tema", false
        )
        page.addView(filesPanel, top(8))
        filesBody.addView(infoCard("Carpeta del tema", project.absolutePath), top(5))
        filesBody.addView(actionButton("Ver estructura guardada", false) {
            dialogBuilder().setTitle("Archivos del proyecto").setMessage(treeText(project)).setPositiveButton("Cerrar", null).show()
        }, top(6))
        filesBody.addView(label("Los cambios se guardan dentro del tema seleccionado y permanecen disponibles sin internet. Esta vista es una recreación visual, no una emulación del firmware.", 11, palette().muted), top(8))
        setContentView(wrap(page))
    }

    /** Removes selected imported resources and updates project.json without touching other files. */
    private fun clearThemeAssets(project: File, keys: List<String>) {
        val manifest = readManifest(project)
        val assets = manifest.optJSONObject("editorAssets") ?: JSONObject()
        for (key in keys) {
            val entry = assets.optJSONObject(key)
            val relatives = listOf(
                entry?.optString("path", "") ?: "",
                entry?.optString("alternatePath", "") ?: ""
            )
            for (relative in relatives.filter { it.isNotBlank() }) {
                runCatching {
                    val base = project.canonicalFile
                    val file = File(project, relative).canonicalFile
                    if (file.path.startsWith(base.path + File.separator)) file.delete()
                }
            }
            assets.remove(key)
        }
        manifest.put("editorAssets", assets)
        manifest.put("updatedUtc", Instant.now().toString())
        File(project, "project.json").writeText(manifest.toString(2), Charsets.UTF_8)
        openProject(project)
        toast("Recursos seleccionados restablecidos.")
    }

    /** Single dashboard-like canvas using the real PS4 theme slot names and the supplied menu reference. */
    private fun ps4MenuPreview(project: File, mode: String): FrameLayout {
        val width = resources.displayMetrics.widthPixels - dp(40)
        val height = (width * 9f / 16f).toInt().coerceAtLeast(dp(176))
        val frame = FrameLayout(this).apply {
            background = GradientDrawable(GradientDrawable.Orientation.TL_BR,
                intArrayOf(0xFF0A2E78.toInt(), 0xFF061B50.toInt(), 0xFF07142C.toInt())).apply { cornerRadius = dp(10).toFloat() }
            clipToOutline = true
        }
        val backgroundKey = if (mode == "content") "background_home" else "background_functions"
        val bg = resolveThemeAsset(project, backgroundKey)
        val backgroundBitmap = if (bg?.isFile == true) decodePreviewImage(bg, 1600, 900)
            else decodeBundledPreview(if (mode == "content") "Form1_backgroundGroupBox.BackgroundImage.png" else "Form1_functionGroupBox.BackgroundImage.png")
        if (backgroundBitmap != null) {
            frame.addView(ImageView(this).apply {
                scaleType = ImageView.ScaleType.CENTER_CROP
                setImageBitmap(backgroundBitmap)
                contentDescription = tr(if (mode == "content") "Fondo principal" else "Fondo de funciones")
            }, FrameLayout.LayoutParams(-1, -1))
        }
        frame.addView(View(this).apply { setBackgroundColor(Color.argb(72, 0, 5, 24)) }, FrameLayout.LayoutParams(-1, -1))

        // Function row visible on the supplied PS4 dashboard image. Store and Profile are fixed system items;
        // the nine function_icon files are separate, editable slots.
        if (mode == "content") {
            val overlay = LinearLayout(this).apply {
                orientation = LinearLayout.VERTICAL
                setPadding(dp(7), dp(5), dp(7), dp(4))
            }
            val functionRail = HorizontalScrollView(this).apply {
                isHorizontalScrollBarEnabled = false
                isFillViewport = true
                overScrollMode = View.OVER_SCROLL_NEVER
            }
            val rail = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER_VERTICAL }
            rail.addView(fixedFunctionItem("PlayStation Store", "03_imagenes_con_nombre_original/Form1_pictureBox7.Image.png", true),
                LinearLayout.LayoutParams(0, dp(28), 1f))
            for (item in visibleFunctionItems()) {
                rail.addView(functionPreviewItem(project, item.first, item.second, true, false),
                    LinearLayout.LayoutParams(0, dp(28), 1f))
                if (item.third == "function_party") {
                    rail.addView(fixedFunctionItem("Perfil", "03_imagenes_con_nombre_original/Form1_pictureBox17.Image.png", true),
                        LinearLayout.LayoutParams(0, dp(28), 1f))
                }
            }
            functionRail.addView(rail, FrameLayout.LayoutParams(-1, -1))
            overlay.addView(functionRail, LinearLayout.LayoutParams(-1, dp(28)))

            val contentRail = HorizontalScrollView(this).apply {
                isHorizontalScrollBarEnabled = false
                overScrollMode = View.OVER_SCROLL_NEVER
            }
            val icons = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER_VERTICAL }
            for ((glyph, title, key) in contentPreviewItems()) {
                icons.addView(previewTile(project, key, title, glyph, key == "content_browser", false),
                    LinearLayout.LayoutParams(dp(61), dp(91)).apply { rightMargin = dp(4) })
            }
            contentRail.addView(icons)
            overlay.addView(View(this), LinearLayout.LayoutParams(1, 0, 1f))
            overlay.addView(contentRail, LinearLayout.LayoutParams(-1, dp(95)))
            overlay.addView(label("Área de contenido · iconos PS4", 8, Color.WHITE, true), top(1))
            frame.addView(overlay, FrameLayout.LayoutParams(-1, -1))
        } else {
            // Function Preview follows the supplied PS4 screenshot: a centered XMB row, one enlarged
            // selected icon with its title, and the X/O hint strip at the bottom.
            val rail = HorizontalScrollView(this).apply {
                isHorizontalScrollBarEnabled = false
                isFillViewport = true
                overScrollMode = View.OVER_SCROLL_NEVER
                clipToPadding = false
                setPadding(dp(5), 0, dp(5), 0)
            }
            val items = LinearLayout(this).apply {
                orientation = LinearLayout.HORIZONTAL
                gravity = Gravity.CENTER_VERTICAL
            }
            // Nueve posiciones, exactamente en el orden de la referencia: Store, cuatro funciones,
            // Perfil, Trofeos, Ajustes y Alimentación. Ajustes permanece seleccionado.
            items.addView(fixedFunctionItem("PlayStation Store", "03_imagenes_con_nombre_original/Form1_pictureBox7.Image.png", false),
                LinearLayout.LayoutParams(0, dp(62), 1f))
            visibleFunctionItems().forEach { (_, title, key) ->
                val selected = key == "function_setting"
                items.addView(functionPreviewItem(project, key, title, false, selected),
                    LinearLayout.LayoutParams(0, dp(62), 1f))
                if (key == "function_party") {
                    items.addView(fixedFunctionItem("Perfil", "03_imagenes_con_nombre_original/Form1_pictureBox17.Image.png", false),
                        LinearLayout.LayoutParams(0, dp(62), 1f))
                }
            }
            rail.addView(items, FrameLayout.LayoutParams(-1, -1))
            frame.addView(rail, FrameLayout.LayoutParams(-1, dp(64)).apply {
                gravity = Gravity.TOP
                topMargin = (height * 0.57f).toInt()
            })

            val prompt = LinearLayout(this).apply {
                orientation = LinearLayout.HORIZONTAL
                gravity = Gravity.CENTER_VERTICAL
                setPadding(dp(7), 0, dp(7), 0)
                setBackgroundColor(0xCC05070D.toInt())
                addView(label("✕  Aceptar", 8, 0xFFE3E8F2.toInt(), true), LinearLayout.LayoutParams(0, -1, 1f))
                addView(label("◯  Atrás", 8, 0xFFE3E8F2.toInt(), true))
            }
            frame.addView(prompt, FrameLayout.LayoutParams(-1, dp(18), Gravity.BOTTOM))
        }
        frame.layoutParams = LinearLayout.LayoutParams(-1, height)
        return frame
    }

    /** The seven function icons visible in the supplied screenshot; Community/Event remain editable below. */
    private fun visibleFunctionItems(): List<Triple<String, String, String>> = listOf(
        Triple("notification", "Notificaciones", "function_notification"),
        Triple("friend", "Amigos", "function_friend"),
        Triple("message", "Mensajes", "function_message"),
        Triple("party", "Party", "function_party"),
        Triple("trophy", "Trofeos", "function_trophy"),
        Triple("setting", "Ajustes", "function_setting"),
        Triple("power", "Alimentación", "function_power")
    )

    private fun contentPreviewItems(): List<Triple<String, String, String>> = listOf(
        Triple("browser", "Navegador", "content_browser"),
        Triple("disc", "Disco · 2 capas", "content_disc"),
        Triple("folder", "Carpeta", "content_folder"),
        Triple("gallery", "Galería", "content_gallery"),
        Triple("library", "Biblioteca", "content_library"),
        Triple("live", "Live from PS", "content_livefromps"),
        Triple("share", "Share Play", "content_shareplay"),
        Triple("tv", "TV y vídeo", "content_tvvideo"),
        Triple("music", "Música USB", "content_usbmusic")
    )

    private fun functionPreviewItem(project: File, key: String, title: String, compact: Boolean, selected: Boolean): LinearLayout {
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER
            setPadding(dp(1), dp(1), dp(1), dp(1))
            isClickable = !compact
            isFocusable = !compact
            if (!compact) setOnClickListener { themeAssetTargetFor(key)?.let { chooseThemeAsset(it) } }
            contentDescription = tr("Cambiar imagen: $title")
        }
        val size = when { compact -> dp(15); selected -> dp(36); else -> dp(25) }
        val image = ImageView(this).apply {
            scaleType = ImageView.ScaleType.FIT_CENTER
            val file = resolveThemeAsset(project, key)
            val bitmap = if (file?.isFile == true) decodePreviewImage(file, 128, 128)
                else bundledIconFor(key)?.let { decodeBundledPreview(it) }
            if (bitmap != null) setImageBitmap(bitmap)
            else setImageDrawable(null)
            alpha = if (selected) 1f else 0.82f
        }
        root.addView(image, LinearLayout.LayoutParams(size, size))
        if (selected && !compact) {
            root.addView(label(title, 8, Color.WHITE, true).apply {
                gravity = Gravity.CENTER
                maxLines = 1
            }, top(1))
        }
        return root
    }

    /** PlayStation Store and Profile are shown for visual context, but are not custom-theme icon slots. */
    private fun fixedFunctionItem(title: String, assetName: String, compact: Boolean): LinearLayout {
        val root = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; gravity = Gravity.CENTER; contentDescription = tr(title) }
        val size = if (compact) dp(15) else dp(21)
        val bitmap = decodeBundledPreview(assetName)
        if (bitmap != null) {
            root.addView(ImageView(this).apply { scaleType = ImageView.ScaleType.FIT_CENTER; setImageBitmap(bitmap) },
                LinearLayout.LayoutParams(size, size))
        } else {
            root.addView(label(if (title.contains("Store")) "▣" else "●", if (compact) 12 else 16, Color.WHITE, true),
                LinearLayout.LayoutParams(size, size))
        }
        return root
    }

    private fun previewTile(
        project: File,
        assetKey: String,
        caption: String,
        glyph: String,
        focused: Boolean,
        compact: Boolean
    ): LinearLayout {
        val tile = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER
            setPadding(if (compact) dp(1) else dp(3), dp(2), if (compact) dp(1) else dp(3), dp(2))
            background = GradientDrawable().apply {
                cornerRadius = dp(if (compact) 3 else 5).toFloat()
                setColor(if (focused) 0x995B87C8.toInt() else 0x44313C52)
                if (focused) setStroke(dp(1), 0xFFFFFFFF.toInt())
            }
            isClickable = true
            isFocusable = true
            setOnClickListener {
                if (assetKey == "content_disc") showDiscAssetChoice()
                else themeAssetTargetFor(assetKey)?.let { chooseThemeAsset(it) }
            }
            contentDescription = if (assetKey == "content_disc") tr("Cambiar icono y capa del disco")
                else "${tr("Cambiar imagen: ")}${tr(caption)}"
        }
        val iconBox = FrameLayout(this).apply {
            background = GradientDrawable().apply {
                cornerRadius = dp(if (compact) 3 else 5).toFloat()
                setColor(if (focused) 0xFF2254A0.toInt() else 0xFF263D62.toInt())
            }
        }
        val file = resolveThemeAsset(project, assetKey)
        val bundledIconName = bundledIconFor(assetKey)
        val iconBitmap = if (file?.isFile == true) decodePreviewImage(file, 256, 256) else bundledIconName?.let { decodeBundledPreview(it) }
        if (iconBitmap != null) {
            iconBox.addView(ImageView(this).apply {
                scaleType = ImageView.ScaleType.FIT_CENTER
                setImageBitmap(iconBitmap)
                contentDescription = tr(caption)
            }, FrameLayout.LayoutParams(-1, -1))
        } else {
            iconBox.addView(label(glyph.take(1).uppercase(Locale.ROOT), 18, Color.WHITE, true).apply { gravity = Gravity.CENTER },
                FrameLayout.LayoutParams(-1, -1))
        }
        val iconSize = if (compact) dp(22) else dp(if (focused) 43 else 34)
        tile.addView(iconBox, LinearLayout.LayoutParams(iconSize, iconSize))
        tile.addView(label(caption, if (compact) 6 else 7, Color.WHITE, true).apply { gravity = Gravity.CENTER; maxLines = 1 }, top(2))
        return tile
    }

    /** Both files form the PS4 optical-disc icon family; they are not separate apps. */
    private fun showDiscAssetChoice() {
        val options = arrayOf("Icono del disco (disc.png)", "Capa sobre el disco (discoverlay.png)")
        dialogBuilder()
            .setTitle("Personalizar icono del disco")
            .setItems(options) { _, which ->
                val key = if (which == 0) "content_disc" else "content_discoverlay"
                themeAssetTargetFor(key)?.let { chooseThemeAsset(it) }
            }
            .setNegativeButton("Cancelar", null)
            .show()
    }

    private fun themeAssetTargetFor(key: String): ThemeAssetTarget? = when (key) {
        "background_home" -> ThemeAssetTarget(key, "texture/background", "Fondo principal", "1920 × 1080 px", 1920, 1080, ImageFitMode.CENTER_CROP, fileName = "homescreen")
        "background_functions" -> ThemeAssetTarget(key, "texture/background", "Fondo de funciones", "1920 × 1080 px", 1920, 1080, ImageFitMode.CENTER_CROP, fileName = "functionscreen")
        "content_browser" -> ThemeAssetTarget(key, "texture/content_icon", "Navegador", "512 × 512 px + variante 660 × 660 px", 512, 512, create660Variant = true, fileName = "browser")
        "content_disc" -> ThemeAssetTarget(key, "texture/content_icon", "Disco", "512 × 512 px + variante 660 × 660 px", 512, 512, create660Variant = true, fileName = "disc")
        "content_discoverlay" -> ThemeAssetTarget(key, "texture/content_icon", "Capa del disco", "512 × 512 px + variante 660 × 660 px", 512, 512, create660Variant = true, fileName = "discoverlay")
        "content_folder" -> ThemeAssetTarget(key, "texture/content_icon", "Carpeta", "512 × 512 px + variante 660 × 660 px", 512, 512, create660Variant = true, fileName = "folder")
        "content_gallery" -> ThemeAssetTarget(key, "texture/content_icon", "Galería", "512 × 512 px + variante 660 × 660 px", 512, 512, create660Variant = true, fileName = "gallery")
        "content_library" -> ThemeAssetTarget(key, "texture/content_icon", "Biblioteca", "512 × 512 px + variante 660 × 660 px", 512, 512, create660Variant = true, fileName = "library")
        "content_livefromps" -> ThemeAssetTarget(key, "texture/content_icon", "Live from PlayStation", "512 × 512 px + variante 660 × 660 px", 512, 512, create660Variant = true, fileName = "livefromps")
        "content_shareplay" -> ThemeAssetTarget(key, "texture/content_icon", "Share Play", "512 × 512 px + variante 660 × 660 px", 512, 512, create660Variant = true, fileName = "shareplay")
        "content_tvvideo" -> ThemeAssetTarget(key, "texture/content_icon", "TV y vídeo", "512 × 512 px + variante 660 × 660 px", 512, 512, create660Variant = true, fileName = "tvvideo")
        "content_usbmusic" -> ThemeAssetTarget(key, "texture/content_icon", "Música USB", "512 × 512 px + variante 660 × 660 px", 512, 512, create660Variant = true, fileName = "usbmusic")
        "function_notification" -> ThemeAssetTarget(key, "texture/function_icon", "Notificaciones", "128 × 128 px + variante _glow 152 × 152 px", 128, 128, fileName = "notification", alternateSuffix = "_glow", alternateWidth = 152, alternateHeight = 152)
        "function_community" -> ThemeAssetTarget(key, "texture/function_icon", "Comunidades", "128 × 128 px + variante _glow 152 × 152 px", 128, 128, fileName = "community", alternateSuffix = "_glow", alternateWidth = 152, alternateHeight = 152)
        "function_friend" -> ThemeAssetTarget(key, "texture/function_icon", "Amigos", "128 × 128 px + variante _glow 152 × 152 px", 128, 128, fileName = "friend", alternateSuffix = "_glow", alternateWidth = 152, alternateHeight = 152)
        "function_event" -> ThemeAssetTarget(key, "texture/function_icon", "Eventos", "128 × 128 px + variante _glow 152 × 152 px", 128, 128, fileName = "event", alternateSuffix = "_glow", alternateWidth = 152, alternateHeight = 152)
        "function_message" -> ThemeAssetTarget(key, "texture/function_icon", "Mensajes", "128 × 128 px + variante _glow 152 × 152 px", 128, 128, fileName = "message", alternateSuffix = "_glow", alternateWidth = 152, alternateHeight = 152)
        "function_party" -> ThemeAssetTarget(key, "texture/function_icon", "Party", "128 × 128 px + variante _glow 152 × 152 px", 128, 128, fileName = "party", alternateSuffix = "_glow", alternateWidth = 152, alternateHeight = 152)
        "function_trophy" -> ThemeAssetTarget(key, "texture/function_icon", "Trofeos", "128 × 128 px + variante _glow 152 × 152 px", 128, 128, fileName = "trophy", alternateSuffix = "_glow", alternateWidth = 152, alternateHeight = 152)
        "function_setting" -> ThemeAssetTarget(key, "texture/function_icon", "Ajustes", "128 × 128 px + variante _glow 152 × 152 px", 128, 128, fileName = "setting", alternateSuffix = "_glow", alternateWidth = 152, alternateHeight = 152)
        "function_power" -> ThemeAssetTarget(key, "texture/function_icon", "Alimentación", "128 × 128 px + variante _glow 152 × 152 px", 128, 128, fileName = "power", alternateSuffix = "_glow", alternateWidth = 152, alternateHeight = 152)
        else -> null
    }

    private fun bundledIconFor(key: String): String? = when (key) {
        "content_browser" -> "01_iconos_funcion_128/imageList1_00.png"
        "content_disc" -> "01_iconos_funcion_128/imageList1_01.png"
        "content_gallery" -> "01_iconos_funcion_128/imageList1_02.png"
        "content_library" -> "01_iconos_funcion_128/imageList1_03.png"
        "content_livefromps" -> "01_iconos_funcion_128/imageList1_04.png"
        "content_usbmusic" -> "01_iconos_funcion_128/imageList1_05.png"
        "content_discoverlay" -> "01_iconos_funcion_128/imageList1_06.png"
        "content_folder" -> "01_iconos_funcion_128/imageList1_07.png"
        "content_shareplay" -> "01_iconos_funcion_128/imageList1_08.png"
        "content_tvvideo" -> "01_iconos_funcion_128/imageList1_09.png"
        "function_notification" -> "02_iconos_menu_100/imageList3_00.png"
        "function_community" -> "02_iconos_menu_100/imageList3_01.png"
        "function_friend" -> "02_iconos_menu_100/imageList3_02.png"
        "function_event" -> "02_iconos_menu_100/imageList3_03.png"
        "function_message" -> "02_iconos_menu_100/imageList3_04.png"
        "function_party" -> "02_iconos_menu_100/imageList3_05.png"
        "function_trophy" -> "02_iconos_menu_100/imageList3_06.png"
        "function_setting" -> "02_iconos_menu_100/imageList3_07.png"
        "function_power" -> "02_iconos_menu_100/imageList3_08.png"
        else -> null
    }

    /** Original visual assets recovered from PS4 Theme Creator v1.3 (Modded Warfare). */
    private fun decodeBundledPreview(assetName: String): Bitmap? = try {
        // Callers use both bare recovered filenames and already-qualified asset paths.
        // Normalize to one prefix so the original Modded Warfare artwork always resolves.
        val normalized = assetName.replace(Regex("^(original_creator/)+"), "")
        assets.open("original_creator/$normalized").use { BitmapFactory.decodeStream(it) }
    } catch (_: Exception) { null }

    /** Opens Android's image-only Photo Picker; no document browser or all-files grant is used for selection. */
    private fun launchImagePicker(requestCode: Int) {
        val pickerIntent = if (Build.VERSION.SDK_INT >= 33) {
            Intent(MediaStore.ACTION_PICK_IMAGES).apply {
                type = "image/*"
            }
        } else {
            // Android 11/12 fallback: system content chooser constrained strictly to images.
            Intent(Intent.ACTION_GET_CONTENT).apply {
                addCategory(Intent.CATEGORY_OPENABLE)
                type = "image/*"
            }
        }
        try {
            startActivityForResult(pickerIntent, requestCode)
        } catch (_: Exception) {
            val fallback = Intent(Intent.ACTION_GET_CONTENT).apply {
                addCategory(Intent.CATEGORY_OPENABLE)
                type = "image/*"
            }
            startActivityForResult(fallback, requestCode)
        }
    }

    private fun chooseThemeAsset(target: ThemeAssetTarget) {
        if (activeProject == null) return
        pendingAssetTarget = target
        launchImagePicker(PICK_THEME_ASSET)
    }

    /** Copies only the selected image and enforces the import limit before decoding. */
    private fun copySelectedImage(uri: Uri, destination: File): Long {
        var total = 0L
        val input = contentResolver.openInputStream(uri)
            ?: throw IllegalStateException("No se pudo abrir la imagen seleccionada.")
        input.use { source ->
            FileOutputStream(destination).use { output ->
                val buffer = ByteArray(64 * 1024)
                while (true) {
                    val count = source.read(buffer)
                    if (count < 0) break
                    total += count
                    if (total > MAX_IMPORT_BYTES) {
                        throw IllegalStateException("La imagen supera el límite de 100 MiB.")
                    }
                    output.write(buffer, 0, count)
                }
                output.fd.sync()
            }
        }
        if (total <= 0L) throw IllegalStateException("La imagen seleccionada está vacía.")
        return total
    }

    /** Decode with sampling so large gallery photos do not exhaust the phone's RAM. */
    private fun decodeGalleryBitmap(file: File, targetWidth: Int, targetHeight: Int): DecodedGalleryImage {
        require(targetWidth > 0 && targetHeight > 0) { "El tamaño de salida de la imagen no es válido." }
        if (!file.isFile || file.length() <= 0L) throw IllegalStateException("El archivo de imagen no existe o está vacío.")
        val bounds = BitmapFactory.Options().apply { inJustDecodeBounds = true }
        BitmapFactory.decodeFile(file.absolutePath, bounds)
        if (bounds.outWidth <= 0 || bounds.outHeight <= 0) throw IllegalStateException("El archivo seleccionado no contiene una imagen válida o usa un formato no compatible.")

        val originalWidth = bounds.outWidth
        val originalHeight = bounds.outHeight
        // Sample against the dimensions of the actual crop, not the longest source edge.
        // This keeps very wide/tall images detailed enough after the unused edges are removed.
        val targetAspect = targetWidth.toFloat() / targetHeight.toFloat()
        val cropWidth: Float
        val cropHeight: Float
        if (originalWidth.toFloat() / originalHeight.toFloat() > targetAspect) {
            cropHeight = originalHeight.toFloat()
            cropWidth = cropHeight * targetAspect
        } else {
            cropWidth = originalWidth.toFloat()
            cropHeight = cropWidth / targetAspect
        }
        var sample = 1
        // Keep enough detail for the target crop where possible, but also cap the
        // decoded full image. Very wide/tall panoramas otherwise bypass crop-based
        // sampling and can allocate hundreds of MiB before the user can crop them.
        val maxDecodedPixels = 12_000_000L
        while (cropWidth / (sample.toDouble() * 2.0) >= targetWidth &&
            cropHeight / (sample.toDouble() * 2.0) >= targetHeight) sample *= 2
        while ((originalWidth.toLong() / sample) * (originalHeight.toLong() / sample) > maxDecodedPixels) {
            if (sample > (1 shl 29)) throw IllegalStateException("La resolución de la imagen es demasiado grande para este dispositivo.")
            sample *= 2
        }

        val decoded = BitmapFactory.decodeFile(file.absolutePath, BitmapFactory.Options().apply {
            inSampleSize = sample
            inPreferredConfig = Bitmap.Config.ARGB_8888
        }) ?: throw IllegalStateException("Android no pudo decodificar la imagen.")
        return DecodedGalleryImage(decoded, originalWidth, originalHeight)
    }

    /** Shows a visual crop frame shared by app wallpaper and all PS4 theme image resources. */
    private fun showImageCropDialog(
        source: Bitmap,
        targetWidth: Int,
        targetHeight: Int,
        title: String,
        onCancel: () -> Unit = {},
        preservePixelArt: Boolean = false,
        onApply: (Bitmap, Boolean) -> Unit
    ) {
        val aspect = targetWidth.toFloat() / targetHeight.toFloat()
        val availableWidthDp = (resources.displayMetrics.widthPixels / resources.displayMetrics.density).toInt() - 72
        val isPhonePreview = aspect < 1f
        // Portrait app wallpaper uses a compact phone-shaped viewport that fits on screen.
        // Landscape PS4 assets retain a wide 16:9-style display preview.
        val previewWidth = if (isPhonePreview) {
            val availableHeightDp = (resources.displayMetrics.heightPixels / resources.displayMetrics.density).toInt()
            val previewHeight = (availableHeightDp * 0.43f).toInt().coerceIn(300, 430)
            (previewHeight * aspect).toInt().coerceAtLeast(140)
        } else {
            minOf(320, availableWidthDp).coerceAtLeast(220)
        }
        val viewport = ImageCropViewport(this, source, aspect, preservePixelArt).apply {
            layoutParams = LinearLayout.LayoutParams(dp(previewWidth), LinearLayout.LayoutParams.WRAP_CONTENT).apply {
                if (isPhonePreview) gravity = android.view.Gravity.CENTER_HORIZONTAL
            }
            contentDescription = if (isPhonePreview) {
                "${tr("Vista previa vertical de teléfono")} ${targetWidth} × ${targetHeight}. ${tr("Arrastra para mover y pellizca para acercar o alejar.")}"
            } else {
                "${tr("Vista previa horizontal de pantalla PS4")} ${targetWidth} × ${targetHeight}. ${tr("Arrastra para mover y pellizca para acercar o alejar.")}"
            }
        }
        val hint = TextView(this).apply {
            text = tr("Arrastra la imagen para cambiar la posición. Pellizca con dos dedos para acercar o alejar. Todo lo que queda dentro del marco se conservará.") +
                "\n" + tr("El modo pixel art ajusta el recorte a la cuadrícula de píxeles y amplía cada píxel en bloques uniformes, sin interpolación.")
            setTextColor(palette().muted); textSize = 12f
        }
        val autoPixelArt = preservePixelArt || (
            source.width <= targetWidth && source.height <= targetHeight &&
                maxOf(source.width, source.height) <= 1024
            )
        val pixelArtToggle = CheckBox(this).apply {
            text = tr("Pixel art: duplicar píxeles (escala entera)")
            isChecked = autoPixelArt
            setTextColor(palette().text)
            buttonTintList = ColorStateList.valueOf(palette().accent)
        }
        viewport.setPixelArtMode(autoPixelArt)
        pixelArtToggle.setOnCheckedChangeListener { _, checked -> viewport.setPixelArtMode(checked) }
        val zoomLabel = TextView(this).apply { text = tr("Zoom"); setTextColor(palette().text) }
        val zoomBar = SeekBar(this).apply {
            max = 100
            progress = 0
            progressTintList = ColorStateList.valueOf(palette().accent)
            thumbTintList = ColorStateList.valueOf(palette().accent)
            progressBackgroundTintList = ColorStateList.valueOf(palette().stroke)
        }
        zoomBar.setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
            override fun onProgressChanged(seekBar: SeekBar?, progress: Int, fromUser: Boolean) { if (fromUser) viewport.setZoomFromSlider(progress) }
            override fun onStartTrackingTouch(seekBar: SeekBar?) {}
            override fun onStopTrackingTouch(seekBar: SeekBar?) {}
        })
        val panel = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(14), dp(12), dp(14), dp(10))
            background = GradientDrawable().apply {
                cornerRadius = dp(14).toFloat()
                setColor(palette().card)
                setStroke(dp(1), palette().stroke)
            }
            addView(viewport)
            addView(hint)
            addView(pixelArtToggle)
            addView(zoomLabel)
            addView(zoomBar)
        }
        dialogBuilder()
            .setTitle(title)
            .setView(panel)
            .setNegativeButton("Cancelar") { _, _ -> onCancel() }
            .setNeutralButton("Restablecer") { _, _ -> viewport.centerImage(); zoomBar.progress = 0 }
            .setPositiveButton("Usar este recorte") { _, _ ->
                var output: Bitmap? = null
                try {
                    val crop = viewport.cropRect()
                    val left = kotlin.math.floor(crop.left).toInt().coerceIn(0, source.width - 1)
                    val top = kotlin.math.floor(crop.top).toInt().coerceIn(0, source.height - 1)
                    val right = kotlin.math.ceil(crop.right).toInt().coerceIn(left + 1, source.width)
                    val bottom = kotlin.math.ceil(crop.bottom).toInt().coerceIn(top + 1, source.height)
                    val pixelArtEnabled = pixelArtToggle.isChecked
                    val pixelArtResult = if (pixelArtEnabled) {
                        renderPixelPerfectCrop(source, crop, targetWidth, targetHeight)
                    } else null
                    output = pixelArtResult?.bitmap ?: run {
                        val raw = Bitmap.createBitmap(source, left, top, right - left, bottom - top)
                        try {
                            Bitmap.createScaledBitmap(raw, targetWidth, targetHeight, true)
                                ?: throw IllegalStateException("Android no pudo generar la imagen recortada.")
                        } finally {
                            if (raw !== source && !raw.isRecycled) raw.recycle()
                        }
                    }
                    val resultBitmap = output ?: throw IllegalStateException("No se generó la imagen recortada.")
                    onApply(resultBitmap, pixelArtEnabled)
                    output = null // Ownership passes to the caller, which saves and recycles it.
                    if (pixelArtResult != null) {
                        val scaleMessage = if (pixelArtResult.multiplier >= 1) {
                            "${tr("Escala pixel art:")} ×${pixelArtResult.multiplier} (${pixelArtResult.sourceCropWidth} × ${pixelArtResult.sourceCropHeight} → ${targetWidth} × ${targetHeight})"
                        } else {
                            "${tr("Ajuste pixel art por vecino más cercano:")} (${pixelArtResult.sourceCropWidth} × ${pixelArtResult.sourceCropHeight} → ${targetWidth} × ${targetHeight})"
                        }
                        toast(scaleMessage)
                    }
                } catch (e: OutOfMemoryError) {
                    output?.takeUnless { it.isRecycled }?.recycle()
                    toast("No hay memoria suficiente para procesar esta imagen. Prueba con una imagen más pequeña.")
                } catch (e: Exception) {
                    output?.takeUnless { it.isRecycled }?.recycle()
                    toast("No se pudo procesar el recorte: ${e.message ?: "error de imagen"}")
                }
            }
            .setOnCancelListener { onCancel() }
            .show()
    }

    /**
     * Enlarge low-resolution pixel art by an integer multiplier. Each source pixel is
     * rendered as a uniform N×N block and centered in the exact PS4 slot.
     * Rendering is done directly into the final-size bitmap to avoid huge intermediates.
     */
    private fun renderPixelPerfectCrop(
        source: Bitmap,
        selected: RectF,
        targetWidth: Int,
        targetHeight: Int
    ): PixelArtRenderResult {
        require(source.width > 0 && source.height > 0 && targetWidth > 0 && targetHeight > 0)
        val selectionLeft = kotlin.math.floor(selected.left).toInt().coerceIn(0, source.width - 1)
        val selectionTop = kotlin.math.floor(selected.top).toInt().coerceIn(0, source.height - 1)
        val selectionRight = kotlin.math.ceil(selected.right).toInt().coerceIn(selectionLeft + 1, source.width)
        val selectionBottom = kotlin.math.ceil(selected.bottom).toInt().coerceIn(selectionTop + 1, source.height)
        val availableWidth = selectionRight - selectionLeft
        val availableHeight = selectionBottom - selectionTop

        // Keep as much of the user's crop as possible. Choose the largest whole-pixel
        // rectangle whose aspect ratio is closest to the destination, then use the
        // largest integer multiplier that fits. This avoids throwing away artwork just
        // to force an exact target fill (e.g. 100x100 -> 500x500 inside a 512x512 slot).
        val targetAspect = targetWidth.toDouble() / targetHeight.toDouble()
        val candidates = ArrayList<Pair<Int, Int>>(2)
        val heightAtWidth = kotlin.math.floor(availableWidth / targetAspect).toInt()
        if (heightAtWidth in 1..availableHeight) candidates.add(availableWidth to heightAtWidth)
        val widthAtHeight = kotlin.math.floor(availableHeight * targetAspect).toInt()
        if (widthAtHeight in 1..availableWidth) candidates.add(widthAtHeight to availableHeight)
        val chosen = candidates.minWithOrNull(
            compareBy<Pair<Int, Int>> { kotlin.math.abs(kotlin.math.ln((it.first.toDouble() / it.second) / targetAspect)) }
                .thenByDescending { it.first.toLong() * it.second.toLong() }
        ) ?: (availableWidth to availableHeight)
        var cropWidth = chosen.first
        var cropHeight = chosen.second
        var multiplier = kotlin.math.floor(minOf(
            targetWidth.toDouble() / cropWidth,
            targetHeight.toDouble() / cropHeight
        )).toInt().coerceAtLeast(0)

        val selectedCenterX = (selectionLeft + selectionRight) / 2.0
        val selectedCenterY = (selectionTop + selectionBottom) / 2.0
        if (multiplier == 0) {
            // Some source/target aspect combinations cannot fill the slot with square,
            // integer-sized pixel blocks. Choose the closest whole-pixel crop and leave
            // a small transparent margin rather than distorting or blurring the pixels.
            val targetAspect = targetWidth.toDouble() / targetHeight.toDouble()
            val candidates = ArrayList<Pair<Int, Int>>(2)
            val heightAtWidth = (availableWidth / targetAspect).toInt()
            if (heightAtWidth in 1..availableHeight) candidates.add(availableWidth to heightAtWidth)
            val widthAtHeight = (availableHeight * targetAspect).toInt()
            if (widthAtHeight in 1..availableWidth) candidates.add(widthAtHeight to availableHeight)
            val chosen = candidates.minWithOrNull(
                compareBy<Pair<Int, Int>> { kotlin.math.abs(kotlin.math.ln((it.first.toDouble() / it.second) / targetAspect)) }
                    .thenByDescending { it.first * it.second }
            ) ?: (availableWidth to availableHeight)
            cropWidth = chosen.first
            cropHeight = chosen.second
            multiplier = kotlin.math.floor(minOf(
                targetWidth.toDouble() / cropWidth,
                targetHeight.toDouble() / cropHeight
            )).toInt().coerceAtLeast(0)
        }

        val left = (selectedCenterX - cropWidth / 2.0).toInt().coerceIn(0, source.width - cropWidth)
        val top = (selectedCenterY - cropHeight / 2.0).toInt().coerceIn(0, source.height - cropHeight)
        val sourceRect = android.graphics.Rect(left, top, left + cropWidth, top + cropHeight)
        val output = Bitmap.createBitmap(targetWidth, targetHeight, Bitmap.Config.ARGB_8888)
        val canvas = Canvas(output)
        val paint = Paint().apply {
            isAntiAlias = false
            isFilterBitmap = false
            isDither = false
        }
        if (multiplier >= 1) {
            val drawWidth = cropWidth * multiplier
            val drawHeight = cropHeight * multiplier
            val destLeft = (targetWidth - drawWidth) / 2
            val destTop = (targetHeight - drawHeight) / 2
            val destinationRect = android.graphics.Rect(destLeft, destTop, destLeft + drawWidth, destTop + drawHeight)
            canvas.drawBitmap(source, sourceRect, destinationRect, paint)
        } else {
            // Downscaling is only used when the selected source already exceeds the slot.
            // It remains nearest-neighbour, so the mode never blends adjacent pixel colors.
            canvas.drawBitmap(source, sourceRect, android.graphics.Rect(0, 0, targetWidth, targetHeight), paint)
        }
        return PixelArtRenderResult(output, multiplier, cropWidth, cropHeight)
    }

    /**
     * Creates an exact-size PNG. Backgrounds fill/crop to 16:9; icon art is contained
     * on a transparent square so edges and transparency are not cut off.
     */
    private fun renderThemeImage(
        source: Bitmap,
        width: Int,
        height: Int,
        fitMode: ImageFitMode,
        preservePixelArt: Boolean = false
    ): Bitmap {
        val output = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888)
        val canvas = Canvas(output)
        if (preservePixelArt) {
            // The primary crop uses an exact integer multiplier. Alternate-size slots
            // (512→660 and 128→152) are not integer ratios, so fill/contain with nearest
            // neighbour sampling instead of forcing scale=1 and leaving oversized margins.
            val scale = if (fitMode == ImageFitMode.CENTER_CROP) {
                maxOf(width.toFloat() / source.width, height.toFloat() / source.height)
            } else {
                minOf(width.toFloat() / source.width, height.toFloat() / source.height)
            }
            val drawWidth = source.width * scale
            val drawHeight = source.height * scale
            val left = (width - drawWidth) / 2f
            val top = (height - drawHeight) / 2f
            val pixelPaint = Paint().apply { isAntiAlias = false; isFilterBitmap = false; isDither = false }
            canvas.drawBitmap(source, null, RectF(left, top, left + drawWidth, top + drawHeight), pixelPaint)
            return output
        }
        val paint = Paint(Paint.ANTI_ALIAS_FLAG or Paint.FILTER_BITMAP_FLAG or Paint.DITHER_FLAG)
        val scale = if (fitMode == ImageFitMode.CENTER_CROP) {
            maxOf(width.toFloat() / source.width, height.toFloat() / source.height)
        } else {
            minOf(width.toFloat() / source.width, height.toFloat() / source.height)
        }
        val drawWidth = source.width * scale
        val drawHeight = source.height * scale
        val left = (width - drawWidth) / 2f
        val top = (height - drawHeight) / 2f
        canvas.drawBitmap(source, null, RectF(left, top, left + drawWidth, top + drawHeight), paint)
        return output
    }

    /** Writes a PNG and verifies the dimensions read back from disk, not just the Bitmap in memory. */
    private fun saveBitmapPng(bitmap: Bitmap, destination: File) {
        if (bitmap.width <= 0 || bitmap.height <= 0) {
            throw IllegalStateException("La imagen procesada tiene dimensiones inválidas.")
        }
        FileOutputStream(destination, false).use { output ->
            if (!bitmap.compress(Bitmap.CompressFormat.PNG, 100, output)) {
                throw IllegalStateException("No se pudo codificar la imagen PNG.")
            }
            output.flush()
            output.fd.sync()
        }
        val bounds = BitmapFactory.Options().apply { inJustDecodeBounds = true }
        BitmapFactory.decodeFile(destination.absolutePath, bounds)
        if (bounds.outWidth != bitmap.width || bounds.outHeight != bitmap.height) {
            destination.delete()
            throw IllegalStateException(
                "Verificación PNG fallida: se esperaban ${bitmap.width} × ${bitmap.height}px, " +
                    "pero el archivo contiene ${bounds.outWidth} × ${bounds.outHeight}px."
            )
        }
    }

    /** Re-checks the final destination after the temporary file has been moved into texture/. */
    private fun verifySavedPng(file: File, expectedWidth: Int, expectedHeight: Int) {
        if (!file.isFile || file.length() <= 0L) {
            throw IllegalStateException("No se creó el PNG final: ${file.name}")
        }
        val bounds = BitmapFactory.Options().apply { inJustDecodeBounds = true }
        BitmapFactory.decodeFile(file.absolutePath, bounds)
        if (bounds.outWidth != expectedWidth || bounds.outHeight != expectedHeight) {
            throw IllegalStateException(
                "El archivo ${file.name} quedó con ${bounds.outWidth} × ${bounds.outHeight}px; " +
                    "se requieren ${expectedWidth} × ${expectedHeight}px."
            )
        }
    }

    private fun safeDeleteProjectFile(project: File, relativePath: String) {
        if (relativePath.isBlank()) return
        runCatching {
            val base = project.canonicalFile
            val file = File(project, relativePath).canonicalFile
            if (file.path.startsWith(base.path + File.separator)) file.delete()
        }
    }

    private fun importThemeAsset(project: File, uri: Uri) {
        val target = pendingAssetTarget ?: return
        val displayName = queryDisplayName(uri) ?: "asset_${System.currentTimeMillis()}"
        val dir = File(project, target.relativeDir)
        if (!dir.exists() && !dir.mkdirs()) throw IllegalStateException("No se pudo crear ${target.relativeDir}")
        val sourceTemp = File(dir, "${target.key}.source.tmp")
        val decoded = try {
            copySelectedImage(uri, sourceTemp)
            decodeGalleryBitmap(sourceTemp, target.outputWidth, target.outputHeight)
        } catch (e: Exception) {
            sourceTemp.delete()
            throw e
        }
        val bounds = BitmapFactory.Options().apply { inJustDecodeBounds = true }
        BitmapFactory.decodeFile(sourceTemp.absolutePath, bounds)
        val preservePixelArt = bounds.outWidth < target.outputWidth || bounds.outHeight < target.outputHeight
        showImageCropDialog(decoded.bitmap, target.outputWidth, target.outputHeight, "${tr("Encuadrar:")} ${tr(target.title)}", onCancel = { decoded.bitmap.recycle(); sourceTemp.delete(); pendingAssetTarget = null }, preservePixelArt = preservePixelArt) { cropped, pixelArtEnabled ->
            val primaryName = "${target.fileName}.png"
            val primaryRelative = "${target.relativeDir}/$primaryName"
            val primaryFile = File(dir, primaryName)
            val primaryTemp = File(dir, "${target.key}.primary.tmp")
            val alternateName = target.alternateSuffix?.let { "${target.fileName}${it}.png" } ?: ""
            val alternateRelative = if (target.alternateSuffix != null) "${target.relativeDir}/$alternateName" else ""
            val alternateFile = if (target.alternateSuffix != null) File(dir, alternateName) else null
            val alternateTemp = if (target.alternateSuffix != null) File(dir, "${target.key}.alternate.tmp") else null
            var alternateBitmap: Bitmap? = null
            try {
                saveBitmapPng(cropped, primaryTemp)
                if (target.alternateSuffix != null) {
                    alternateBitmap = renderThemeImage(cropped, target.alternateWidth, target.alternateHeight, ImageFitMode.CONTAIN, pixelArtEnabled)
                    saveBitmapPng(alternateBitmap, alternateTemp!!)
                }
                val previous = readManifest(project).optJSONObject("editorAssets")?.optJSONObject(target.key)
                val oldPath = previous?.optString("path", "") ?: ""
                val oldAlternatePath = previous?.optString("alternatePath", "") ?: ""
                val primaryBackup = File(dir, "${target.key}.primary.backup.tmp")
                val alternateBackup = File(dir, "${target.key}.alternate.backup.tmp")
                if (primaryBackup.exists()) primaryBackup.delete()
                if (primaryFile.exists() && !primaryFile.renameTo(primaryBackup)) throw IllegalStateException("No se pudo proteger ${primaryFile.name}.")
                if (!primaryTemp.renameTo(primaryFile)) {
                    if (primaryBackup.exists()) primaryBackup.renameTo(primaryFile)
                    throw IllegalStateException("No se pudo guardar $primaryRelative.")
                }
                try {
                    verifySavedPng(primaryFile, target.outputWidth, target.outputHeight)
                    if (alternateTemp != null && alternateFile != null) {
                        if (alternateBackup.exists()) alternateBackup.delete()
                        if (alternateFile.exists() && !alternateFile.renameTo(alternateBackup)) throw IllegalStateException("No se pudo proteger ${alternateFile.name}.")
                        if (!alternateTemp.renameTo(alternateFile)) throw IllegalStateException("No se pudo guardar $alternateRelative.")
                        verifySavedPng(alternateFile, target.alternateWidth, target.alternateHeight)
                    }
                } catch (e: Exception) {
                    primaryFile.delete(); if (primaryBackup.exists()) primaryBackup.renameTo(primaryFile)
                    if (alternateFile?.exists() == true) alternateFile.delete()
                    if (alternateBackup.exists() && alternateFile != null) alternateBackup.renameTo(alternateFile)
                    throw e
                }
                primaryBackup.delete(); alternateBackup.delete()
                if (oldPath.isNotBlank() && oldPath != primaryRelative) safeDeleteProjectFile(project, oldPath)
                if (oldAlternatePath.isNotBlank() && oldAlternatePath != alternateRelative) safeDeleteProjectFile(project, oldAlternatePath)
                if (target.alternateSuffix == null && oldAlternatePath.isNotBlank()) safeDeleteProjectFile(project, oldAlternatePath)
                val manifest = readManifest(project)
                val assets = manifest.optJSONObject("editorAssets") ?: JSONObject()
                val entry = JSONObject().put("path", primaryRelative).put("sourceName", displayName)
                    .put("sourceWidth", decoded.originalWidth).put("sourceHeight", decoded.originalHeight)
                    .put("width", target.outputWidth).put("height", target.outputHeight)
                    .put("verifiedOnDisk", true).put("bytes", primaryFile.length() + (alternateFile?.length() ?: 0L))
                    .put("expectedSize", target.expectedSize).put("fitMode", "MANUAL_CROP")
                    .put("updatedUtc", Instant.now().toString())
                if (alternateRelative.isNotBlank()) entry.put("alternatePath", alternateRelative).put("alternateWidth", target.alternateWidth).put("alternateHeight", target.alternateHeight)
                assets.put(target.key, entry); manifest.put("editorAssets", assets).put("schemaVersion", 3).put("updatedUtc", Instant.now().toString())
                File(project, "project.json").writeText(manifest.toString(2), Charsets.UTF_8)
                pendingAssetTarget = null
                openProject(project)
                toast("Recurso guardado correctamente.")
            } catch (e: Exception) {
                primaryTemp.delete(); alternateTemp?.delete()
                toast("No se pudo guardar el recurso: ${e.message}")
                openProject(project)
            } finally {
                cropped.recycle(); alternateBitmap?.recycle(); decoded.bitmap.recycle(); sourceTemp.delete()
            }
        }
    }

    private fun resolveThemeAsset(project: File, key: String): File? {
        val rel = readManifest(project).optJSONObject("editorAssets")?.optJSONObject(key)?.optString("path", "") ?: return null
        if (rel.isBlank()) return null
        return runCatching {
            val base = project.canonicalFile
            val file = File(project, rel).canonicalFile
            if (file.path.startsWith(base.path + File.separator) && file.isFile) file else null
        }.getOrNull()
    }

    private fun decodePreviewImage(file: File, maxWidth: Int, maxHeight: Int): Bitmap? = try {
        val bounds = BitmapFactory.Options().apply { inJustDecodeBounds = true }
        BitmapFactory.decodeFile(file.absolutePath, bounds)
        var sample = 1
        while (bounds.outWidth / sample > maxWidth || bounds.outHeight / sample > maxHeight) sample *= 2
        BitmapFactory.decodeFile(file.absolutePath, BitmapFactory.Options().apply { inSampleSize = sample.coerceAtLeast(1) })
    } catch (_: Exception) { null }

    private fun suggestedContentId(titleIdRaw: String, themeName: String): String {
        val titleId = titleIdRaw.trim().uppercase(Locale.ROOT)
        val readable = themeName.uppercase(Locale.ROOT)
            .replace(Regex("[^A-Z0-9]"), "")
            .take(4)
            .padEnd(4, '0')
        // Avoid collisions caused by truncating two different theme names to
        // the same first 16 characters. Keep the suggestion deterministic.
        val hashInput = "$titleId\u0000$themeName".toByteArray(Charsets.UTF_8)
        val digest = MessageDigest.getInstance("SHA-256").digest(hashInput)
        val hash = digest.take(6).joinToString("") { byte ->
            "%02X".format(Locale.ROOT, byte.toInt() and 0xff)
        }
        return "UP0001-${titleId}_00-$readable$hash"
    }

    private fun isValidTitleId(value: String): Boolean =
        Regex("^[A-Z]{4}[0-9]{5}$").matches(value)

    private fun isValidContentId(value: String, titleId: String): Boolean =
        Regex("^[A-Z0-9]{6}-[A-Z]{4}[0-9]{5}_00-[A-Z0-9]{16}$").matches(value) &&
            value.length == 36 && value.substring(7, 16) == titleId

    private fun showThemeIdentityDialog(project: File) {
        val manifest = readManifest(project)
        val metadata = manifest.optJSONObject("packageMetadata") ?: JSONObject()
        val initialTitleId = metadata.optString("titleId", "CUSA00000")
        val initialContentId = metadata.optString("contentId", suggestedContentId(initialTitleId, manifest.optString("themeName", project.name)))
        val titleIdInput = EditText(this).apply {
            hint = "CUSA00000"; setSingleLine(true); inputType = InputType.TYPE_CLASS_TEXT
            setText(initialTitleId); filters = arrayOf(android.text.InputFilter.AllCaps())
        }
        val contentIdInput = EditText(this).apply {
            hint = "UP0001-CUSA12345_00-ABCD123456789012"; setSingleLine(true); inputType = InputType.TYPE_CLASS_TEXT
            setText(initialContentId); filters = arrayOf(android.text.InputFilter.AllCaps())
        }
        val providerInput = EditText(this).apply {
            hint = DEFAULT_PROVIDER; setSingleLine(true); inputType = InputType.TYPE_CLASS_TEXT or InputType.TYPE_TEXT_FLAG_CAP_SENTENCES
            setText(metadata.optString("provider", DEFAULT_PROVIDER).ifBlank { DEFAULT_PROVIDER })
        }
        val form = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(20), dp(5), dp(20), dp(4))
        }
        form.addView(label("Title ID · 4 letras y 5 números", 12, palette().muted))
        form.addView(titleIdInput, top(4))
        form.addView(label("Content ID · incluye el Title ID", 12, palette().muted), top(12))
        form.addView(contentIdInput, top(4))
        form.addView(actionButton("Sugerir Content ID", false) {
            contentIdInput.setText(suggestedContentId(titleIdInput.text.toString(), manifest.optString("themeName", project.name)))
        }, top(5))
        form.addView(label("Nombre del creador (PROVIDER)", 12, palette().muted), top(12))
        form.addView(providerInput, top(4))
        form.addView(label("El nombre del creador se guarda en PROVIDER dentro de sce_sys/param.sfo. El valor inicial es PS4 Theme Studio y puedes cambiarlo.", 11, palette().muted), top(10))

        val dialog = dialogBuilder()
            .setTitle("Identidad del tema")
            .setView(form)
            .setNegativeButton("Cancelar", null)
            .setPositiveButton("Guardar", null)
            .create()
        dialog.setOnShowListener {
            dialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener {
                val titleId = titleIdInput.text.toString().trim().uppercase(Locale.ROOT)
                val contentId = contentIdInput.text.toString().trim().uppercase(Locale.ROOT)
                val provider = providerInput.text.toString().trim()
                val titleIdOk = isValidTitleId(titleId)
                val contentIdOk = isValidContentId(contentId, titleId)
                when {
                    !titleIdOk -> toast("Title ID no válido. Usa 4 letras y 5 números, por ejemplo CUSA12345.")
                    !contentIdOk -> toast("Content ID no válido. Revisa su formato de 36 caracteres.")
                    contentId.substring(7, 16) != titleId -> toast("El Title ID dentro del Content ID debe coincidir exactamente.")
                    provider.isBlank() || provider.toByteArray(Charsets.UTF_8).size > 127 -> toast("El nombre del creador debe ocupar entre 1 y 127 bytes UTF-8.")
                    else -> {
                        val updated = readManifest(project)
                        val saved = updated.optJSONObject("packageMetadata") ?: JSONObject()
                        val themeTitle = updated.optString("themeName", project.name)
                        saved.put("titleId", titleId).put("contentId", contentId).put("provider", provider)
                        saved.put("title", themeTitle)
                        updated.put("packageMetadata", saved)
                        updated.put("schemaVersion", 3)
                        updated.put("updatedUtc", Instant.now().toString())
                        File(project, "project.json").writeText(updated.toString(2), Charsets.UTF_8)
                        val sfoResult = NativePkgEngine.generateParamSfo(
                            project.absolutePath, themeTitle, titleId, contentId, provider
                        )
                        dialog.dismiss()
                        openProject(project)
                        if (sfoResult.startsWith("OK|")) {
                            toast("Identidad guardada y PARAM.SFO actualizado.")
                        } else {
                            toast("Identidad guardada, pero falló PARAM.SFO: ${sfoResult.removePrefix("ERROR|")}")
                        }
                    }
                }
            }
        }
        dialog.show()
    }

    /** Writes sce_sys/param.sfo from the current project.json metadata. */
    private fun regenerateParamSfo(project: File, showToast: Boolean): String {
        val manifest = readManifest(project)
        val metadata = manifest.optJSONObject("packageMetadata") ?: JSONObject()
        val title = manifest.optString("themeName", project.name)
        val titleId = metadata.optString("titleId", "CUSA00000").trim().uppercase(Locale.ROOT)
        val contentId = metadata.optString("contentId", suggestedContentId(titleId, title)).trim().uppercase(Locale.ROOT)
        val provider = metadata.optString("provider", DEFAULT_PROVIDER).trim().ifBlank { DEFAULT_PROVIDER }
        if (!isValidTitleId(titleId) || !isValidContentId(contentId, titleId)) {
            val message = "ERROR|La identidad del proyecto no es válida. Corrige Title ID y Content ID antes de generar PARAM.SFO."
            if (showToast) toast(if (message.startsWith("ERROR|")) "No se pudo generar PARAM.SFO." else message)
            return message
        }
        val result = NativePkgEngine.generateParamSfo(project.absolutePath, title, titleId, contentId, provider)
        if (result.startsWith("OK|")) {
            metadata.put("titleId", titleId).put("contentId", contentId)
                .put("provider", provider).put("title", title)
            manifest.put("packageMetadata", metadata)
                .put("schemaVersion", 3)
                .put("updatedUtc", Instant.now().toString())
            File(project, "project.json").writeText(manifest.toString(2), Charsets.UTF_8)
            if (showToast) {
                openProject(project)
                toast("PARAM.SFO actualizado correctamente.")
            }
        } else if (showToast) {
            toast("No se pudo generar PARAM.SFO: ${result.removePrefix("ERROR|")}")
        }
        return result
    }

    private fun confirmPackageImageSelection(requestCode: Int) {
        val isIcon = requestCode == PICK_THEME_ICON
        val targetSize = if (isIcon) "512 × 512 px" else "1920 × 1080 px"
        val purposeTitle = if (isIcon) "Seleccionar icono del tema" else "Seleccionar imagen de demostración"
        dialogBuilder()
            .setTitle(purposeTitle)
            .setMessage(
                "${tr("Se aceptan imágenes grandes o pequeñas, incluidas imágenes pixel art. La aplicación las ajustará a")} $targetSize. " +
                    tr("Después podrás mover y acercar la imagen para elegir exactamente el recorte que se guardará.")
            )
            .setNegativeButton("Cancelar", null)
            .setPositiveButton("Elegir imagen") { _, _ -> launchImagePicker(requestCode) }
            .show()
    }

    /** Imports PIC1/ICON0 at their exact PS4 sizes; low-resolution and pixel-art inputs are supported. */
    private fun importPackageMetadataImage(project: File, uri: Uri, isIcon: Boolean) {
        val width = if (isIcon) 512 else 1920
        val height = if (isIcon) 512 else 1080
        val filename = if (isIcon) "icon0.png" else "pic1.png"
        val modeKey = if (isIcon) "iconMode" else "demoMode"
        val sourceNameKey = if (isIcon) "iconSourceName" else "demoSourceName"
        val displayName = queryDisplayName(uri) ?: "metadata_image_${System.currentTimeMillis()}.png"
        val sceSys = File(project, "sce_sys")
        if (!sceSys.exists() && !sceSys.mkdirs()) throw IllegalStateException("No se pudo preparar sce_sys/.")
        val sourceTemp = File(sceSys, ".$filename.source.tmp")
        val outputTemp = File(sceSys, ".$filename.output.tmp")
        val destination = File(sceSys, filename)
        val backup = File(sceSys, ".$filename.backup.tmp")
        val textureDir = File(project, "texture")
        val preview = File(textureDir, "preview.png")
        val previewTemp = File(textureDir, ".preview.png.pic1.tmp")
        val previewBackup = File(textureDir, ".preview.png.pic1.backup.tmp")
        copySelectedImage(uri, sourceTemp)
        val bounds = BitmapFactory.Options().apply { inJustDecodeBounds = true }
        BitmapFactory.decodeFile(sourceTemp.absolutePath, bounds)
        if (bounds.outWidth <= 0 || bounds.outHeight <= 0) {
            sourceTemp.delete()
            throw IllegalStateException("Android no pudo leer las dimensiones de la imagen seleccionada.")
        }
        val preservePixelArt = bounds.outWidth < width || bounds.outHeight < height
        val decoded = try { decodeGalleryBitmap(sourceTemp, width, height) } catch (e: Exception) { sourceTemp.delete(); throw e }
        showImageCropDialog(
            decoded.bitmap, width, height,
            if (isIcon) "${tr("Encuadrar ICON0")} (512 × 512)" else "${tr("Encuadrar PIC1")} (1920 × 1080)",
            onCancel = { decoded.bitmap.recycle(); sourceTemp.delete() },
            preservePixelArt = preservePixelArt
        ) { rendered, _ ->
            var destinationBackedUp = false
            var previewBackedUp = false
            var destinationCommitted = false
            var previewCommitted = false
            try {
                saveBitmapPng(rendered, outputTemp)
                verifySavedPng(outputTemp, width, height)
                if (!isIcon) {
                    if (!textureDir.exists() && !textureDir.mkdirs())
                        throw IllegalStateException("No se pudo crear la carpeta texture/ para sincronizar preview.png.")
                    FileInputStream(outputTemp).use { input ->
                        FileOutputStream(previewTemp, false).use { output ->
                            input.copyTo(output)
                            output.fd.sync()
                        }
                    }
                    verifySavedPng(previewTemp, width, height)
                }
                if (backup.exists() && !backup.delete()) throw IllegalStateException("No se pudo limpiar el respaldo anterior de $filename.")
                if (destination.exists()) {
                    if (!destination.renameTo(backup)) throw IllegalStateException("No se pudo proteger la imagen anterior.")
                    destinationBackedUp = true
                }
                if (!isIcon && preview.exists()) {
                    if (previewBackup.exists() && !previewBackup.delete()) throw IllegalStateException("No se pudo limpiar el respaldo de preview.png.")
                    if (!preview.renameTo(previewBackup)) throw IllegalStateException("No se pudo proteger texture/preview.png.")
                    previewBackedUp = true
                }
                if (!outputTemp.renameTo(destination)) throw IllegalStateException("No se pudo guardar $filename.")
                destinationCommitted = true
                verifySavedPng(destination, width, height)
                if (!isIcon) {
                    if (!previewTemp.renameTo(preview)) throw IllegalStateException("No se pudo actualizar texture/preview.png.")
                    previewCommitted = true
                    verifySavedPng(preview, width, height)
                }

                val manifest = readManifest(project)
                val settings = manifest.optJSONObject("packageImages") ?: JSONObject()
                settings.put(modeKey, "custom").put(sourceNameKey, displayName)
                    .put(if (isIcon) "iconSourceWidth" else "demoSourceWidth", decoded.originalWidth)
                    .put(if (isIcon) "iconSourceHeight" else "demoSourceHeight", decoded.originalHeight)
                    .put(if (isIcon) "iconWidth" else "demoWidth", width)
                    .put(if (isIcon) "iconHeight" else "demoHeight", height)
                    .put("updatedUtc", Instant.now().toString())
                manifest.put("packageImages", settings).put("updatedUtc", Instant.now().toString())
                File(project, "project.json").writeText(manifest.toString(2), Charsets.UTF_8)
                if (backup.exists()) backup.delete()
                if (previewBackup.exists()) previewBackup.delete()
                openProject(project)
                toast(if (isIcon) "ICON0_PNG personalizado guardado correctamente." else "PIC1_PNG guardado y texture/preview.png sincronizado correctamente.")
            } catch (e: Exception) {
                if (destinationCommitted && destination.exists()) destination.delete()
                if (destinationBackedUp && backup.exists()) backup.renameTo(destination)
                if (!isIcon) {
                    if (previewCommitted && preview.exists()) preview.delete()
                    if (previewBackedUp && previewBackup.exists()) previewBackup.renameTo(preview)
                }
                outputTemp.delete(); previewTemp.delete()
                toast("No se pudo guardar la imagen del paquete: ${e.message}")
                openProject(project)
            } finally {
                rendered.recycle(); decoded.bitmap.recycle(); sourceTemp.delete(); outputTemp.delete(); previewTemp.delete()
                if (destination.exists() && backup.exists()) backup.delete()
                if (preview.exists() && previewBackup.exists()) previewBackup.delete()
            }
        }
    }

    private fun packageMetadataConfigured(project: File): Boolean {
        val settings = readManifest(project).optJSONObject("packageImages") ?: JSONObject()
        fun configured(modeKey: String, relativePath: String, width: Int, height: Int): Boolean {
            if (settings.optString(modeKey, "pending") != "custom") return false
            val file = File(project, relativePath)
            if (!file.isFile || file.length() <= 0L) return false
            val bounds = BitmapFactory.Options().apply { inJustDecodeBounds = true }
            BitmapFactory.decodeFile(file.absolutePath, bounds)
            return bounds.outWidth == width && bounds.outHeight == height
        }
        return configured("demoMode", "sce_sys/pic1.png", 1920, 1080) &&
            configured("iconMode", "sce_sys/icon0.png", 512, 512)
    }

    /** Shows the requested blocking warning on every compile attempt with missing metadata images. */
    private fun requirePackageMetadataConfigured(project: File): Boolean {
        if (packageMetadataConfigured(project)) return true
        dialogBuilder()
            .setTitle("Aviso")
            .setMessage("Compilación no iniciada. Por favor, configura PIC1_PNG e ICON0_PNG.")
            .setPositiveButton("Entendido", null)
            .show()
        return false
    }

    /** Validates the two user-configured package images and keeps the internal PS4 preview synchronized. */
    private fun ensureGp4MetadataImages(project: File) {
        if (!packageMetadataConfigured(project)) {
            throw IllegalStateException("Configura PIC1_PNG (1920 × 1080) e ICON0_PNG (512 × 512) desde el editor.")
        }
        val pic1 = File(project, "sce_sys/pic1.png")
        val textureDir = File(project, "texture")
        if (!textureDir.exists() && !textureDir.mkdirs())
            throw IllegalStateException("No se pudo crear texture/.")
        val preview = File(textureDir, "preview.png")
        val staged = File(textureDir, ".preview.png.sync.tmp")
        val backup = File(textureDir, ".preview.png.sync.backup.tmp")
        try {
            FileInputStream(pic1).use { input ->
                FileOutputStream(staged, false).use { output ->
                    input.copyTo(output)
                    output.fd.sync()
                }
            }
            verifySavedPng(staged, 1920, 1080)
            if (backup.exists() && !backup.delete()) throw IllegalStateException("No se pudo limpiar el respaldo de preview.png.")
            if (preview.exists() && !preview.renameTo(backup)) throw IllegalStateException("No se pudo proteger texture/preview.png.")
            if (!staged.renameTo(preview)) {
                if (backup.exists()) backup.renameTo(preview)
                throw IllegalStateException("No se pudo sincronizar texture/preview.png con PIC1_PNG.")
            }
            verifySavedPng(preview, 1920, 1080)
            if (backup.exists()) backup.delete()
        } catch (e: Exception) {
            staged.delete()
            if (!preview.exists() && backup.exists()) backup.renameTo(preview)
            throw e
        } finally {
            staged.delete()
            if (preview.exists() && backup.exists()) backup.delete()
        }
    }

    /** Regenerates SFO first, then creates a GP4 manifest from the current theme files. */
    private fun generateGp4ForProject(project: File) {
        if (!requirePackageMetadataConfigured(project)) return
        val sfoResult = regenerateParamSfo(project, showToast = false)
        if (!sfoResult.startsWith("OK|")) {
            toast("No se pudo preparar PARAM.SFO: ${sfoResult.removePrefix("ERROR|")}")
            openProject(project)
            return
        }
        val manifest = readManifest(project)
        val metadata = manifest.optJSONObject("packageMetadata") ?: JSONObject()
        val titleId = metadata.optString("titleId", "CUSA00000").trim().uppercase(Locale.ROOT)
        val contentId = metadata.optString("contentId", "").trim().uppercase(Locale.ROOT)
        if (!isValidTitleId(titleId) || !isValidContentId(contentId, titleId)) {
            toast("Revisa el Title ID y el Content ID antes de generar el GP4.")
            openProject(project)
            return
        }
        try {
            ensureGp4MetadataImages(project)
        } catch (e: Exception) {
            toast("No se pudieron preparar PIC1_PNG e ICON0_PNG: ${e.message}")
            openProject(project)
            return
        }
        val gp4Dir = gp4OutputDir(project)
        if (!gp4Dir.exists() && !gp4Dir.mkdirs()) {
            toast("No se pudo crear Download/Theme Studio Files/GP4 Theme Files/${project.name}/.")
            openProject(project)
            return
        }
        val safeName = project.name.replace(Regex("[^A-Za-z0-9_-]+"), "_").trim('_').ifBlank { "Theme" }
        val gp4File = File(gp4Dir, "$safeName.gp4")
        val result = NativePkgEngine.generateGp4(project.absolutePath, gp4File.absolutePath, contentId)
        openProject(project)
        if (result.startsWith("OK|")) {
            toast("GP4 generado correctamente: ${gp4File.name}")
        } else {
            toast("No se pudo generar el GP4: ${result.removePrefix("ERROR|")}")
        }
    }

    /** Builds the unencrypted/unsigned inner PFS image for the selected theme. */
    private fun buildInnerPfsForProject(project: File) {
        if (!requirePackageMetadataConfigured(project)) return
        val sfoResult = regenerateParamSfo(project, showToast = false)
        if (!sfoResult.startsWith("OK|")) {
            toast("No se pudo preparar PARAM.SFO: ${sfoResult.removePrefix("ERROR|")}")
            openProject(project)
            return
        }
        val gp4Dir = gp4OutputDir(project)
        if (!gp4Dir.exists() && !gp4Dir.mkdirs()) {
            toast("No se pudo crear la carpeta externa GP4 Theme Files.")
            openProject(project)
            return
        }
        val safeName = project.name.replace(Regex("[^A-Za-z0-9_-]+"), "_").trim('_').ifBlank { "Theme" }
        val output = File(gp4Dir, "${safeName}_inner.pfs")
        val result = NativePkgEngine.buildInnerPfs(project.absolutePath, output.absolutePath)
        openProject(project)
        if (result.startsWith("OK|")) {
            toast("PFS interno guardado correctamente.")
        } else {
            toast("No se pudo construir el PFS: ${result.removePrefix("ERROR|")}")
        }
    }

    /** Builds the signed/encrypted outer-PFS intermediate for the active static theme. */
    private fun buildOuterPfsForProject(project: File) {
        if (!requirePackageMetadataConfigured(project)) return
        val sfoResult = regenerateParamSfo(project, showToast = false)
        if (!sfoResult.startsWith("OK|")) {
            toast("No se pudo preparar PARAM.SFO: ${sfoResult.removePrefix("ERROR|")}")
            openProject(project)
            return
        }
        val manifest = readManifest(project)
        val metadata = manifest.optJSONObject("packageMetadata") ?: JSONObject()
        val contentId = metadata.optString("contentId", "").trim()
        if (contentId.isBlank()) {
            toast("El proyecto no tiene Content ID. Revisa la identidad del tema.")
            openProject(project)
            return
        }
        val gp4Dir = gp4OutputDir(project)
        if (!gp4Dir.exists() && !gp4Dir.mkdirs()) {
            toast("No se pudo crear la carpeta externa GP4 Theme Files.")
            openProject(project)
            return
        }
        val safeName = project.name.replace(Regex("[^A-Za-z0-9_-]+"), "_").trim('_').ifBlank { "Theme" }
        val output = File(gp4Dir, "${safeName}_outer.pfs")
        val result = NativePkgEngine.buildOuterPfs(project.absolutePath, output.absolutePath, contentId)
        openProject(project)
        if (result.startsWith("OK|")) {
            toast("PFS externo guardado. Aún no es un PKG instalable.")
        } else {
            toast("No se pudo construir el PFS externo: ${result.removePrefix("ERROR|")}")
        }
    }

    /** Builds the outer PFS and exports the first complete debug/fPKG candidate. */
    private fun buildPkgCandidateForProject(project: File) {
        if (!requirePackageMetadataConfigured(project)) return
        val paramSfo = File(project, "sce_sys/param.sfo")
        if (!paramSfo.isFile || paramSfo.length() == 0L) {
            toast("No se puede generar el PKG: primero genera PARAM.SFO.")
            openProject(project)
            return
        }
        val manifest = readManifest(project)
        val metadata = manifest.optJSONObject("packageMetadata") ?: JSONObject()
        val titleId = metadata.optString("titleId", "CUSA00000").trim().uppercase(Locale.ROOT)
        val contentId = metadata.optString("contentId", "").trim().uppercase(Locale.ROOT)
        if (!isValidTitleId(titleId) || !isValidContentId(contentId, titleId)) {
            toast("Revisa el Title ID y el Content ID antes de generar el PKG.")
            openProject(project)
            return
        }
        try {
            ensureGp4MetadataImages(project)
        } catch (e: Exception) {
            toast("No se pudieron preparar PIC1_PNG e ICON0_PNG: ${e.message}")
            openProject(project)
            return
        }
        val safeName = readManifest(project).optString("themeName", project.name)
            .replace(Regex("[^A-Za-z0-9_-]+"), "_").trim('_').ifBlank { "Theme" }
        val buildTemp = File(cacheDir, "pkg_build_${System.currentTimeMillis()}")
        if (!buildTemp.mkdirs()) {
            toast("No se pudo preparar el espacio temporal de compilación.")
            openProject(project)
            return
        }
        val gp4File = File(buildTemp, "$safeName.gp4")
        val gp4Result = NativePkgEngine.generateGp4(project.absolutePath, gp4File.absolutePath, contentId)
        if (!gp4Result.startsWith("OK|")) {
            buildTemp.deleteRecursively()
            toast("No se pudo generar el GP4 interno: ${gp4Result.removePrefix("ERROR|")}")
            openProject(project)
            return
        }
        val outerPfs = File(buildTemp, "${safeName}_outer.pfs")
        val outerResult = NativePkgEngine.buildOuterPfs(project.absolutePath, outerPfs.absolutePath, contentId)
        if (!outerResult.startsWith("OK|")) {
            buildTemp.deleteRecursively()
            toast("No se pudo construir el PFS interno del PKG: ${outerResult.removePrefix("ERROR|")}")
            openProject(project)
            return
        }
        val pkgDir = pkgOutputDir(project)
        if (!pkgDir.exists() && !pkgDir.mkdirs()) {
            buildTemp.deleteRecursively()
            toast("No se pudo crear PKG Themes/${project.name}/.")
            openProject(project)
            return
        }
        var output = File(pkgDir, "$safeName.pkg")
        var suffix = 2
        while (output.exists()) {
            output = File(pkgDir, "${safeName}_$suffix.pkg")
            suffix++
        }
        val pkgResult = NativePkgEngine.buildPkgCandidate(
            project.absolutePath, outerPfs.absolutePath, output.absolutePath, contentId)
        buildTemp.deleteRecursively()
        if (!pkgResult.startsWith("OK|")) output.delete()
        openProject(project)
        if (pkgResult.startsWith("OK|")) {
            toast("PKG generado correctamente: ${output.name}")
        } else {
            val pkgError = pkgResult.removePrefix("ERROR|").ifBlank { "El motor nativo no devolvió detalles." }
            android.util.Log.e("ThemeStudioPKG", "Error al generar PKG: $pkgError")
            toast("No se pudo generar el PKG: ${pkgError.take(220)}")
        }
    }

    private fun styleAppDialog(dialog: AlertDialog) {
        val p = palette()
        // The dialog surface follows both the chosen background ARGB color and
        // the app's transparency slider, just like the editor's other panels.
        val opacityPercent = preferences().getInt(KEY_CARD_OPACITY, 90).coerceIn(45, 100)
        val dialogAlpha = Color.alpha(p.background) * opacityPercent / 100
        val dialogBackground = Color.argb(
            dialogAlpha,
            Color.red(p.background),
            Color.green(p.background),
            Color.blue(p.background)
        )
        dialog.window?.apply {
            setBackgroundDrawable(GradientDrawable().apply {
                cornerRadius = dp(20).toFloat()
                setColor(dialogBackground)
                setStroke(dp(1), p.stroke)
            })
            setDimAmount(0.68f)
        }
        val alertTitleId = dialog.context.resources.getIdentifier("alertTitle", "id", "android")
        if (alertTitleId != 0) {
            dialog.findViewById<TextView>(alertTitleId)?.apply {
                setTextColor(p.text)
                textSize = 19f
                typeface = Typeface.DEFAULT_BOLD
            }
        }
        dialog.findViewById<TextView>(android.R.id.message)?.setTextColor(p.text)
        dialog.getButton(AlertDialog.BUTTON_POSITIVE)?.setTextColor(p.accent)
        dialog.getButton(AlertDialog.BUTTON_NEGATIVE)?.setTextColor(p.muted)
        dialog.getButton(AlertDialog.BUTTON_NEUTRAL)?.setTextColor(p.accent)
        val list = dialog.listView
        list?.apply {
            setBackgroundColor(dialogBackground)
            divider = android.graphics.drawable.ColorDrawable(p.stroke)
            dividerHeight = dp(1)
            for (index in 0 until childCount) {
                val item = getChildAt(index)
                if (item is TextView) item.setTextColor(p.text)
                if (item is CheckedTextView) {
                    item.setTextColor(p.text)
                    item.checkMarkTintList = ColorStateList.valueOf(p.accent)
                }
            }
        }
        // Android creates choice rows lazily; tint visible rows once their first layout is ready.
        list?.post {
            for (index in 0 until list.childCount) {
                val item = list.getChildAt(index)
                if (item is TextView) item.setTextColor(p.text)
                if (item is CheckedTextView) {
                    item.setTextColor(p.text)
                    item.checkMarkTintList = ColorStateList.valueOf(p.accent)
                }
            }
        }
    }

    private fun dialogBuilder(): AlertDialog.Builder = LocalizedAlertDialogBuilder()

    private fun showCardOpacityDialog() {
        val current = preferences().getInt(KEY_CARD_OPACITY, 90).coerceIn(45, 100)
        val panel = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(20), dp(12), dp(20), dp(8))
        }
        val valueLabel = label("Opacidad de los cuadros: $current%", 13, palette().text, true)
        val preview = TextView(this).apply {
            text = tr("Vista previa del panel")
            textSize = 13f
            setTextColor(palette().text)
            gravity = Gravity.CENTER
            setPadding(dp(14), dp(18), dp(14), dp(18))
        }
        fun updatePreview(value: Int) {
            valueLabel.text = tr("Opacidad de los cuadros: $value%")
            val base = palette().card
            val alpha = (Color.alpha(base) * value / current).coerceIn(0, 255)
            preview.background = GradientDrawable().apply {
                cornerRadius = dp(14).toFloat()
                setColor(Color.argb(alpha, Color.red(base), Color.green(base), Color.blue(base)))
                setStroke(dp(1), palette().stroke)
            }
        }
        val slider = SeekBar(this).apply {
            max = 55
            progress = current - 45
        }
        slider.setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
            override fun onProgressChanged(seekBar: SeekBar?, progress: Int, fromUser: Boolean) {
                updatePreview(progress + 45)
            }
            override fun onStartTrackingTouch(seekBar: SeekBar?) = Unit
            override fun onStopTrackingTouch(seekBar: SeekBar?) = Unit
        })
        panel.addView(valueLabel)
        panel.addView(slider, top(8))
        panel.addView(preview, top(12))
        panel.addView(label("100% = cuadros opacos · 45% = máxima transparencia permitida", 10, palette().muted), top(8))
        updatePreview(current)
        dialogBuilder()
            .setTitle("Transparencia de los cuadros")
            .setView(panel)
            .setNegativeButton("Cancelar", null)
            .setPositiveButton("Guardar") { _, _ ->
                preferences().edit().putInt(KEY_CARD_OPACITY, slider.progress + 45).apply()
                showSettings()
            }
            .show()
    }

    private fun showSettings() {
        currentPageKey = "settings"
        val page = basePage()
        addTopBar(page, "Configuración", showSettingsButton = false)
        page.addView(actionButton("‹  Volver", false) {
            activeProject?.takeIf { isValidProject(it) }?.let { openProject(it) } ?: showHome()
        }, top(12))
        page.addView(sectionTitle("APARIENCIA"), top(22))
        page.addView(actionButton(tr("Idioma de la aplicación") + " · " + (supportedLanguages().firstOrNull { it.first == (preferences().getString(KEY_APP_LANGUAGE, "es") ?: "es") }?.second ?: "Español"), false) { showLanguagePicker() }, top(10))
        page.addView(infoCard("Tema visual actual", "${tr(palette().name)}. ${tr("Los cambios se guardan en el teléfono y no necesitan internet.")}"), top(10))
        page.addView(actionButton("Cambiar combinación de colores", true) { showPalettePicker() }, top(12))
        page.addView(actionButton("Color principal personalizado", false) {
            showHexColorDialog("Color principal", KEY_CUSTOM_ACCENT, palette().accent)
        }, top(10))
        page.addView(actionButton("Color de fondo personalizado", false) {
            showHexColorDialog("Color de fondo", KEY_CUSTOM_BG, palette().background)
        }, top(10))
        page.addView(actionButton("Transparencia de los cuadros", false) {
            showCardOpacityDialog()
        }, top(10))
        page.addView(label(
            "Ajusta cuánto se transparentan tarjetas y paneles para dejar ver más el fondo que elegiste.",
            11, palette().muted
        ), top(4))
        page.addView(sectionTitle("FONDO DE LA APLICACIÓN"), top(24))
        val backgroundPath = preferences().getString(KEY_BACKGROUND_FILE, null)
        val hasBackground = backgroundPath != null && File(backgroundPath).isFile
        page.addView(infoCard(
            if (hasBackground) "Imagen de fondo configurada" else "Sin imagen de fondo",
            if (hasBackground) "${File(backgroundPath!!).name}\nPuedes cambiarla o quitarla cuando quieras." else "Puedes elegir una imagen de tu galería o almacenamiento. Se copiará localmente en Theme Studio Files/.app-settings/ y funcionará sin conexión."
        ), top(10))
        page.addView(actionButton("Elegir imagen de fondo", true) { chooseBackground() }, top(12))
        if (hasBackground) {
            page.addView(actionButton("Quitar imagen de fondo", false) { clearBackground() }, top(10))
        }
        page.addView(sectionTitle(tr("INFORMACIÓN Y CRÉDITOS")), top(24))
        page.addView(actionButton(tr("Guía de uso"), false) { showUsageGuide() }, top(10))
        page.addView(actionButton(tr("Acerca de PS4 Theme Studio"), true) { showAboutCredits() }, top(9))
        page.addView(sectionTitle("ALMACENAMIENTO"), top(24))
        page.addView(infoCard("Carpeta principal", themeStudioDir().absolutePath), top(10))
        page.addView(label("Proyectos: Theme Files/ · GP4: GP4 Theme Files/ · PKG: PKG Themes/ · Audio: VAG Files/VAG Music Theme/ (KVAG) y VAG Files/VAG Navigation/ (VAGp). Los archivos anteriores se copian sin borrar el original.", 12, palette().muted), top(18))
        setContentView(wrap(page))
    }

    private fun showUsageGuide() {
        val message = """${tr("PS4 Theme Studio Mobile permite crear y preparar temas estáticos de PS4 directamente desde Android.")}

${tr("1. Crea o abre un proyecto desde la pantalla principal.")}
${tr("2. Configura PIC1_PNG e ICON0_PNG en el editor de imágenes. Puedes recortar, mover, ampliar y usar escalado entero para pixel art.")}
${tr("3. Personaliza colores, iconos y recursos gráficos disponibles.")}
${tr("4. En Audio, convierte música compatible a KVAG/ATRAC9 y sonidos de navegación a VAGp. La vista previa AT9 se decodifica localmente.")}
${tr("5. Revisa el proyecto y genera GP4 o PKG. Mantén una copia de seguridad de tus archivos originales.")}

${tr("La aplicación funciona sin conexión después de instalarse. La compatibilidad final del tema debe comprobarse en una PS4 compatible.")}"""
        val view = TextView(this).apply { text = message; textSize = 14f; setTextColor(palette().text); setPadding(dp(18), dp(12), dp(18), dp(12)) }
        val scroll = ScrollView(this).apply { addView(view) }
        dialogBuilder().setTitle(tr("Guía de uso")).setView(scroll).setPositiveButton(tr("Cerrar"), null).show()
    }

    private fun showAboutCredits() {
        val message = """PS4 Theme Studio Mobile
${tr("Versión")}: $APP_VERSION

${tr("Creador")}: Metal Sonic JH

${tr("Descripción")}
${tr("Herramienta Android offline para crear, personalizar y generar paquetes de temas estáticos de PS4. Proyecto independiente, no oficial y no afiliado, respaldado ni aprobado por Sony Interactive Entertainment.")}

${tr("Créditos y componentes de terceros")}
• LibAtrac9 — Alex Barney — licencia MIT (decodificador ATRAC9).
• PS5 AT9 Converter — BlackBearReloaded — componentes y port del codificador sujetos a GPL-3.0-or-later.
• Code on the Go / Android NDK / Android Gradle Plugin — herramientas de compilación.
• Open-source contributors and upstream projects credited in THIRD_PARTY_NOTICES.md.

${tr("Licencias")}
${tr("Los componentes de terceros conservan sus autores y licencias. Consulta THIRD_PARTY_NOTICES.md y las licencias incluidas en el código fuente para los términos completos.")}

${tr("Autoría")}
${tr("PS4 Theme Studio Mobile y su integración Android son desarrollados por Metal Sonic JH. No se debe presentar el proyecto original como creación propia ni retirar sus avisos de autoría. Esta atribución no reemplaza ni modifica las licencias de terceros.")}

GitHub: github.com/metal-sonic-jh/PS4-Theme-Studio-Mobile"""
        val view = TextView(this).apply { text = message; textSize = 13f; setTextColor(palette().text); setPadding(dp(18), dp(12), dp(18), dp(12)) }
        val scroll = ScrollView(this).apply { addView(view) }
        dialogBuilder().setTitle(tr("Acerca de PS4 Theme Studio")).setView(scroll).setPositiveButton(tr("Cerrar"), null).show()
    }

    private fun showPalettePicker() {
        val currentKey = preferences().getString(KEY_PALETTE, "ocean") ?: "ocean"
        val names = palettes.map { it.name }.toTypedArray()
        val selected = palettes.indexOfFirst { it.key == currentKey }.coerceAtLeast(0)
        dialogBuilder()
            .setTitle("Combinación de colores")
            .setSingleChoiceItems(names, selected) { dialog, which ->
                preferences().edit()
                    .putString(KEY_PALETTE, palettes[which].key)
                    .remove(KEY_CUSTOM_ACCENT)
                    .remove(KEY_CUSTOM_BG)
                    .apply()
                dialog.dismiss()
                applySystemBars()
                showSettings()
            }
            .setNegativeButton("Cancelar", null)
            .show()
    }

    private fun showHexColorDialog(title: String, preferenceKey: String, currentColor: Int) {
        val input = EditText(this).apply {
            hint = "#58D6FF"
            setSingleLine(true)
            inputType = InputType.TYPE_CLASS_TEXT
            setText(String.format(Locale.ROOT, "#%06X", 0xFFFFFF and currentColor))
        }
        dialogBuilder()
            .setTitle(title)
            .setMessage("Escribe un color hexadecimal, por ejemplo #58D6FF.")
            .setView(input)
            .setNegativeButton("Cancelar", null)
            .setNeutralButton("Restablecer") { _, _ ->
                preferences().edit().remove(preferenceKey).apply()
                applySystemBars()
                showSettings()
            }
            .setPositiveButton("Guardar") { _, _ ->
                val raw = input.text.toString().trim()
                try {
                    Color.parseColor(raw)
                    preferences().edit().putString(preferenceKey, raw).apply()
                    applySystemBars()
                    showSettings()
                } catch (_: Exception) {
                    toast("Color no válido. Usa el formato #RRGGBB o #AARRGGBB.")
                    showSettings()
                }
            }
            .show()
    }

    private fun chooseBackground() {
        launchImagePicker(PICK_BACKGROUND)
    }

    private fun saveBackground(uri: Uri) {
        val displayName = queryDisplayName(uri) ?: "app_background.img"
        val dir = File(themeStudioDir(), ".app-settings")
        if (!dir.exists() && !dir.mkdirs()) throw IllegalStateException("No se pudo crear .app-settings")
        val sourceTemp = File(dir, "background.source.tmp")
        val outputTemp = File(dir, "background.output.tmp")
        val destination = File(dir, "background.png")
        val backup = File(dir, "background.backup.tmp")
        copySelectedImage(uri, sourceTemp)
        if (sourceTemp.length() > MAX_BACKGROUND_BYTES) { sourceTemp.delete(); throw IllegalStateException("La imagen supera el límite de 30 MiB.") }
        val bounds = BitmapFactory.Options().apply { inJustDecodeBounds = true }
        BitmapFactory.decodeFile(sourceTemp.absolutePath, bounds)
        // The app wallpaper is a phone-format portrait image. Small images are accepted
        // and upscaled to 1080x2340; strict minimums remain enforced for PS4 assets.
        val wallpaperWidth = 1080
        val wallpaperHeight = 2340
        val decoded = try { decodeGalleryBitmap(sourceTemp, wallpaperWidth, wallpaperHeight) } catch (e: Exception) { sourceTemp.delete(); throw e }
        showImageCropDialog(decoded.bitmap, wallpaperWidth, wallpaperHeight, "Encuadrar fondo del teléfono", onCancel = { decoded.bitmap.recycle(); sourceTemp.delete() }) { cropped, _ ->
            try {
                saveBitmapPng(cropped, outputTemp)
                verifySavedPng(outputTemp, wallpaperWidth, wallpaperHeight)
                if (backup.exists()) backup.delete()
                if (destination.exists() && !destination.renameTo(backup)) throw IllegalStateException("No se pudo proteger el fondo anterior.")
                if (!outputTemp.renameTo(destination)) {
                    if (backup.exists()) backup.renameTo(destination)
                    throw IllegalStateException("No se pudo guardar el fondo.")
                }
                val oldPath = preferences().getString(KEY_BACKGROUND_FILE, null)
                preferences().edit().putString(KEY_BACKGROUND_FILE, destination.absolutePath).apply()
                if (oldPath != null && oldPath != destination.absolutePath) File(oldPath).delete()
                backup.delete()
                showSettings()
                toast("Fondo vertical guardado y optimizado correctamente.")
            } catch (e: Exception) {
                outputTemp.delete(); if (!destination.exists() && backup.exists()) backup.renameTo(destination)
                toast("No se pudo guardar el fondo: ${e.message}"); showSettings()
            } finally {
                cropped.recycle(); decoded.bitmap.recycle(); sourceTemp.delete(); outputTemp.delete()
                if (backup.exists() && destination.isFile) backup.delete()
            }
        }
    }

    private fun clearBackground() {
        val old = preferences().getString(KEY_BACKGROUND_FILE, null)
        preferences().edit().remove(KEY_BACKGROUND_FILE).apply()
        if (old != null) File(old).delete()
        showSettings()
        toast("Imagen de fondo eliminada.")
    }

    private fun chooseImage() {
        if (activeProject == null) return
        launchImagePicker(PICK_IMAGE)
    }

    private fun launchSoundPicker(target: SoundAssetTarget) {
        if (target.extension.equals("at9", true)) showAudioBrowser(AudioBrowserMode.AT9_IMPORT, target)
        else showAudioBrowser(AudioBrowserMode.VAGP_IMPORT, target)
    }

    private fun showNativeAudioBuildHelp() {
        dialogBuilder()
            .setTitle("Motor ATRAC9 no instalado")
            .setMessage(
                "No se pudo iniciar el convertidor ATRAC9. Comprueba que la aplicación esté instalada correctamente y vuelve a intentarlo."
            )
            .setPositiveButton("Entendido", null)
            .show()
    }

    private fun showNativeVagBuildHelp() {
        dialogBuilder()
            .setTitle("Motor de audio VAG no instalado")
            .setMessage(
                "No se pudo iniciar el convertidor VAG. Comprueba que la aplicación esté instalada correctamente y vuelve a intentarlo."
            )
            .setPositiveButton("Entendido", null)
            .show()
    }

    private fun launchMp3Picker() {
        if (!NativeVagEngine.isAvailable()) {
            showNativeVagBuildHelp()
            return
        }
        showAudioBrowser(AudioBrowserMode.MP3_KVAG)
    }

    private fun launchNavigationMp3Picker() {
        if (!NativeVagEngine.isAvailable()) {
            showNativeVagBuildHelp()
            return
        }
        showAudioBrowser(AudioBrowserMode.MP3_VAGP)
    }

    private fun launchKvagPicker() {
        if (!NativeAudioEngine.isAvailable()) {
            showNativeAudioBuildHelp()
            return
        }
        showAudioBrowser(AudioBrowserMode.KVAG_IMPORT)
    }

    private fun openAudioInputStream(uri: Uri) = if (uri.scheme == "file") {
        val path = uri.path ?: throw IllegalStateException("No se pudo abrir el archivo seleccionado.")
        FileInputStream(File(path))
    } else {
        contentResolver.openInputStream(uri)
    }

    private fun scanAudioFiles(directory: File, mode: AudioBrowserMode): List<File> {
        if (!runCatching { directory.isDirectory && directory.canRead() }.getOrDefault(false)) return emptyList()
        val extensions = when (mode) {
            AudioBrowserMode.MP3_KVAG, AudioBrowserMode.MP3_VAGP -> setOf("mp3")
            AudioBrowserMode.AT9_IMPORT -> setOf("at9")
            AudioBrowserMode.KVAG_IMPORT -> setOf("vag", "kvag")
            AudioBrowserMode.VAGP_IMPORT -> setOf("vag")
        }
        val result = ArrayList<File>()
        val pending = java.util.ArrayDeque<Pair<File, Int>>()
        pending.add(directory to 0)
        var visited = 0
        while (pending.isNotEmpty() && visited < 10000 && result.size < 3000) {
            val (folder, depth) = pending.removeFirst()
            val children = runCatching { folder.listFiles() }.getOrNull() ?: continue
            for (child in children) {
                visited++
                if (visited >= 10000) break
                if (child.isFile && child.extension.lowercase(Locale.ROOT) in extensions) {
                    val compatible = when (mode) {
                        AudioBrowserMode.AT9_IMPORT -> runCatching { validateAt9File(child) }.isSuccess
                        AudioBrowserMode.KVAG_IMPORT -> runCatching { validateKvagInput(child) }.isSuccess
                        AudioBrowserMode.VAGP_IMPORT -> runCatching { validateVagpInput(child) }.isSuccess
                        AudioBrowserMode.MP3_KVAG, AudioBrowserMode.MP3_VAGP -> isMp3File(child)
                    }
                    if (compatible) result.add(child)
                } else if (child.isDirectory && depth < 4 && !child.name.startsWith(".")) {
                    pending.add(child to depth + 1)
                }
            }
        }
        return result.sortedWith(compareByDescending<File> { it.lastModified() }
            .thenBy { it.name.lowercase(Locale.ROOT) })
    }


    private fun isMp3File(file: File): Boolean {
        return try {
            if (!file.isFile || file.length() < 4L) return false
            RandomAccessFile(file, "r").use { raf ->
            val prefix = ByteArray(minOf(10L, raf.length()).toInt())
            raf.readFully(prefix)
            var offset = 0L
            if (prefix.size >= 10 && String(prefix, 0, 3, Charsets.US_ASCII) == "ID3") {
                val tagSize = ((prefix[6].toInt() and 0x7f) shl 21) or
                    ((prefix[7].toInt() and 0x7f) shl 14) or
                    ((prefix[8].toInt() and 0x7f) shl 7) or (prefix[9].toInt() and 0x7f)
                offset = 10L + tagSize
                if (prefix[5].toInt() and 0x10 != 0) offset += 10L // ID3v2.4 footer
            }
            val limit = minOf(raf.length() - 3L, offset + 8192L)
            val header = ByteArray(3)
            while (offset <= limit) {
                raf.seek(offset)
                raf.readFully(header)
                val b0 = header[0].toInt() and 0xff
                val b1 = header[1].toInt() and 0xff
                val b2 = header[2].toInt() and 0xff
                val version = (b1 ushr 3) and 0x03
                val layer = (b1 ushr 1) and 0x03
                val bitrateIndex = (b2 ushr 4) and 0x0f
                val sampleRateIndex = (b2 ushr 2) and 0x03
                if (b0 == 0xff && (b1 and 0xe0) == 0xe0 && version != 1 && layer != 0 &&
                    bitrateIndex in 1..14 && sampleRateIndex != 3)
                    return@use true
                offset++
            }
                false
            }
        } catch (_: Exception) { false }
    }

    private fun audioBrowserFolder(mode: AudioBrowserMode): File = when (mode) {
        AudioBrowserMode.MP3_KVAG, AudioBrowserMode.MP3_VAGP, AudioBrowserMode.AT9_IMPORT -> downloadsDir()
        AudioBrowserMode.KVAG_IMPORT -> vagMusicThemeDir()
        AudioBrowserMode.VAGP_IMPORT -> vagNavigationDir()
    }

    private fun audioBrowserTitle(mode: AudioBrowserMode): String = when (mode) {
        AudioBrowserMode.MP3_KVAG -> "Buscar MP3 para convertir a KVAG"
        AudioBrowserMode.MP3_VAGP -> "Buscar MP3 para sonidos de navegación"
        AudioBrowserMode.AT9_IMPORT -> "Buscar música ATRAC9"
        AudioBrowserMode.KVAG_IMPORT -> "Buscar KVAG para convertir a ATRAC9"
        AudioBrowserMode.VAGP_IMPORT -> "Buscar VAGp para sonidos de navegación"
    }

    private fun audioBrowserFormatLabel(mode: AudioBrowserMode): String = when (mode) {
        AudioBrowserMode.MP3_KVAG -> "MP3 · Música de tema"
        AudioBrowserMode.MP3_VAGP -> "MP3 · Efectos de navegación"
        AudioBrowserMode.AT9_IMPORT -> "ATRAC9 · Música de tema"
        AudioBrowserMode.KVAG_IMPORT -> "KVAG / IMA SSI · Música de tema"
        AudioBrowserMode.VAGP_IMPORT -> "VAGp / HEVAG · Navegación"
    }

    private fun showAudioBrowser(
        mode: AudioBrowserMode,
        target: SoundAssetTarget? = null,
        keepReturnPage: Boolean = false,
        preserveSelection: Boolean = false
    ) {
        if (!hasStorageAccess()) {
            showPermissionOrHome()
            return
        }
        if (!keepReturnPage) audioBrowserReturnPage = currentPageKey
        stopAudioPreview()
        audioBrowserMode = mode
        audioBrowserTarget = target
        if (!preserveSelection) audioBrowserSelectedFiles.clear()
        val folder = audioBrowserFolder(mode)
        if (mode == AudioBrowserMode.KVAG_IMPORT || mode == AudioBrowserMode.VAGP_IMPORT) {
            if (!ensureStorageLayout()) {
                toast("No se pudo preparar la biblioteca de audio.")
                return
            }
        }
        val pageKey = "audio_browser:${mode.name}"
        currentPageKey = pageKey
        val scanToken = ++audioBrowserScanGeneration
        var files: List<File> = emptyList()
        var scanComplete = false

        val page = basePage()
        addTopBar(page, audioBrowserTitle(mode))
        page.addView(actionButton("‹  Volver", false) { leaveAudioBrowser() }, top(8))
        page.addView(subtitle(audioBrowserFormatLabel(mode)), top(8))
        page.addView(label("Carpeta: ${folder.absolutePath}", 10, palette().muted), top(3))
        page.addView(infoCard(
            "Biblioteca filtrada",
            "Solo se muestran archivos compatibles. El orden va del más reciente al más antiguo."
        ), top(10))
        if (mode == AudioBrowserMode.AT9_IMPORT) {
            page.addView(infoCard(
                "Nota sobre la vista previa ATRAC9",
                "La vista previa utiliza el decodificador ATRAC9 nativo incluido en Theme Studio. No depende del códec multimedia del teléfono."
            ), top(7))
        }
        val search = EditText(this).apply {
            hint = tr("Buscar por nombre...")
            textSize = 14f
            setSingleLine(true)
            isEnabled = false
            setTextColor(palette().text)
            setHintTextColor(palette().muted)
            setPadding(dp(14), dp(12), dp(14), dp(12))
            background = GradientDrawable().apply {
                cornerRadius = dp(14).toFloat()
                setColor(palette().card)
                setStroke(dp(1), palette().stroke)
            }
        }
        page.addView(search, top(12))
        val status = label("Escaneando archivos compatibles...", 12, palette().muted)
        page.addView(status, top(9))
        val previewStatus = label("", 11, palette().accent)
        audioPreviewStatus = previewStatus
        page.addView(previewStatus, top(3))
        val stopPreview = actionButton("■  ${tr("Detener muestra")}", false) {
            stopAudioPreview()
            audioPreviewStatus?.text = tr("Vista previa detenida")
        }.apply { visibility = View.GONE }
        audioPreviewStopButton = stopPreview
        page.addView(stopPreview, top(4))
        val selectedCount = label("Seleccionados: ${audioBrowserSelectedFiles.size}", 12, palette().muted)
        val multiSelect = mode == AudioBrowserMode.MP3_VAGP
        val convertSelected: Button? = if (multiSelect) actionButton("Convertir seleccionados (${audioBrowserSelectedFiles.size})", true) {
                val selected = audioBrowserSelectedFiles.mapNotNull { path ->
                    val file = File(path)
                    if (file.isFile) Uri.fromFile(file) to file.name else null
                }
                if (selected.isEmpty()) toast("Selecciona uno o varios archivos MP3.")
                else {
                    stopAudioPreview()
                    startMp3ToVagpBatchConversion(selected)
                }
            }.apply { isEnabled = audioBrowserSelectedFiles.isNotEmpty() } else null
        if (multiSelect) {
            page.addView(selectedCount, top(5))
            convertSelected?.let { page.addView(it, top(8)) }
        }
        val results = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        page.addView(results, top(8))

        fun renderResults(query: String) {
            results.removeAllViews()
            if (!scanComplete) return
            val filtered = files.filter { file ->
                file.name.contains(query, ignoreCase = true) ||
                    file.parentFile?.name?.contains(query, ignoreCase = true) == true
            }
            status.text = tr("Archivos encontrados: ${filtered.size}")
            if (filtered.isEmpty()) {
                results.addView(infoCard(
                    if (files.isEmpty()) "No hay archivos compatibles en esta carpeta" else "No se encontraron archivos",
                    when {
                        files.isEmpty() -> "Copia tus archivos compatibles en la carpeta indicada y vuelve a abrir esta biblioteca."
                        else -> "Prueba con otro nombre o elimina el texto de búsqueda."
                    }
                ), top(8))
                return
            }
            for (file in filtered) {
                val card = LinearLayout(this).apply {
                    orientation = LinearLayout.VERTICAL
                    setPadding(dp(13), dp(11), dp(13), dp(11))
                    background = GradientDrawable().apply {
                        cornerRadius = dp(15).toFloat()
                        setColor(palette().card)
                        setStroke(dp(1), palette().stroke)
                    }
                }
                card.addView(label(file.name, 14, palette().text, true))
                val relative = runCatching { file.relativeTo(downloadsDir()).invariantSeparatorsPath }
                    .getOrDefault(file.parent ?: "")
                card.addView(label(
                    "$relative\n${formatAudioFileSize(file.length())} · ${formatAudioDate(file.lastModified())}",
                    11, palette().muted
                ), top(3))
                val buttons = LinearLayout(this).apply {
                    orientation = LinearLayout.HORIZONTAL
                    gravity = Gravity.CENTER_VERTICAL
                }
                buttons.addView(actionButton("▶  Escuchar muestra", false) {
                    startAudioPreview(file, mode)
                }, LinearLayout.LayoutParams(0, dp(42), 1f))
                if (multiSelect) {
                    val check = CheckBox(this).apply {
                        text = tr("Seleccionar")
                        textSize = 12f
                        setTextColor(palette().text)
                        isChecked = audioBrowserSelectedFiles.contains(file.absolutePath)
                        setOnCheckedChangeListener { _, checked ->
                            if (checked) audioBrowserSelectedFiles.add(file.absolutePath)
                            else audioBrowserSelectedFiles.remove(file.absolutePath)
                            selectedCount.text = tr("Seleccionados: ${audioBrowserSelectedFiles.size}")
                            convertSelected?.apply {
                                text = tr("Convertir seleccionados (${audioBrowserSelectedFiles.size})")
                                isEnabled = audioBrowserSelectedFiles.isNotEmpty()
                            }
                        }
                    }
                    buttons.addView(check, LinearLayout.LayoutParams(-2, dp(44)))
                } else {
                    buttons.addView(actionButton("Usar este audio", true) {
                        stopAudioPreview()
                        selectAudioBrowserFile(file, mode, target)
                    }, LinearLayout.LayoutParams(-2, dp(42)).apply { leftMargin = dp(7) })
                }
                card.addView(buttons, top(8))
                results.addView(card, top(7))
            }
        }

        search.addTextChangedListener(object : TextWatcher {
            override fun beforeTextChanged(s: CharSequence?, start: Int, count: Int, after: Int) = Unit
            override fun onTextChanged(s: CharSequence?, start: Int, before: Int, count: Int) =
                renderResults(s?.toString().orEmpty())
            override fun afterTextChanged(s: Editable?) = Unit
        })
        setContentView(wrap(page))

        Thread {
            val scanned = runCatching { scanAudioFiles(folder, mode) }.getOrDefault(emptyList())
            runOnUiThread {
                if (scanToken != audioBrowserScanGeneration || currentPageKey != pageKey || isFinishing) return@runOnUiThread
                files = scanned
                scanComplete = true
                val available = files.mapTo(HashSet<String>()) { it.absolutePath }
                audioBrowserSelectedFiles.retainAll(available)
                search.isEnabled = true
                status.text = tr("Archivos encontrados: ${files.size}")
                selectedCount.text = tr("Seleccionados: ${audioBrowserSelectedFiles.size}")
                convertSelected?.apply {
                    text = tr("Convertir seleccionados (${audioBrowserSelectedFiles.size})")
                    isEnabled = audioBrowserSelectedFiles.isNotEmpty()
                }
                renderResults(search.text?.toString().orEmpty())
            }
        }.start()
    }

    private fun formatAudioFileSize(bytes: Long): String = when {
        bytes >= 1024L * 1024L -> String.format(Locale.getDefault(), "%.2f MB", bytes / (1024.0 * 1024.0))
        bytes >= 1024L -> String.format(Locale.getDefault(), "%.1f KB", bytes / 1024.0)
        else -> "$bytes bytes"
    }

    private fun formatAudioDate(timestamp: Long): String =
        java.text.DateFormat.getDateTimeInstance(java.text.DateFormat.MEDIUM, java.text.DateFormat.SHORT).format(java.util.Date(timestamp))

    private fun leaveAudioBrowser() {
        stopAudioPreview()
        when (audioBrowserReturnPage) {
            "audio_music" -> showMusicAudioConverter()
            "audio_navigation" -> showNavigationAudioConverter()
            else -> {
                val project = activeProject
                if (project != null && isValidProject(project)) openProject(project) else showHome()
            }
        }
    }

    private fun selectAudioBrowserFile(file: File, mode: AudioBrowserMode, target: SoundAssetTarget?) {
        val uri = Uri.fromFile(file)
        when (mode) {
            AudioBrowserMode.MP3_KVAG -> startMp3ToKvagConversion(activeProject, uri, file.name)
            AudioBrowserMode.MP3_VAGP -> Unit
            AudioBrowserMode.AT9_IMPORT, AudioBrowserMode.VAGP_IMPORT -> {
                val project = activeProject ?: run { toast("Abre un tema antes de importar audio."); return }
                val soundTarget = target ?: return
                try { validateSoundAsset(file, soundTarget) } catch (_: Exception) {
                    toast("El audio no coincide con el formato requerido.")
                    return
                }
                val existing = File(project, "sound/${soundTarget.outputName}")
                if (existing.exists()) {
                    dialogBuilder().setTitle("Reemplazar ${soundTarget.title.lowercase(Locale.ROOT)}")
                        .setMessage("El archivo seleccionado se copiará como sound/${soundTarget.outputName}. ¿Deseas reemplazar el actual?")
                        .setNegativeButton("Cancelar", null)
                        .setPositiveButton("Reemplazar") { _, _ -> importSoundAsset(project, soundTarget, uri, file.name) }
                        .show()
                } else importSoundAsset(project, soundTarget, uri, file.name)
            }
            AudioBrowserMode.KVAG_IMPORT -> {
                val project = activeProject ?: run { toast("Abre un tema antes de convertir audio."); return }
                showAudioImportOptions(project, uri, file.name)
            }
        }
    }

    private fun startAudioPreview(file: File, mode: AudioBrowserMode) {
        stopAudioPreview()
        val token = audioPreviewGeneration
        audioPreviewStatus?.text = tr("Preparando muestra...")
        Thread {
            var previewFile: File? = null
            try {
                if (mode == AudioBrowserMode.KVAG_IMPORT || mode == AudioBrowserMode.VAGP_IMPORT || mode == AudioBrowserMode.AT9_IMPORT) {
                    val decodedPreview = File(cacheDir, "audio_preview_${System.currentTimeMillis()}.wav")
                    previewFile = decodedPreview
                    when (mode) {
                        AudioBrowserMode.KVAG_IMPORT -> AudioPreviewDecoder.kvagToWave(file, decodedPreview)
                        AudioBrowserMode.VAGP_IMPORT -> AudioPreviewDecoder.vagpToWave(file, decodedPreview)
                        AudioBrowserMode.AT9_IMPORT -> {
                            val result = NativeAudioEngine.decodeAt9File(
                                file.absolutePath,
                                decodedPreview.absolutePath,
                                12
                            )
                            if (!result.startsWith("OK|")) {
                                throw IllegalStateException(result.removePrefix("ERROR|"))
                            }
                        }
                        else -> Unit
                    }
                }
                val source = previewFile ?: file
                runOnUiThread {
                    if (token != audioPreviewGeneration) { previewFile?.delete(); return@runOnUiThread }
                    try {
                        val player = MediaPlayer()
                        audioPreviewPlayer = player
                        audioPreviewTemp = previewFile
                        player.setOnPreparedListener {
                            audioPreviewStatus?.text = tr("Reproduciendo muestra")
                            audioPreviewStopButton?.visibility = View.VISIBLE
                            it.start()
                        }
                        player.setOnCompletionListener {
                            stopAudioPreview()
                            audioPreviewStatus?.text = tr("Vista previa terminada")
                        }
                        player.setOnErrorListener { _, what, extra ->
                            stopAudioPreview()
                            audioPreviewStatus?.text = tr("Android no pudo reproducir este formato en este dispositivo.")
                            toast("No se pudo reproducir la muestra de audio.")
                            true
                        }
                        player.setDataSource(source.absolutePath)
                        player.prepareAsync()
                    } catch (e: Exception) {
                        previewFile?.delete()
                        val detail = e.message?.take(160) ?: e.javaClass.simpleName
                        audioPreviewStatus?.text = tr("No se pudo preparar la vista previa.")
                        toast("No se pudo preparar la muestra: $detail")
                    }
                }
            } catch (e: Exception) {
                previewFile?.delete()
                runOnUiThread {
                    if (token == audioPreviewGeneration) {
                        val detail = e.message?.take(160) ?: e.javaClass.simpleName
                        audioPreviewStatus?.text = tr("No se pudo preparar la vista previa.")
                        toast("No se pudo generar la muestra: $detail")
                    }
                }
            }
        }.start()
    }

    private fun stopAudioPreview() {
        audioPreviewGeneration++
        runCatching { audioPreviewPlayer?.stop() }
        runCatching { audioPreviewPlayer?.reset() }
        runCatching { audioPreviewPlayer?.release() }
        audioPreviewPlayer = null
        audioPreviewTemp?.delete()
        audioPreviewTemp = null
        audioPreviewStopButton?.visibility = View.GONE
    }

    private fun importSoundAsset(project: File, target: SoundAssetTarget, uri: Uri, displayName: String) {
        val progress = dialogBuilder()
            .setTitle("Importando audio")
            .setMessage("Validando y copiando ${target.outputName}. No cierres la aplicación.")
            .setCancelable(false)
            .create()
        progress.show()
        Thread {
            val stamp = System.currentTimeMillis()
            val inputTemp = File(cacheDir, "theme_sound_${stamp}.${target.extension}.source")
            val soundDir = File(project, "sound")
            val targetFile = File(soundDir, target.outputName)
            val staged = File(soundDir, "${target.outputName}.new")
            val backup = File(soundDir, "${target.outputName}.backup")
            var backupCreated = false
            try {
                var total = 0L
                val source = openAudioInputStream(uri)
                    ?: throw IllegalStateException("No se pudo abrir el archivo seleccionado.")
                source.use { input ->
                    FileOutputStream(inputTemp).use { output ->
                        val buffer = ByteArray(32 * 1024)
                        while (true) {
                            val count = input.read(buffer)
                            if (count < 0) break
                            total += count
                            if (total > MAX_SOUND_BYTES)
                                throw IllegalStateException("El audio supera el límite de 100 MiB.")
                            output.write(buffer, 0, count)
                        }
                        output.fd.sync()
                    }
                }
                if (total == 0L) throw IllegalStateException("El archivo seleccionado está vacío.")
                validateSoundAsset(inputTemp, target)

                if (!soundDir.exists() && !soundDir.mkdirs())
                    throw IllegalStateException("No se pudo preparar sound/.")
                if (staged.exists()) staged.delete()
                FileOutputStream(staged).use { output ->
                    inputTemp.inputStream().use { input -> input.copyTo(output) }
                    output.fd.sync()
                }
                if (backup.exists()) backup.delete()
                if (targetFile.exists()) {
                    if (!targetFile.renameTo(backup))
                        throw IllegalStateException("No se pudo proteger el archivo anterior antes de reemplazarlo.")
                    backupCreated = true
                }
                if (!staged.renameTo(targetFile)) {
                    if (backupCreated) backup.renameTo(targetFile)
                    throw IllegalStateException("No se pudo instalar ${target.outputName}.")
                }
                var navigationArchive: File? = null
                try {
                    if (target.isHomeMusic) setHomeMusicEnabled(project, true)
                    else {
                        updateProjectTimestamp(project)
                        if (target.extension == "vag")
                            navigationArchive = runCatching {
                                archiveVagAsset(inputTemp, displayName, vagNavigationDir())
                            }.getOrNull()
                    }
                } catch (e: Exception) {
                    targetFile.delete()
                    if (backupCreated) backup.renameTo(targetFile)
                    throw e
                }
                if (backup.exists()) backup.delete()
                runOnUiThread {
                    progress.dismiss()
                    openProject(project)
                    toast("Audio instalado correctamente.")
                }
            } catch (e: Exception) {
                staged.delete()
                if (backupCreated && backup.exists() && !targetFile.exists()) backup.renameTo(targetFile)
                runOnUiThread {
                    progress.dismiss()
                    toast("No se pudo importar ${target.outputName}: ${e.message}")
                }
            } finally {
                inputTemp.delete()
            }
        }.start()
    }

    private fun sha256(file: File): String {
        val digest = MessageDigest.getInstance("SHA-256")
        file.inputStream().use { input ->
            val buffer = ByteArray(32 * 1024)
            while (true) {
                val count = input.read(buffer)
                if (count < 0) break
                digest.update(buffer, 0, count)
            }
        }
        return digest.digest().joinToString("") { "%02x".format(it) }
    }

    private fun archiveVagAsset(source: File, displayName: String, directory: File): File {
        if (!directory.exists() && !directory.mkdirs())
            throw IllegalStateException("No se pudo crear VAG Files/VAG Navigation/.")
        val sourceDigest = sha256(source)
        val existingCopy = directory.listFiles()?.firstOrNull {
            it.isFile && it.extension.equals("vag", true) && runCatching { sha256(it) == sourceDigest }.getOrDefault(false)
        }
        if (existingCopy != null) return existingCopy
        val destination = uniqueFile(directory, safeImportedName(displayName))
        val temporary = File.createTempFile("vag-navigation-", ".tmp", directory)
        try {
            FileOutputStream(temporary).use { output ->
                source.inputStream().use { input -> input.copyTo(output) }
                output.fd.sync()
            }
            if (!temporary.renameTo(destination))
                throw IllegalStateException("No se pudo archivar el VAG de navegación.")
            return destination
        } finally {
            temporary.delete()
        }
    }

    /** Decodes MP3 with Android MediaCodec and writes a standalone KVAG in the shared music-VAG folder. */
    private fun startMp3ToKvagConversion(project: File?, uri: Uri, displayName: String) {
        if (!NativeVagEngine.isAvailable()) {
            showNativeVagBuildHelp()
            return
        }
        val progress = dialogBuilder()
            .setTitle("Convirtiendo MP3 a KVAG")
            .setMessage("Decodificando MP3 a PCM16 y codificando KVAG/IMA SSI a 44.1 kHz estéreo. No cierres la aplicación.")
            .setCancelable(false)
            .create()
        progress.show()
        Thread {
            var inputTemp: File? = null
            var staged: File? = null
            try {
                val outputDir = vagMusicThemeDir()
                if (!outputDir.exists() && !outputDir.mkdirs())
                    throw IllegalStateException("No se pudo crear VAG Files/VAG Music Theme/.")
                inputTemp = File.createTempFile("theme-mp3-", ".mp3", cacheDir)
                var total = 0L
                val source = openAudioInputStream(uri)
                    ?: throw IllegalStateException("No se pudo abrir el MP3 seleccionado.")
                source.use { input ->
                    FileOutputStream(inputTemp!!).use { output ->
                        val buffer = ByteArray(32 * 1024)
                        while (true) {
                            val count = input.read(buffer)
                            if (count < 0) break
                            total += count
                            if (total > MAX_SOUND_BYTES)
                                throw IllegalStateException("El MP3 supera el límite de 100 MiB.")
                            output.write(buffer, 0, count)
                        }
                        output.fd.sync()
                    }
                }
                if (total == 0L) throw IllegalStateException("El MP3 seleccionado está vacío.")

                val safeSource = safeImportedName(displayName)
                val stem = safeSource.substringBeforeLast('.', safeSource).trim().ifBlank { "music" }
                val target = uniqueFile(outputDir, "$stem.vag")
                staged = File.createTempFile("theme-kvag-", ".partial", outputDir)
                if (!staged!!.delete()) throw IllegalStateException("No se pudo preparar el archivo KVAG temporal.")

                val result = Mp3ToKvagConverter.convertMusicTheme(inputTemp!!, staged!!, cacheDir)
                if (!result.isSuccess())
                    throw IllegalStateException(result.nativeReport.removePrefix("ERROR|").ifBlank { "Falló la conversión MP3 → KVAG." })
                if (!staged!!.isFile || staged!!.length() > MAX_AUDIO_OUTPUT_BYTES)
                    throw IllegalStateException("El KVAG resultante supera 64 MiB o no se generó correctamente.")
                validateKvagInput(staged!!)
                if (!staged!!.renameTo(target))
                    throw IllegalStateException("No se pudo publicar el KVAG en vag music theme/.")
                staged = null

                runOnUiThread {
                    progress.dismiss()
                    if (project != null && isValidProject(project)) openProject(project)
                    else showMusicAudioConverter()
                    toast("Archivo KVAG creado correctamente.")
                }
            } catch (e: Exception) {
                staged?.delete()
                runOnUiThread {
                    progress.dismiss()
                    toast("No se pudo convertir el MP3: ${e.message}")
                }
            } finally {
                inputTemp?.delete()
            }
        }.start()
    }

    private fun startMp3ToVagpBatchConversion(items: List<Pair<Uri, String>>) {
        if (items.isEmpty()) return
        if (!NativeVagEngine.isAvailable()) {
            showNativeVagBuildHelp()
            return
        }
        val progress = dialogBuilder()
            .setTitle("Convirtiendo efectos de navegación")
            .setMessage("0 / ${items.size} archivos · MP3 → PCM16 → VAGp/HEVAG estéreo a 48 kHz")
            .setCancelable(false)
            .create()
        progress.show()
        Thread {
            val created = ArrayList<File>()
            val failures = ArrayList<String>()
            try {
                val outputDir = vagNavigationDir()
                if (!outputDir.exists() && !outputDir.mkdirs())
                    throw IllegalStateException("No se pudo crear VAG Files/VAG Navigation/.")
                items.forEachIndexed { index, item ->
                    val uri = item.first
                    val displayName = item.second
                    var inputTemp: File? = null
                    var staged: File? = null
                    try {
                        inputTemp = File.createTempFile("theme-nav-mp3-", ".mp3", cacheDir)
                        var total = 0L
                        val source = openAudioInputStream(uri)
                            ?: throw IllegalStateException("No se pudo abrir $displayName.")
                        source.use { input ->
                            FileOutputStream(inputTemp!!).use { output ->
                                val buffer = ByteArray(32 * 1024)
                                while (true) {
                                    val count = input.read(buffer)
                                    if (count < 0) break
                                    total += count
                                    if (total > MAX_SOUND_BYTES)
                                        throw IllegalStateException("$displayName supera 100 MiB.")
                                    output.write(buffer, 0, count)
                                }
                                output.fd.sync()
                            }
                        }
                        if (total == 0L) throw IllegalStateException("$displayName está vacío.")
                        val safe = safeImportedName(displayName)
                        val stem = safe.substringBeforeLast('.', safe).trim().ifBlank { "navigation_${index + 1}" }
                        val target = uniqueFile(outputDir, "$stem.vag")
                        staged = File.createTempFile("theme-vagp-", ".partial", outputDir)
                        if (!staged!!.delete()) throw IllegalStateException("No se pudo preparar el VAGp temporal.")
                        val soundName = stem.replace(Regex("[^A-Za-z0-9_]"), "_").take(16).ifBlank { "navigation" }
                        val result = Mp3ToVagpConverter.convertNavigationSound(
                            inputTemp!!, staged!!, cacheDir, soundName
                        )
                        if (!result.isSuccess())
                            throw IllegalStateException(result.nativeReport.removePrefix("ERROR|").ifBlank { "Falló la conversión VAGp." })
                        if (!staged!!.isFile || staged!!.length() < 64L || staged!!.length() > MAX_AUDIO_OUTPUT_BYTES)
                            throw IllegalStateException("El VAGp resultante está vacío, incompleto o supera 64 MiB.")
                        validateVagpInput(staged!!)
                        if (!staged!!.renameTo(target)) throw IllegalStateException("No se pudo guardar ${target.name}.")
                        staged = null
                        created.add(target)
                    } catch (e: Exception) {
                        failures.add("$displayName: ${e.message}")
                    } finally {
                        inputTemp?.delete()
                        staged?.delete()
                    }
                    val done = index + 1
                    runOnUiThread { progress.setMessage("$done / ${items.size} archivos procesados…") }
                }
                runOnUiThread {
                    progress.dismiss()
                    showNavigationAudioConverter()
                    val summary = buildString {
                        append("${tr("Convertidos:")} ${created.size} / ${items.size}.")
                        if (created.isNotEmpty()) append("\n\n").append(created.joinToString("\n") { it.name })
                        if (failures.isNotEmpty()) append("\n\n${tr("No convertidos:")}\n").append(failures.joinToString("\n"))
                    }
                    dialogBuilder().setTitle("Conversión terminada")
                        .setMessage(summary).setPositiveButton("Aceptar", null).show()
                }
            } catch (e: Exception) {
                runOnUiThread {
                    progress.dismiss()
                    toast("No se pudo iniciar la conversión VAGp: ${e.message}")
                }
            }
        }.start()
    }

    private fun showAudioImportOptions(project: File, uri: Uri, displayName: String) {
        val bitrates = listOf(72, 96, 120, 144)
        val panel = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(22), dp(8), dp(22), dp(4))
        }
        panel.addView(label("Bitrate ATRAC9", 13, palette().text, true))
        val bitrate = Spinner(this)
        bitrate.adapter = ArrayAdapter(this, android.R.layout.simple_spinner_dropdown_item,
            bitrates.map { "$it kbps" })
        bitrate.setSelection(bitrates.indexOf(144))
        panel.addView(bitrate, top(4))
        val loop = CheckBox(this).apply {
            text = tr("Repetir la música automáticamente")
            isChecked = true
            setTextColor(palette().text)
        }
        panel.addView(loop, top(8))
        panel.addView(label(
            "Origen: $displayName\nDestino: sound/bgm_home.at9\n" +
                "Se decodifica KVAG/IMA SSI y se codifica ATRAC9 estéreo a 48 kHz. " +
                "Se conserva el nivel original con limitador de pico. VAGp no está soportado por este conversor.",
            11, palette().muted
        ), top(5))

        val dialog = dialogBuilder()
            .setTitle("Convertir VAG (KVAG) a ATRAC9")
            .setView(panel)
            .setNegativeButton("Cancelar", null)
            .setPositiveButton("Convertir", null)
            .create()
        dialog.setOnShowListener {
            dialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener {
                val selectedBitrate = bitrates.getOrElse(bitrate.selectedItemPosition) { 144 }
                val selectedLoop = loop.isChecked
                dialog.dismiss()
                val target = File(project, "sound/bgm_home.at9")
                if (target.exists()) {
                    dialogBuilder()
                        .setTitle("Reemplazar música")
                        .setMessage("Ya existe bgm_home.at9. ¿Deseas sustituirlo por el audio convertido?")
                        .setNegativeButton("Cancelar", null)
                        .setPositiveButton("Reemplazar") { _, _ ->
                            startAudioConversion(project, uri, displayName, selectedBitrate, selectedLoop)
                        }
                        .show()
                } else {
                    startAudioConversion(project, uri, displayName, selectedBitrate, selectedLoop)
                }
            }
        }
        dialog.show()
    }

    private fun startAudioConversion(project: File, uri: Uri, displayName: String,
                                     bitrateKbps: Int, loop: Boolean) {
        if (!NativeAudioEngine.isAvailable()) {
            showNativeAudioBuildHelp()
            return
        }
        val progress = dialogBuilder()
            .setTitle("Convirtiendo música")
            .setMessage("Decodificando KVAG y codificando ATRAC9. No cierres la aplicación.")
            .setCancelable(false)
            .create()
        progress.show()
        Thread {
            val stamp = System.currentTimeMillis()
            val inputTemp = File(cacheDir, "theme_audio_$stamp.vag")
            val encodedTemp = File(cacheDir, "theme_audio_$stamp.at9")
            val soundDir = File(project, "sound")
            val target = File(soundDir, "bgm_home.at9")
            val staged = File(soundDir, "bgm_home.at9.new")
            val backup = File(soundDir, "bgm_home.at9.backup")
            var backupCreated = false
            try {
                var total = 0L
                val source = openAudioInputStream(uri)
                    ?: throw IllegalStateException("No se pudo abrir el archivo seleccionado.")
                source.use { input ->
                    FileOutputStream(inputTemp).use { output ->
                        val buffer = ByteArray(32 * 1024)
                        while (true) {
                            val count = input.read(buffer)
                            if (count < 0) break
                            total += count
                            if (total > MAX_AUDIO_OUTPUT_BYTES)
                                throw IllegalStateException("El audio supera el límite de 64 MiB del motor nativo.")
                            output.write(buffer, 0, count)
                        }
                        output.fd.sync()
                    }
                }
                validateKvagInput(inputTemp)

                val nativeResult = NativeAudioEngine.convertKvagFile(
                    inputTemp.absolutePath, encodedTemp.absolutePath, bitrateKbps, loop
                )
                if (!nativeResult.startsWith("OK|")) {
                    val detail = nativeResult.removePrefix("ERROR|").ifBlank { "Falló el conversor nativo." }
                    throw IllegalStateException(detail)
                }
                validateAt9File(encodedTemp)

                if (!soundDir.exists() && !soundDir.mkdirs())
                    throw IllegalStateException("No se pudo preparar sound/.")
                if (staged.exists()) staged.delete()
                FileOutputStream(staged).use { output ->
                    encodedTemp.inputStream().use { input -> input.copyTo(output) }
                    output.fd.sync()
                }
                if (backup.exists()) backup.delete()
                if (target.exists()) {
                    if (!target.renameTo(backup))
                        throw IllegalStateException("No se pudo proteger la música anterior antes del reemplazo.")
                    backupCreated = true
                }
                if (!staged.renameTo(target)) {
                    if (backupCreated) backup.renameTo(target)
                    throw IllegalStateException("No se pudo instalar bgm_home.at9.")
                }
                try {
                    setHomeMusicEnabled(project, true)
                } catch (e: Exception) {
                    target.delete()
                    if (backupCreated) backup.renameTo(target)
                    throw e
                }
                if (backup.exists()) backup.delete()
                runOnUiThread {
                    progress.dismiss()
                    openProject(project)
                    toast("Música convertida e instalada correctamente.")
                }
            } catch (e: Exception) {
                staged.delete()
                if (backupCreated && backup.exists() && !target.exists()) backup.renameTo(target)
                runOnUiThread {
                    progress.dismiss()
                    toast("No se pudo convertir el audio: ${e.message}")
                }
            } finally {
                inputTemp.delete()
                encodedTemp.delete()
            }
        }.start()
    }

    private fun validateKvagInput(file: File) {
        if (!file.isFile || file.length() < 14L)
            throw IllegalStateException("El archivo KVAG está vacío o incompleto.")
        RandomAccessFile(file, "r").use { raf ->
            val header = ByteArray(14)
            raf.readFully(header)
            if (String(header, 0, 4, Charsets.US_ASCII) != "KVAG")
                throw IllegalStateException(
                    "El conversor solo admite KVAG/IMA SSI (firma KVAG). " +
                        "Este archivo parece VAGp/HEVAG u otro formato y no se puede convertir con este motor."
                )
            val payloadBytes = uint32LittleEndian(header, 4)
            val sampleRate = uint32LittleEndian(header, 8)
            val channels = ((header[12].toInt() and 0xff) or
                ((header[13].toInt() and 0xff) shl 8)) + 1
            if (payloadBytes == 0L || payloadBytes > raf.length() - 14L ||
                sampleRate !in 8000L..192000L || channels !in 1..2)
                throw IllegalStateException("El encabezado KVAG/IMA SSI no es válido o está incompleto.")
        }
    }

    private fun validateSoundAsset(file: File, target: SoundAssetTarget) {
        if (!file.isFile || file.length() < 14L)
            throw IllegalStateException("El archivo está vacío o incompleto.")
        when (target.extension) {
            "at9" -> validateAt9File(file)
            "vag" -> validateVagpInput(file)
            else -> throw IllegalStateException("Formato de audio no admitido.")
        }
    }

    /** ATRAC9 theme music is stored in a RIFF/WAVE extensible container. */
    private fun validateAt9File(file: File) {
        RandomAccessFile(file, "r").use { raf ->
            if (raf.length() < 160L) throw IllegalStateException("El archivo AT9 es demasiado pequeño.")
            val riffHeader = ByteArray(12)
            raf.readFully(riffHeader)
            if (String(riffHeader, 0, 4, Charsets.US_ASCII) != "RIFF" ||
                String(riffHeader, 8, 4, Charsets.US_ASCII) != "WAVE" ||
                uint32LittleEndian(riffHeader, 4) + 8L != raf.length())
                throw IllegalStateException("El archivo no contiene un contenedor RIFF/WAVE ATRAC9 íntegro.")

            var offset = 12L
            var foundFormat = false
            var foundData = false
            while (offset + 8L <= raf.length()) {
                raf.seek(offset)
                val chunkHeader = ByteArray(8)
                raf.readFully(chunkHeader)
                val chunkName = String(chunkHeader, 0, 4, Charsets.US_ASCII)
                val chunkSize = uint32LittleEndian(chunkHeader, 4)
                val payloadStart = offset + 8L
                if (chunkSize > raf.length() - payloadStart)
                    throw IllegalStateException("El archivo AT9 contiene un bloque truncado.")
                when (chunkName) {
                    "fmt " -> {
                        if (foundFormat || chunkSize < 52L)
                            throw IllegalStateException("El bloque ATRAC9 fmt está duplicado o incompleto.")
                        raf.seek(payloadStart)
                        val format = ByteArray(52)
                        raf.readFully(format)
                        fun u16(at: Int): Int = (format[at].toInt() and 0xff) or
                            ((format[at + 1].toInt() and 0xff) shl 8)
                        val atrac9Guid = byteArrayOf(
                            0xd2.toByte(), 0x42, 0xe1.toByte(), 0x47, 0xba.toByte(), 0x36,
                            0x8d.toByte(), 0x4d, 0x88.toByte(), 0xfc.toByte(), 0x61, 0x65,
                            0x4f, 0x8c.toByte(), 0x83.toByte(), 0x6c
                        )
                        val extension = byteArrayOf(
                            0x01, 0x00, 0x00, 0x00, 0xfe.toByte(), 0x74, 0x0b,
                            0xf0.toByte(), 0x00, 0x00, 0x00, 0x00
                        )
                        if (u16(0) != 0xfffe || u16(2) != 2 ||
                            uint32LittleEndian(format, 4) != 48000L ||
                            uint32LittleEndian(format, 8) != 18000L ||
                            u16(12) != 384 || u16(14) != 0 || u16(16) != 34 ||
                            !format.copyOfRange(24, 40).contentEquals(atrac9Guid) ||
                            !format.copyOfRange(40, 52).contentEquals(extension))
                            throw IllegalStateException("El archivo no corresponde al perfil ATRAC9 estéreo de PS4.")
                        foundFormat = true
                    }
                    "data" -> {
                        if (foundData || chunkSize == 0L || chunkSize % 384L != 0L)
                            throw IllegalStateException("El bloque de audio AT9 está vacío, duplicado o desalineado.")
                        foundData = true
                    }
                }
                offset = payloadStart + chunkSize + (chunkSize and 1L)
            }
            if (offset != raf.length() || !foundFormat || !foundData)
                throw IllegalStateException("El archivo no contiene un AT9 PS4 completo y válido.")
        }
    }

    /** Navigation accepts only the PS4 VAGp v2.1 / HEVAG stereo profile, never KVAG. */
    private fun validateVagpInput(file: File) {
        val headerBytes = 48L
        val interleavedFrameBytes = 32L // one 16-byte HEVAG frame per channel
        if (!file.isFile || file.length() < headerBytes + 3L * interleavedFrameBytes)
            throw IllegalStateException("El VAGp no contiene el encabezado estéreo y los bloques mínimos de navegación.")
        RandomAccessFile(file, "r").use { raf ->
            val header = ByteArray(48)
            raf.readFully(header)
            if (String(header, 0, 4, Charsets.US_ASCII) != "VAGp")
                throw IllegalStateException(
                    "La carpeta VAG Navigation solo admite VAGp/HEVAG. KVAG pertenece exclusivamente a VAG Music Theme."
                )
            if (uint32BigEndian(header, 4) != 0x00020001L)
                throw IllegalStateException("El archivo debe usar VAGp v2.1 (HEVAG) para PS4.")
            val dataBytes = uint32BigEndian(header, 12)
            val sampleRate = uint32BigEndian(header, 16)
            if (dataBytes < 3L * interleavedFrameBytes || dataBytes % interleavedFrameBytes != 0L ||
                raf.length() != headerBytes + dataBytes)
                throw IllegalStateException("El tamaño declarado en VAGp no coincide con sus pares de bloques estéreo.")
            if (sampleRate != 48000L || uint32BigEndian(header, 28) != 0x00000200L)
                throw IllegalStateException("El perfil de navegación debe ser VAGp estéreo, 48 kHz y usar el encabezado PS4 esperado.")

            val framesPerChannel = dataBytes / interleavedFrameBytes
            val block = ByteArray(16)
            fun readChannelFrame(frameIndex: Long, channel: Int) {
                raf.seek(headerBytes + frameIndex * interleavedFrameBytes + channel * 16L)
                raf.readFully(block)
            }

            // Reference profile: one empty history frame, HEVAG audio, flag-1 end, flag-7 terminal.
            for (channel in 0..1) {
                readChannelFrame(0L, channel)
                if (block.any { it.toInt() != 0 })
                    throw IllegalStateException("Cada canal VAGp debe comenzar con un bloque de inicialización vacío.")

                // The last coded HEVAG frame carries flag 1 and may contain the final audio samples.
                readChannelFrame(framesPerChannel - 1L, channel)
                if ((block[0].toInt() and 0xff) != 0x00 || (block[1].toInt() and 0xff) != 0x07 ||
                    block.drop(2).any { (it.toInt() and 0xff) != 0x77 })
                    throw IllegalStateException("El bloque terminal flag-7 VAGp/HEVAG no es válido.")

                for (index in 1L until framesPerChannel - 1L) {
                    readChannelFrame(index, channel)
                    val predictor = ((block[0].toInt() ushr 4) and 0x0f) or (block[1].toInt() and 0xf0)
                    val shift = block[0].toInt() and 0x0f
                    val flag = block[1].toInt() and 0x0f
                    val expectedFlag = if (index == framesPerChannel - 2L) 1 else 0
                    if (predictor > 127 || shift > 12 || flag != expectedFlag)
                        throw IllegalStateException("Un bloque contiene un predictor, shift o flag fuera del perfil VAGp/HEVAG.")
                }
            }
        }
    }

    private fun uint32LittleEndian(bytes: ByteArray, offset: Int): Long =
        (bytes[offset].toLong() and 0xffL) or
            ((bytes[offset + 1].toLong() and 0xffL) shl 8) or
            ((bytes[offset + 2].toLong() and 0xffL) shl 16) or
            ((bytes[offset + 3].toLong() and 0xffL) shl 24)

    private fun uint32BigEndian(bytes: ByteArray, offset: Int): Long =
        ((bytes[offset].toLong() and 0xffL) shl 24) or
            ((bytes[offset + 1].toLong() and 0xffL) shl 16) or
            ((bytes[offset + 2].toLong() and 0xffL) shl 8) or
            (bytes[offset + 3].toLong() and 0xffL)

    private fun updateProjectTimestamp(project: File) {
        val manifestFile = File(project, "project.json")
        if (!manifestFile.isFile) return
        val manifest = JSONObject(manifestFile.readText(Charsets.UTF_8))
        manifest.put("updatedUtc", Instant.now().toString())
        val staged = File(project, "project.json.new")
        FileOutputStream(staged).use { output ->
            output.write(manifest.toString(2).toByteArray(Charsets.UTF_8))
            output.fd.sync()
        }
        val backup = File(project, "project.json.backup")
        if (backup.exists()) backup.delete()
        if (!manifestFile.renameTo(backup)) {
            staged.delete()
            throw IllegalStateException("No se pudo proteger project.json.")
        }
        if (!staged.renameTo(manifestFile)) {
            backup.renameTo(manifestFile)
            staged.delete()
            throw IllegalStateException("No se pudo actualizar project.json.")
        }
        backup.delete()
    }

    private fun confirmRemoveSoundAsset(project: File, target: SoundAssetTarget) {
        dialogBuilder()
            .setTitle("Quitar archivo de audio")
            .setMessage("Se eliminará sound/${target.outputName}${if (target.isHomeMusic) " y se desactivará la música de inicio" else ""}. Los demás recursos no cambiarán.")
            .setNegativeButton("Cancelar", null)
            .setPositiveButton("Quitar") { _, _ -> removeSoundAsset(project, target) }
            .show()
    }

    private fun removeSoundAsset(project: File, target: SoundAssetTarget) {
        val targetFile = File(project, "sound/${target.outputName}")
        if (!targetFile.isFile) {
            toast("Este archivo todavía no está configurado.")
            return
        }
        val backup = File(project, "sound/${target.outputName}.remove-backup")
        if (backup.exists()) backup.delete()
        if (!targetFile.renameTo(backup)) {
            toast("No se pudo proteger el archivo antes de quitarlo.")
            return
        }
        try {
            if (target.isHomeMusic) setHomeMusicEnabled(project, false)
            else updateProjectTimestamp(project)
            backup.delete()
            openProject(project)
            toast("Se quitó ${target.outputName}.")
        } catch (e: Exception) {
            if (!targetFile.exists()) backup.renameTo(targetFile)
            toast("No se pudo quitar el audio: ${e.message}")
        }
    }

    private fun showThemePaletteDialog(project: File) {
        val current = readThemeXmlTag(project, "themecolor", "0").toIntOrNull()?.coerceIn(0, 7) ?: 0
        dialogBuilder()
            .setTitle("Color del sistema PS4")
            .setSingleChoiceItems(themePaletteNames.toTypedArray(), current) { dialog, which ->
                try {
                    updateThemeXmlTag(project, "themecolor", which.toString())
                    dialog.dismiss()
                    openProject(project)
                    toast("Paleta del sistema actualizada: ${themePaletteNames[which]}.")
                } catch (e: Exception) {
                    toast("No se pudo guardar el color del sistema: ${e.message}")
                }
            }
            .setNegativeButton("Cancelar", null)
            .show()
    }

    /** Four 0–255 channel sliders provide a native, dependency-free ARGB color picker. */
    private fun showThemeColorPicker(project: File, option: ThemeColorOption) {
        val currentText = readThemeXmlTag(project, option.tag, option.defaultValue)
        val initial = runCatching { Color.parseColor(currentText) }.getOrDefault(Color.WHITE)
        var alpha = Color.alpha(initial)
        var red = Color.red(initial)
        var green = Color.green(initial)
        var blue = Color.blue(initial)

        val content = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(18), dp(8), dp(18), dp(4))
        }
        val preview = View(this).apply {
            background = GradientDrawable().apply {
                cornerRadius = dp(10).toFloat()
                setColor(initial)
                setStroke(dp(1), palette().stroke)
            }
        }
        content.addView(preview, LinearLayout.LayoutParams(-1, dp(46)).apply { bottomMargin = dp(7) })
        val argbValue = label("$currentText · ARGB", 13, palette().accent, true)
        content.addView(argbValue, top(2))

        fun refreshPreview() {
            val color = Color.argb(alpha, red, green, blue)
            preview.background = GradientDrawable().apply {
                cornerRadius = dp(10).toFloat()
                setColor(color)
                setStroke(dp(1), palette().stroke)
            }
            argbValue.text = String.format(Locale.ROOT, "#%02X%02X%02X%02X · ARGB", alpha, red, green, blue)
        }

        fun addChannel(title: String, start: Int, update: (Int) -> Unit) {
            val channelLabel = label("$title: $start", 11, palette().text)
            content.addView(channelLabel, top(5))
            val slider = SeekBar(this).apply {
                max = 255
                progress = start
            }
            slider.setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
                override fun onProgressChanged(seekBar: SeekBar?, progress: Int, fromUser: Boolean) {
                    update(progress)
                    channelLabel.text = "${tr(title)}: $progress"
                    refreshPreview()
                }
                override fun onStartTrackingTouch(seekBar: SeekBar?) = Unit
                override fun onStopTrackingTouch(seekBar: SeekBar?) = Unit
            })
            content.addView(slider, top(0))
        }

        addChannel("Opacidad (A)", alpha) { alpha = it }
        addChannel("Rojo (R)", red) { red = it }
        addChannel("Verde (G)", green) { green = it }
        addChannel("Azul (B)", blue) { blue = it }
        refreshPreview()

        dialogBuilder()
            .setTitle(option.title)
            .setMessage(option.description)
            .setView(ScrollView(this).apply { addView(content) })
            .setNegativeButton("Cancelar", null)
            .setPositiveButton("Guardar color") { _, _ ->
                val value = String.format(Locale.ROOT, "#%02X%02X%02X%02X", alpha, red, green, blue)
                try {
                    updateThemeXmlTag(project, option.tag, value)
                    openProject(project)
                    toast("${option.title} actualizado: $value")
                } catch (e: Exception) {
                    toast("No se pudo guardar el color: ${e.message}")
                }
            }
            .show()
    }

    /** Reads only real XML elements, ignoring similarly named examples inside XML comments. */
    private fun readThemeXmlTag(project: File, tag: String, fallback: String): String {
        val xml = File(project, "theme.xml")
        if (!xml.isFile) return fallback
        val source = xml.readText(Charsets.UTF_8)
        val masked = Regex("(?s)<!--.*?-->").replace(source) { " ".repeat(it.value.length) }
        val pattern = Regex("(?is)<${Regex.escape(tag)}>\\s*(.*?)\\s*</${Regex.escape(tag)}>")
        val match = pattern.find(masked) ?: return fallback
        val range = match.groups[1]?.range ?: return fallback
        if (range.isEmpty()) return fallback
        return source.substring(range.first, range.last + 1).trim().ifBlank { fallback }
    }

    /** Validates and atomically updates one supported theme.xml field without disturbing other settings. */
    private fun updateThemeXmlTag(project: File, tag: String, value: String) {
        val supported = setOf("themecolor") + themeColorOptions.map { it.tag }
        require(tag in supported) { "Campo theme.xml no permitido." }
        if (tag == "themecolor") {
            require(value.toIntOrNull()?.let { it in 0..7 } == true) { "El color del sistema debe estar entre 0 y 7." }
        } else {
            require(Regex("^#[0-9A-Fa-f]{8}$").matches(value)) { "El color debe tener formato ARGB #AARRGGBB." }
        }

        val xml = File(project, "theme.xml")
        if (!xml.isFile) throw IllegalStateException("No se encontró theme.xml.")
        val original = xml.readText(Charsets.UTF_8)
        if (original.length > 1024 * 1024) throw IllegalStateException("theme.xml supera el límite de 1 MiB.")
        val masked = Regex("(?s)<!--.*?-->").replace(original) { " ".repeat(it.value.length) }
        val escapedTag = Regex.escape(tag)
        val fieldPattern = Regex("(?is)<$escapedTag>.*?</$escapedTag>")
        val match = fieldPattern.find(masked)
        val updated = if (match != null) {
            original.substring(0, match.range.first) + "<$tag>$value</$tag>" + original.substring(match.range.last + 1)
        } else {
            val rootClose = Regex("(?is)</theme>").find(masked)
                ?: throw IllegalStateException("El elemento raíz </theme> no existe.")
            original.substring(0, rootClose.range.first) + "    <$tag>$value</$tag>\n" + original.substring(rootClose.range.first)
        }
        if (updated == original) return

        val staged = File(project, "theme.xml.new")
        FileOutputStream(staged).use { output ->
            output.write(updated.toByteArray(Charsets.UTF_8))
            output.fd.sync()
        }
        val backup = File(project, "theme.xml.backup")
        if (backup.exists() && !backup.delete()) {
            staged.delete()
            throw IllegalStateException("No se pudo limpiar la copia de seguridad anterior.")
        }
        if (!xml.renameTo(backup)) {
            staged.delete()
            throw IllegalStateException("No se pudo proteger theme.xml.")
        }
        if (!staged.renameTo(xml)) {
            backup.renameTo(xml)
            staged.delete()
            throw IllegalStateException("No se pudo actualizar theme.xml.")
        }
        backup.delete()
        updateProjectTimestamp(project)
    }

    private fun setHomeMusicEnabled(project: File, enabled: Boolean) {
        val xml = File(project, "theme.xml")
        if (!xml.isFile) throw IllegalStateException("No se encontró theme.xml.")
        val oldText = xml.readText(Charsets.UTF_8)
        val value = if (enabled) "True" else "False"
        val updated = if (Regex("(?is)<homebgm-enable>.*?</homebgm-enable>").containsMatchIn(oldText)) {
            oldText.replace(Regex("(?is)<homebgm-enable>.*?</homebgm-enable>"), "<homebgm-enable>$value</homebgm-enable>")
        } else {
            oldText.replace("</theme>", "    <homebgm-enable>$value</homebgm-enable>\n</theme>")
        }
        if (updated == oldText && !oldText.contains("<homebgm-enable>$value</homebgm-enable>"))
            throw IllegalStateException("No se pudo actualizar homebgm-enable en theme.xml.")
        val staged = File(project, "theme.xml.new")
        FileOutputStream(staged).use { out ->
            out.write(updated.toByteArray(Charsets.UTF_8))
            out.fd.sync()
        }
        val backup = File(project, "theme.xml.backup")
        if (backup.exists()) backup.delete()
        if (!xml.renameTo(backup)) {
            staged.delete()
            throw IllegalStateException("No se pudo proteger theme.xml.")
        }
        if (!staged.renameTo(xml)) {
            backup.renameTo(xml)
            staged.delete()
            throw IllegalStateException("No se pudo actualizar theme.xml.")
        }
        backup.delete()
        val manifestFile = File(project, "project.json")
        if (manifestFile.isFile) {
            runCatching {
                val manifest = JSONObject(manifestFile.readText(Charsets.UTF_8))
                manifest.put("updatedUtc", Instant.now().toString())
                manifestFile.writeText(manifest.toString(2), Charsets.UTF_8)
            }
        }
    }

    @Deprecated("Storage prototype uses the platform document picker for imported images")
    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (requestCode == PICK_NAVIGATION_MP3) {
            if (resultCode != RESULT_OK || data == null) return
            val selected = ArrayList<Pair<Uri, String>>()
            val clip = data.clipData
            if (clip != null) {
                for (i in 0 until clip.itemCount) {
                    val itemUri = clip.getItemAt(i).uri
                    val name = queryDisplayName(itemUri) ?: "navigation_${i + 1}.mp3"
                    if (name.lowercase(Locale.ROOT).endsWith(".mp3")) selected.add(itemUri to name)
                }
            } else {
                val itemUri = data.data
                if (itemUri != null) {
                    val name = queryDisplayName(itemUri) ?: "navigation.mp3"
                    if (name.lowercase(Locale.ROOT).endsWith(".mp3")) selected.add(itemUri to name)
                }
            }
            if (selected.isEmpty()) toast("No se seleccionaron archivos MP3 válidos.")
            else startMp3ToVagpBatchConversion(selected)
            return
        }
        if (resultCode != RESULT_OK) {
            if (requestCode == PICK_THEME_ASSET) pendingAssetTarget = null
            return
        }
        val uri = data?.data ?: run {
            if (requestCode == PICK_THEME_ASSET) pendingAssetTarget = null
            return
        }

        if (requestCode == PICK_AUDIO_MP3) {
            val project = activeProject
            val displayName = queryDisplayName(uri) ?: "music.mp3"
            if (!displayName.lowercase(Locale.ROOT).endsWith(".mp3")) {
                toast("Selecciona un archivo con extensión .mp3.")
                return
            }
            if (!NativeVagEngine.isAvailable()) {
                showNativeVagBuildHelp()
                return
            }
            startMp3ToKvagConversion(project, uri, displayName)
            return
        }

        if (requestCode == PICK_AUDIO_KVAG) {
            val project = activeProject ?: return
            val displayName = queryDisplayName(uri) ?: "audio.vag"
            val lowerName = displayName.lowercase(Locale.ROOT)
            if (!lowerName.endsWith(".vag") && !lowerName.endsWith(".kvag")) {
                toast("Selecciona un archivo .vag o .kvag con contenedor KVAG.")
                return
            }
            if (!NativeAudioEngine.isAvailable()) {
                showNativeAudioBuildHelp()
                return
            }
            showAudioImportOptions(project, uri, displayName)
            return
        }

        val soundTarget = soundAssetTargets.firstOrNull { it.requestCode == requestCode }
        if (soundTarget != null) {
            val project = activeProject ?: return
            val displayName = queryDisplayName(uri) ?: "audio.${soundTarget.extension}"
            if (!displayName.lowercase(Locale.ROOT).endsWith(".${soundTarget.extension}")) {
                toast("Selecciona un archivo con extensión .${soundTarget.extension} para ${soundTarget.outputName}.")
                return
            }
            val existing = File(project, "sound/${soundTarget.outputName}")
            if (existing.exists()) {
                dialogBuilder()
                    .setTitle("Reemplazar ${soundTarget.title.lowercase(Locale.ROOT)}")
                    .setMessage("El archivo seleccionado se copiará como sound/${soundTarget.outputName}. ¿Deseas reemplazar el actual?")
                    .setNegativeButton("Cancelar", null)
                    .setPositiveButton("Reemplazar") { _, _ -> importSoundAsset(project, soundTarget, uri, displayName) }
                    .show()
            } else {
                importSoundAsset(project, soundTarget, uri, displayName)
            }
            return
        }

        if (requestCode == PICK_BACKGROUND) {
            try {
                saveBackground(uri)
                showSettings()
                toast("Imagen de fondo guardada. La aplicación ya puede mostrarla sin conexión.")
            } catch (e: Exception) {
                toast("No se pudo guardar el fondo: ${e.message}")
                showSettings()
            }
            return
        }

        if (requestCode == PICK_THEME_ICON || requestCode == PICK_DEMO_IMAGE) {
            val project = activeProject ?: return
            try {
                importPackageMetadataImage(project, uri, requestCode == PICK_THEME_ICON)
            } catch (e: Exception) {
                toast("No se pudo guardar la imagen del paquete: ${e.message}")
                openProject(project)
            }
            return
        }

        if (requestCode == PICK_THEME_ASSET) {
            val project = activeProject ?: return
            try {
                importThemeAsset(project, uri)
            } catch (e: Exception) {
                toast("No se pudo guardar el recurso: ${e.message}")
                pendingAssetTarget = null
                openProject(project)
            }
            return
        }

        if (requestCode != PICK_IMAGE) return
        val project = activeProject ?: return
        try {
            val displayName = queryDisplayName(uri) ?: "image_${System.currentTimeMillis()}.png"
            val safeName = safeImportedName(displayName)
            val imports = File(project, "imports")
            if (!imports.exists() && !imports.mkdirs()) throw IllegalStateException("No se pudo crear imports/")
            val dest = uniqueFile(imports, safeName)
            try {
                val input = contentResolver.openInputStream(uri) ?: throw IllegalStateException("No se pudo leer la imagen seleccionada.")
                var total = 0L
                input.use { source ->
                    FileOutputStream(dest).use { output ->
                        val buffer = ByteArray(64 * 1024)
                        while (true) {
                            val count = source.read(buffer)
                            if (count < 0) break
                            total += count
                            if (total > MAX_IMPORT_BYTES) throw IllegalStateException("La imagen supera el límite de 100 MiB.")
                            output.write(buffer, 0, count)
                        }
                        output.fd.sync()
                    }
                }
                updateManifestImport(project, dest.name, total)
            } catch (e: Exception) {
                dest.delete()
                throw e
            }
            openProject(project)
            toast("Archivo importado a la carpeta del proyecto.")
        } catch (e: Exception) {
            toast("No se pudo importar el archivo: ${e.message}")
        }
    }

    private fun queryDisplayName(uri: Uri): String? =
        contentResolver.query(uri, arrayOf(OpenableColumns.DISPLAY_NAME), null, null, null)?.use { cursor ->
            if (cursor.moveToFirst()) cursor.getString(0) else null
        }

    private fun safeImportedName(input: String): String {
        val base = input.substringAfterLast('/').substringAfterLast('\\')
        val safe = base.replace(Regex("[^A-Za-z0-9._ -]"), "_").trim().trim('.')
        return safe.take(100).ifEmpty { "import_${System.currentTimeMillis()}.bin" }
    }

    private fun uniqueFile(dir: File, name: String): File {
        val original = File(dir, name)
        if (!original.exists()) return original
        val dot = name.lastIndexOf('.')
        val stem = if (dot > 0) name.substring(0, dot) else name
        val ext = if (dot > 0) name.substring(dot) else ""
        var i = 2
        while (true) {
            val candidate = File(dir, "${stem}_$i$ext")
            if (!candidate.exists()) return candidate
            i++
        }
    }

    private fun updateManifestImport(project: File, filename: String, size: Long) {
        val manifestFile = File(project, "project.json")
        val manifest = JSONObject(manifestFile.readText(Charsets.UTF_8))
        val imports = manifest.optJSONArray("imports") ?: JSONArray()
        imports.put(JSONObject().put("file", "imports/$filename").put("bytes", size))
        manifest.put("imports", imports)
        manifest.put("updatedUtc", Instant.now().toString())
        manifestFile.writeText(manifest.toString(2), Charsets.UTF_8)
    }

    private fun findProjects(root: File): List<File> =
        root.listFiles()?.filter { it.isDirectory && isValidProject(it) }
            ?.sortedByDescending { it.lastModified() } ?: emptyList()

    private fun isValidProject(dir: File): Boolean =
        dir.isDirectory && File(dir, "project.json").isFile &&
            runCatching { readManifest(dir).optString("format") == "ps4-theme-studio-project" }.getOrDefault(false)

    private fun readManifest(dir: File): JSONObject =
        runCatching { JSONObject(File(dir, "project.json").readText(Charsets.UTF_8)) }.getOrElse { JSONObject() }

    private fun treeText(project: File): String {
        val entries = ArrayList<String>()
        project.listFiles()?.sortedBy { it.name }?.forEach { child ->
            entries.add(if (child.isDirectory) "📁 ${child.name}/" else "📄 ${child.name}  (${child.length()} bytes)")
            if (child.isDirectory && child.name in listOf("sce_sys", "sound", "texture", "imports")) {
                child.listFiles()?.sortedBy { it.name }?.forEach { nested ->
                    entries.add("   ${if (nested.isDirectory) "📁" else "📄"} ${child.name}/${nested.name}${if (nested.isFile) "  (${nested.length()} bytes)" else "/"}")
                }
            }
        }
        entries.add("")
        entries.add(if (gp4OutputDir(project).isDirectory) "GP4 Theme Files/${project.name}/: manifiestos y PFS generados" else "GP4 Theme Files/${project.name}/: todavía no generado")
        entries.add(if (pkgOutputDir(project).isDirectory && pkgOutputDir(project).listFiles()?.isNotEmpty() == true) "PKG Themes/${project.name}/: candidatos PKG generados" else "PKG Themes/${project.name}/: todavía no generado")
        entries.add(if (File(project, "sce_sys/param.sfo").isFile) "sce_sys/param.sfo: archivo PSF binario presente" else "sce_sys/param.sfo: pendiente de generar")
        entries.add("project.json e imports/ son datos privados del editor y se excluyen del GP4.")
        return entries.joinToString("\n")
    }

    private fun defaultThemeXml(name: String): String {
        val label = name.lowercase(Locale.ROOT).replace(Regex("[^a-z0-9_-]+"), "-").trim('-').take(64).ifEmpty { "custom-theme" }
        return """<?xml version="1.0" encoding="utf-8"?>
<theme>
    <format-version>4.0</format-version>
    <themecolor>0</themecolor>
    <label>$label</label>
    <fontcolor>#FFFFFFFF</fontcolor>
    <fontshadowcolor>#FF000000</fontshadowcolor>
    <focuscolor>#FF1E9BFF</focuscolor>
    <homescreen-dimmer>#00FFFFFF</homescreen-dimmer>
    <functionscreen-dimmer>#00FFFFFF</functionscreen-dimmer>
    <titlename-dimmer>#00FFFFFF</titlename-dimmer>
    <homebgm-enable>False</homebgm-enable>
</theme>
"""
    }

    /**
     * Small accordion card used by the theme editor. It keeps secondary controls
     * out of the way while preserving every existing action and its behavior.
     */
    private fun collapsibleSection(
        heading: String,
        description: String,
        initiallyExpanded: Boolean = false
    ): Pair<LinearLayout, LinearLayout> {
        val panel = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(12), dp(9), dp(12), dp(10))
            background = GradientDrawable().apply {
                cornerRadius = dp(14).toFloat()
                setColor(palette().card)
                setStroke(dp(1), palette().stroke)
            }
        }
        val header = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            isClickable = true
            isFocusable = true
        }
        val labels = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            layoutParams = LinearLayout.LayoutParams(0, -2, 1f)
        }
        labels.addView(label(heading, 13, palette().text, true))
        labels.addView(label(description, 10, palette().muted), top(1))
        val sectionStateKey = "$currentPageKey::$heading"
        val isInitiallyExpanded = expandedSectionStates[sectionStateKey] ?: initiallyExpanded
        val indicator = TextView(this).apply {
            text = if (isInitiallyExpanded) "⌃" else "⌄"
            textSize = 22f
            gravity = Gravity.CENTER
            setTextColor(palette().accent)
            setPadding(dp(10), 0, dp(2), 0)
            contentDescription = tr(if (isInitiallyExpanded) "Contraer sección" else "Expandir sección")
        }
        header.addView(labels)
        header.addView(indicator, LinearLayout.LayoutParams(dp(30), dp(34)))
        val body = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(0, dp(8), 0, 0)
            visibility = if (isInitiallyExpanded) View.VISIBLE else View.GONE
        }
        header.setOnClickListener {
            val expand = body.visibility != View.VISIBLE
            expandedSectionStates[sectionStateKey] = expand
            body.visibility = if (expand) View.VISIBLE else View.GONE
            indicator.text = if (expand) "⌃" else "⌄"
            indicator.contentDescription = tr(if (expand) "Contraer sección" else "Expandir sección")
        }
        panel.addView(header)
        panel.addView(body)
        return Pair(panel, body)
    }

    private fun basePage(): LinearLayout {
        content = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            layoutDirection = if ((preferences().getString(KEY_APP_LANGUAGE, "es") ?: "es") == "ar") View.LAYOUT_DIRECTION_RTL else View.LAYOUT_DIRECTION_LTR
            setPadding(dp(20), dp(22), dp(20), dp(32))
            setBackgroundColor(Color.TRANSPARENT)
        }
        return content
    }

    /** Layered root so a selected image stays behind a dim overlay and scrollable app content. */
    private fun wrap(view: View): FrameLayout {
        val p = palette()
        val root = FrameLayout(this).apply { setBackgroundColor(p.background) }
        val backgroundPath = preferences().getString(KEY_BACKGROUND_FILE, null)
        val backgroundFile = backgroundPath?.let { File(it) }
        if (backgroundFile != null && backgroundFile.isFile) {
            val image = ImageView(this).apply {
                scaleType = ImageView.ScaleType.CENTER_CROP
                setImageBitmap(decodeBackground(backgroundFile))
                contentDescription = tr("Imagen de fondo de la aplicación")
            }
            root.addView(image, FrameLayout.LayoutParams(-1, -1))
            val shade = View(this).apply { setBackgroundColor(Color.argb(158, 0, 0, 0)) }
            root.addView(shade, FrameLayout.LayoutParams(-1, -1))
        }
        val pageKey = currentPageKey
        val restoreY = scrollPositions[pageKey] ?: 0
        val scroll = ScrollView(this).apply {
            isFillViewport = true
            setBackgroundColor(Color.TRANSPARENT)
            addView(view, FrameLayout.LayoutParams(-1, -2))
            setOnScrollChangeListener { _, _, y, _, _ -> scrollPositions[pageKey] = y }
            post { scrollTo(0, restoreY.coerceAtLeast(0)) }
        }
        root.addView(scroll, FrameLayout.LayoutParams(-1, -1))
        return root
    }

    private fun decodeBackground(file: File): android.graphics.Bitmap? {
        return try {
            val bounds = BitmapFactory.Options().apply { inJustDecodeBounds = true }
            BitmapFactory.decodeFile(file.absolutePath, bounds)
            var sample = 1
            while (bounds.outWidth / sample > 1600 || bounds.outHeight / sample > 1600) sample *= 2
            val options = BitmapFactory.Options().apply { inSampleSize = sample.coerceAtLeast(1) }
            BitmapFactory.decodeFile(file.absolutePath, options)
        } catch (_: Exception) {
            null
        }
    }

    private fun title(text: String) = label(text, 27, palette().text, true).apply { setPadding(0, dp(8), 0, dp(4)) }
    private fun subtitle(text: String) = label(text, 14, palette().muted)
    private fun sectionTitle(text: String) = label(text, 12, palette().accent, true)

    private fun label(text: String, size: Int, color: Int, bold: Boolean = false) = TextView(this).apply {
        this.text = tr(text)
        textSize = size.toFloat()
        setTextColor(color)
        if (bold) setTypeface(typeface, Typeface.BOLD)
        setPadding(0, dp(3), 0, dp(3))
        setTextIsSelectable(true)
    }

    private fun actionButton(text: String, filled: Boolean, onClick: () -> Unit) = Button(this).apply {
        this.text = tr(text)
        isAllCaps = false
        textSize = 15f
        setTextColor(if (filled) Color.BLACK else palette().accent)
        background = GradientDrawable().apply {
            cornerRadius = dp(14).toFloat()
            setColor(if (filled) palette().accent else palette().card)
            if (!filled) setStroke(dp(1), palette().stroke)
        }
        setPadding(dp(12), dp(9), dp(12), dp(9))
        setOnClickListener { onClick() }
    }

    private fun infoCard(heading: String, body: String) = LinearLayout(this).apply {
        orientation = LinearLayout.VERTICAL
        setPadding(dp(15), dp(12), dp(15), dp(12))
        background = GradientDrawable().apply {
            cornerRadius = dp(16).toFloat()
            setColor(palette().card)
            setStroke(dp(1), palette().stroke)
        }
        addView(label(heading, 14, palette().text, true))
        addView(label(body, 12, palette().muted).apply { setTextIsSelectable(true) }, top(4))
    }

    private fun decodeProjectThumbnail(file: File, maxDimension: Int): Bitmap? = try {
        val bounds = BitmapFactory.Options().apply { inJustDecodeBounds = true }
        BitmapFactory.decodeFile(file.absolutePath, bounds)
        var sample = 1
        while (bounds.outWidth / sample > maxDimension || bounds.outHeight / sample > maxDimension) sample *= 2
        BitmapFactory.decodeFile(file.absolutePath, BitmapFactory.Options().apply {
            inSampleSize = sample.coerceAtLeast(1)
            inPreferredConfig = Bitmap.Config.RGB_565
        })
    } catch (_: Exception) { null }

    private fun showProjectOptions(anchor: View, project: File) {
        val popup = PopupMenu(ContextThemeWrapper(this, R.style.ThemeStudioPopup), anchor)
        popup.menu.add(tr("✎  Cambiar nombre")).setOnMenuItemClickListener {
            showRenameProjectDialog(project)
            true
        }
        popup.menu.add(tr("⌫  Eliminar tema")).setOnMenuItemClickListener {
            dialogBuilder()
                .setTitle("Eliminar tema")
                .setMessage("Se eliminará «${readManifest(project).optString("themeName", project.name)}» y todos sus archivos. Esta acción no se puede deshacer.")
                .setNegativeButton("Cancelar", null)
                .setPositiveButton("Eliminar") { _, _ ->
                    if (project.deleteRecursively()) {
                        if (activeProject == project) activeProject = null
                        toast("Tema eliminado.")
                        showHome()
                    } else toast("No se pudo eliminar el tema completo.")
                }
                .show()
            true
        }
        popup.show()
    }

    private fun showRenameProjectDialog(project: File) {
        val manifest = readManifest(project)
        val input = EditText(this).apply {
            setText(manifest.optString("themeName", project.name))
            setSelection(text.length)
            inputType = InputType.TYPE_CLASS_TEXT or InputType.TYPE_TEXT_FLAG_CAP_SENTENCES
            setSingleLine(true)
        }
        dialogBuilder()
            .setTitle("Cambiar nombre del tema")
            .setView(input)
            .setNegativeButton("Cancelar", null)
            .setPositiveButton("Guardar") { _, _ ->
                val name = input.text.toString().trim().replace(Regex("\\s+"), " ")
                if (name.isBlank() || name.length > 64 || name.any { it == '/' || it == '\\' }) {
                    toast("Escribe un nombre válido de hasta 64 caracteres.")
                } else {
                    manifest.put("themeName", name).put("updatedUtc", Instant.now().toString())
                    val meta = manifest.optJSONObject("packageMetadata") ?: JSONObject()
                    meta.put("title", name)
                    manifest.put("packageMetadata", meta)
                    File(project, "project.json").writeText(manifest.toString(2), Charsets.UTF_8)
                    val xml = File(project, "theme.xml")
                    if (xml.isFile) runCatching { xml.writeText(xml.readText(Charsets.UTF_8).replace(Regex("(?is)<title>.*?</title>"), "<title>${name.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")}</title>"), Charsets.UTF_8) }
                    val sfo = File(project, "sce_sys/param.sfo")
                    val sfoStatus = if (sfo.isFile) regenerateParamSfo(project, showToast = false) else "OK|SFO pendiente"
                    if (sfoStatus.startsWith("OK|")) toast("Nombre del tema actualizado.")
                    else toast("Nombre actualizado, pero no se pudo refrescar PARAM.SFO: ${sfoStatus.removePrefix("ERROR|")}")
                    if (activeProject == project) openProject(project) else showHome()
                }
            }
            .show()
    }

    /** Compact theme card with demo artwork and the package icon. */
    private fun projectCard(name: String, path: String, updated: String, onClick: () -> Unit) =
        LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(12), dp(10), dp(12), dp(10))
            background = GradientDrawable().apply {
                cornerRadius = dp(14).toFloat()
                setColor(palette().card)
                setStroke(dp(1), palette().stroke)
            }
            val project = File(path)
            val preview = File(project, "sce_sys/pic1.png")
            val icon = File(project, "sce_sys/icon0.png")
            val row = LinearLayout(this@MainActivity).apply {
                orientation = LinearLayout.HORIZONTAL
                gravity = Gravity.CENTER_VERTICAL
            }
            val demo = ImageView(this@MainActivity).apply {
                scaleType = ImageView.ScaleType.CENTER_CROP
                contentDescription = tr("Vista previa de $name")
                if (preview.isFile) setImageBitmap(decodeProjectThumbnail(preview, 640))
                else setBackgroundColor(palette().stroke)
            }
            row.addView(demo, LinearLayout.LayoutParams(0, dp(64), 1f))
            val logo = ImageView(this@MainActivity).apply {
                scaleType = ImageView.ScaleType.FIT_CENTER
                contentDescription = tr("Icono de $name")
                if (icon.isFile) setImageBitmap(decodeProjectThumbnail(icon, 256))
                else setBackgroundColor(palette().stroke)
            }
            row.addView(logo, LinearLayout.LayoutParams(dp(52), dp(52)).apply { leftMargin = dp(8) })
            addView(row)
            val titleRow = LinearLayout(this@MainActivity).apply {
                orientation = LinearLayout.HORIZONTAL
                gravity = Gravity.CENTER_VERTICAL
            }
            titleRow.addView(label(name, 15, palette().text, true), LinearLayout.LayoutParams(0, -2, 1f))
            val more = actionButton("⋮", false) { }.apply {
                textSize = 22f
                minimumWidth = dp(42)
                contentDescription = tr("Opciones de $name")
                setPadding(dp(4), 0, dp(4), 0)
            }
            more.setOnClickListener { showProjectOptions(more, project) }
            titleRow.addView(more, LinearLayout.LayoutParams(dp(42), dp(38)))
            addView(titleRow, top(4))
            addView(label("Actualizado: ${updated.ifBlank { "sin fecha" }}", 10, palette().muted), top(1))
            addView(actionButton("Abrir tema", true, onClick), top(7))
        }

    private fun showError() {
        val page = basePage()
        addTopBar(page, "PS4 Theme Studio", showSettingsButton = false)
        page.addView(title("No se pudo completar la operación"), top(14))
        page.addView(infoCard(
            "Aviso",
            "Comprueba los permisos de almacenamiento y el espacio disponible, y vuelve a intentarlo."
        ), top(16))
        page.addView(actionButton("Reintentar", true) { showPermissionOrHome() }, top(16))
        setContentView(wrap(page))
    }

    private fun top(dpValue: Int) = LinearLayout.LayoutParams(-1, -2).apply { topMargin = dp(dpValue) }
    private fun dp(value: Int): Int = (value * resources.displayMetrics.density).toInt()
    /** App-wide notification: anchored below the status bar, then slides upward and disappears. */
    private fun toast(message: String) {
        val isError = message.startsWith("ERROR|", true) ||
            message.contains("no se pudo", true) || message.contains("no se pudieron", true) ||
            message.contains("no se puede", true) || message.contains("falló", true) ||
            message.contains("error", true) || message.contains("inválido", true) ||
            message.contains("inválida", true) || message.contains("no se encontró", true)
        // Never display exception text, native-engine output, debug tokens or filesystem paths.
        val safeMessage = if (isError) "No se pudo completar la operación. Inténtalo de nuevo." else message
        val translated = tr(safeMessage)
        runOnUiThread {
            val decor = window.decorView as? FrameLayout ?: return@runOnUiThread
            notificationHideTask?.let { notificationHandler.removeCallbacks(it) }
            activeNotification?.let { old ->
                (old.parent as? FrameLayout)?.removeView(old)
                activeNotification = null
            }

            val p = palette()
            val accent = if (isError) 0xFFFF7777.toInt() else p.accent
            val card = LinearLayout(this).apply {
                orientation = LinearLayout.HORIZONTAL
                gravity = Gravity.CENTER_VERTICAL
                setPadding(dp(16), dp(12), dp(18), dp(12))
                elevation = dp(12).toFloat()
                background = GradientDrawable().apply {
                    cornerRadius = dp(18).toFloat()
                    setColor(p.card)
                    setStroke(dp(1), accent)
                }
                addView(TextView(this@MainActivity).apply {
                    text = if (isError) "!" else "✓"
                    textSize = 19f
                    gravity = Gravity.CENTER
                    setTypeface(typeface, Typeface.BOLD)
                    setTextColor(accent)
                }, LinearLayout.LayoutParams(dp(28), dp(28)))
                addView(TextView(this@MainActivity).apply {
                    text = translated
                    textSize = 13f
                    maxLines = 3
                    ellipsize = android.text.TextUtils.TruncateAt.END
                    setTextColor(p.text)
                    setPadding(dp(10), 0, 0, 0)
                }, LinearLayout.LayoutParams(0, -2, 1f))
            }
            val params = FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT,
                FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.TOP or Gravity.CENTER_HORIZONTAL
            ).apply {
                leftMargin = dp(14)
                rightMargin = dp(14)
                topMargin = dp(38)
            }
            card.alpha = 0f
            card.translationY = -dp(24).toFloat()
            decor.addView(card, params)
            activeNotification = card
            card.animate().alpha(1f).translationY(0f).setDuration(220).start()

            val hideTask = Runnable {
                if (activeNotification === card) {
                    card.animate().alpha(0f).translationY(-dp(24).toFloat()).setDuration(260)
                        .withEndAction {
                            (card.parent as? FrameLayout)?.removeView(card)
                            if (activeNotification === card) activeNotification = null
                        }.start()
                }
            }
            notificationHideTask = hideTask
            notificationHandler.postDelayed(hideTask, 2800L)
        }
    }
}
