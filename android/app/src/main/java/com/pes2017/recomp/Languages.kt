package com.pes2017.recomp

import androidx.appcompat.app.AppCompatDelegate
import androidx.core.os.LocaleListCompat

/**
 * The languages the interface is offered in: English and Arabic, and nothing
 * else. The PES 2017 menu's LANGUAGE page is the model; its list is cut down
 * to the two the app is maintained in.
 *
 * The choice is kept by AppCompat itself (`autoStoreLocales` in the
 * manifest), so it survives a restart and is applied before any screen is
 * built -- including the game process, which reads the same stored value.
 * A stored tag that is not one of the two (an older build, a hand-edited
 * preference) reads as English rather than as an untranslated screen.
 */
object Languages {

    const val ENGLISH = "en"
    const val ARABIC = "ar"

    /** The order the LANGUAGE page lists them in. */
    val offered: List<String> = listOf(ENGLISH, ARABIC)

    /**
     * The only two tags this app answers with. A regional tag ("ar-SA") is the
     * same language, and anything else is English: the page cannot show a
     * third choice, so no third choice may come out of it either.
     *
     * Pure, and the JVM test calls it.
     */
    fun normalise(tag: String?): String {
        val language = tag?.trim()?.lowercase()?.substringBefore('-')?.substringBefore('_')
        return if (language == ARABIC) ARABIC else ENGLISH
    }

    /** What the interface is drawn in now. */
    fun current(): String {
        val locales = AppCompatDelegate.getApplicationLocales()
        if (locales.isEmpty) return ENGLISH
        return normalise(locales.toLanguageTags())
    }

    /** Switches the whole app to [code]; AppCompat recreates the screens. */
    fun apply(code: String) {
        val tag = normalise(code)
        if (!AppCompatDelegate.getApplicationLocales().isEmpty &&
            AppCompatDelegate.getApplicationLocales().toLanguageTags() == tag
        ) {
            return
        }
        AppCompatDelegate.setApplicationLocales(LocaleListCompat.forLanguageTags(tag))
    }

    /**
     * First run, or a preference that no longer names a language: English, the
     * language every string in `values/` is written in. Called once from the
     * Application so a phone set to something else still opens on a screen
     * that is actually translated.
     */
    fun ensureDefault() {
        if (AppCompatDelegate.getApplicationLocales().isEmpty) apply(ENGLISH)
    }
}
