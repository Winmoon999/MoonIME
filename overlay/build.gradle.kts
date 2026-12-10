// Modified by Winmoon in 2026; see NOTICE.md for a summary of the changes.
// Copyright 2026 Winmoon (modifications), same license as the original file.
plugins {
    alias(libs.plugins.android.application) apply false
    alias(libs.plugins.android.library) apply false
    alias(libs.plugins.aboutlibraries) apply false
    alias(libs.plugins.ksp) apply false
    alias(libs.plugins.kotlin.jvm) apply false
    alias(libs.plugins.kotlin.serialization) apply false
    alias(libs.plugins.kotlin.parcelize) apply false
}

tasks.register("clean", Delete::class) {
    delete(rootProject.layout.buildDirectory)
}

// Personal build: after assembleDebug / assembleRelease, copy the produced APK into <root>/apk/zhuyinkb
// as "<AppName>_v<version>_mmdd_hhmm.apk". Only adds files, never deletes anything in apk/.
val apkStamp: String = java.time.LocalDateTime.now()
    .format(java.time.format.DateTimeFormatter.ofPattern("MMdd_HHmm"))

subprojects {
    afterEvaluate {
        val appName = when (path) {
            ":app" -> "MoonIME"
            ":plugin:chewing" -> "MoonIMEChewing"
            ":plugin:anthy" -> "MoonIMEAnthy"
            else -> null
        }
        if (appName != null) {
            val apkRoot = layout.buildDirectory.get().asFile.resolve("outputs/apk")
            val destDir = rootProject.layout.projectDirectory.asFile.resolve("apk").resolve("zhuyinkb")
            val stamp = apkStamp
            listOf("Debug", "Release").forEach { variant ->
                tasks.matching { it.name == "assemble$variant" }.configureEach {
                    doLast {
                        val variantDir = apkRoot.resolve(variant.lowercase())
                        val apks = variantDir.listFiles { f -> f.extension == "apk" }.orEmpty()
                        destDir.mkdirs()
                        apks.forEach { apk ->
                            val ver = Regex("-(\\d+\\.\\d+\\.\\d+)-").find(apk.name)?.groupValues?.get(1) ?: "0"
                            val dest = destDir.resolve("${appName}_v${ver}_${stamp}.apk")
                            apk.copyTo(dest, overwrite = true)
                            println("APK copied -> ${dest.absolutePath}")
                        }
                    }
                }
            }
        }
    }
}
