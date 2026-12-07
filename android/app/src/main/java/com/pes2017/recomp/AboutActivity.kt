package com.pes2017.recomp

import android.content.Intent
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.view.View
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import kotlin.concurrent.thread

/**
 * What the build is and where it comes from: the version on this phone, the
 * repository, and the licence the app ships under, read from assets/LICENSE.
 * Reached from Settings, so the launcher stays one screen.
 */
class AboutActivity : AppCompatActivity() {

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_about)
        applySystemBars()
        title = getString(R.string.about_title)

        // The repository link is gone: a build carries its credit, not a URL a
        // player is invited to follow.
        findViewById<TextView>(R.id.about_source_link).text = getString(R.string.about_by)

        val version = findViewById<TextView>(R.id.about_version)
        // The build line of the launcher: the version name already carries the
        // commit it was built from, and the code is what Android compares.
        try {
            val info = packageManager.getPackageInfo(packageName, 0)
            val code = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) info.longVersionCode.toInt()
            else info.versionCode
            version.text = getString(R.string.version_tag, info.versionName ?: "", code)
        } catch (_: Throwable) {
        }

        val license = findViewById<TextView>(R.id.about_license_text)
        // A licence text is tens of kilobytes: read it off the main thread, and
        // say so rather than sit blank if the asset cannot be opened.
        thread(name = "about-license", isDaemon = true) {
            val text = try {
                assets.open(LICENSE_ASSET).bufferedReader().use { it.readText() }
            } catch (_: Throwable) {
                ""
            }
            runOnUiThread {
                if (isFinishing || isDestroyed) return@runOnUiThread
                license.text = text.ifBlank {
                    "GPL-3.0-only — the full licence text could not be read from this build."
                }
            }
        }
    }

    companion object {
        private const val LICENSE_ASSET = "LICENSE"
    }
}
