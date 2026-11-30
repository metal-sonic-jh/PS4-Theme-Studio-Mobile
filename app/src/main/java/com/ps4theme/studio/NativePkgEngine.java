package com.ps4theme.studio;

import android.util.Log;

/** Native ARM64 foundation for PS4 theme SFO and GP4 generation. */
public final class NativePkgEngine {
    private static final boolean LOADED;
    private static final String LOAD_ERROR;

    static {
        boolean loaded = false;
        String error = null;
        try {
            System.loadLibrary("themepkg");
            loaded = true;
        } catch (UnsatisfiedLinkError | SecurityException e) {
            error = e.getMessage() == null ? e.getClass().getSimpleName() : e.getMessage();
            Log.e("NativePkgEngine", "Error cargando libthemepkg.so", e);
        }
        LOADED = loaded;
        LOAD_ERROR = error;
    }

    private NativePkgEngine() {}

    public static boolean isAvailable() { return LOADED; }
    public static String availabilityError() { return LOAD_ERROR == null ? "" : LOAD_ERROR; }

    /** Returns the native engine ABI version, or -1 when the library is unavailable. */
    public static int version() {
        if (!LOADED) return -1;
        try {
            return nativeVersion();
        } catch (UnsatisfiedLinkError e) {
            Log.e("NativePkgEngine", "La biblioteca no contiene el ABI esperado", e);
            return -1;
        }
    }

    private static String engineCompatibilityError() {
        if (!LOADED) return "ERROR|No se pudo cargar libthemepkg.so: " + availabilityError();
        int abi = version();
        if (abi < 6) return "ERROR|Motor nativo desactualizado. Recompila libthemepkg.so con el parche Q27 (ABI 6 requerido).";
        return null;
    }

    /** Creates a real PSF 1.1 binary file at <themeRoot>/sce_sys/param.sfo. */
    public static String generateParamSfo(String themeRoot, String title, String titleId,
                                          String contentId, String provider) {
        String compatibilityError = engineCompatibilityError();
        if (compatibilityError != null) return compatibilityError;
        if (isBlank(themeRoot) || isBlank(title) || isBlank(titleId) ||
                isBlank(contentId) || isBlank(provider))
            return "ERROR|Faltan datos para generar PARAM.SFO.";
        if (!isValidTitleId(titleId.trim().toUpperCase(java.util.Locale.ROOT)) ||
                !isValidContentId(contentId.trim().toUpperCase(java.util.Locale.ROOT),
                        titleId.trim().toUpperCase(java.util.Locale.ROOT)))
            return "ERROR|Title ID/Content ID no válidos o no coinciden.";
        try {
            return nativeGenerateParamSfo(themeRoot, title,
                    titleId.trim().toUpperCase(java.util.Locale.ROOT),
                    contentId.trim().toUpperCase(java.util.Locale.ROOT), provider);
        } catch (UnsatisfiedLinkError e) {
            Log.e("NativePkgEngine", "Falta la función JNI de PARAM.SFO", e);
            return "ERROR|La biblioteca instalada no incluye el generador PARAM.SFO. Recompila libthemepkg.so Q27.";
        }
    }

    /** Creates a PS4-theme GP4 manifest after validating the existing PARAM.SFO. */
    public static String generateGp4(String themeRoot, String gp4Output, String contentId) {
        String compatibilityError = engineCompatibilityError();
        if (compatibilityError != null) return compatibilityError;
        if (isBlank(themeRoot) || isBlank(gp4Output) || isBlank(contentId))
            return "ERROR|Faltan rutas o Content ID.";
        if (!isValidContentId(contentId.trim().toUpperCase(java.util.Locale.ROOT), null))
            return "ERROR|El Content ID debe tener el formato PS4 de 36 caracteres.";
        try {
            return nativeGenerateGp4(themeRoot, gp4Output, contentId.trim().toUpperCase(java.util.Locale.ROOT));
        } catch (UnsatisfiedLinkError e) {
            Log.e("NativePkgEngine", "Falta la función JNI de GP4", e);
            return "ERROR|La biblioteca instalada no incluye el generador GP4. Recompila libthemepkg.so Q27.";
        }
    }


    /** Builds the unsigned, unencrypted inner PFS image for a PS4 system theme. */
    public static String buildInnerPfs(String themeRoot, String pfsOutput) {
        String compatibilityError = engineCompatibilityError();
        if (compatibilityError != null) return compatibilityError;
        if (isBlank(themeRoot) || isBlank(pfsOutput))
            return "ERROR|Falta la ruta del proyecto o del PFS de salida.";
        try {
            return nativeBuildInnerPfs(themeRoot, pfsOutput);
        } catch (UnsatisfiedLinkError e) {
            Log.e("NativePkgEngine", "Falta la función JNI de PFS interno", e);
            return "ERROR|La biblioteca instalada no incluye el constructor PFS interno. Recompila libthemepkg.so Q27.";
        }
    }

    /** Builds the signed/encrypted outer-PFS intermediate from the selected theme project. */
    public static String buildOuterPfs(String themeRoot, String pfsOutput, String contentId) {
        String compatibilityError = engineCompatibilityError();
        if (compatibilityError != null) return compatibilityError;
        if (isBlank(themeRoot) || isBlank(pfsOutput) || isBlank(contentId))
            return "ERROR|Faltan rutas o Content ID para PFS externo.";
        if (!isValidContentId(contentId.trim().toUpperCase(java.util.Locale.ROOT), null))
            return "ERROR|El Content ID debe tener el formato PS4 de 36 caracteres.";
        try {
            return nativeBuildOuterPfs(themeRoot, pfsOutput, contentId.trim().toUpperCase(java.util.Locale.ROOT));
        } catch (UnsatisfiedLinkError e) {
            Log.e("NativePkgEngine", "Falta la función JNI de PFS externo", e);
            return "ERROR|La biblioteca instalada no incluye la integración PFS externo. Recompila libthemepkg.so Q27.";
        }
    }

    /** Builds and atomically exports a verified debug/fPKG candidate from a real theme project. */
    public static String buildPkgCandidate(String themeRoot, String outerPfsPath,
                                           String outputPkgPath, String contentId) {
        String compatibilityError = engineCompatibilityError();
        if (compatibilityError != null) return compatibilityError;
        if (isBlank(themeRoot) || isBlank(outerPfsPath) || isBlank(outputPkgPath) || isBlank(contentId))
            return "ERROR|Faltan rutas o Content ID para generar el PKG.";
        if (!isValidContentId(contentId.trim().toUpperCase(java.util.Locale.ROOT), null))
            return "ERROR|El Content ID debe tener el formato PS4 de 36 caracteres.";
        try {
            return nativeBuildPkgCandidate(themeRoot, outerPfsPath, outputPkgPath, contentId.trim().toUpperCase(java.util.Locale.ROOT));
        } catch (UnsatisfiedLinkError e) {
            Log.e("NativePkgEngine", "Falta la función JNI de PKG candidato", e);
            return "ERROR|La biblioteca no incluye el generador PKG Q27. Recompila libthemepkg.so Q27.";
        }
    }

    private static boolean isBlank(String value) {
        return value == null || value.trim().isEmpty();
    }

    private static boolean isValidTitleId(String value) {
        return value != null && value.matches("[A-Z]{4}[0-9]{5}");
    }

    private static boolean isValidContentId(String value, String expectedTitleId) {
        if (value == null || value.length() != 36 ||
                !value.matches("[A-Z0-9]{6}-[A-Z]{4}[0-9]{5}_00-[A-Z0-9]{16}")) return false;
        return expectedTitleId == null || value.substring(7, 16).equals(expectedTitleId);
    }

    private static native int nativeVersion();
    private static native String nativeGenerateParamSfo(String themeRoot, String title,
            String titleId, String contentId, String provider);
    private static native String nativeGenerateGp4(String themeRoot, String gp4Output, String contentId);
    private static native String nativeBuildInnerPfs(String themeRoot, String pfsOutput);
    private static native String nativeBuildOuterPfs(String themeRoot, String pfsOutput, String contentId);
    private static native String nativeBuildPkgCandidate(String themeRoot, String outerPfsPath,
            String outputPkgPath, String contentId);
}
