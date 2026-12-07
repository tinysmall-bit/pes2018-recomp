package com.pes2017.recomp

import android.os.Bundle
import android.view.Gravity
import android.view.View
import android.widget.Button
import android.widget.LinearLayout
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity

/**
 * The LANGUAGE page, as the PES 2017 menu has it: a dark panel, one row per
 * language, the current one ticked and ringed in blue, the others a plain
 * outline. Choosing a row applies it at once -- the page comes back with the
 * new language selected and, for Arabic, laid out right to left.
 *
 * Exactly two rows. [Languages.offered] is the whole list; nothing here can
 * add a third.
 */
class LanguageActivity : AppCompatActivity() {

    private lateinit var rows: LinearLayout

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_language)
        rows = findViewById(R.id.language_rows)
        findViewById<Button>(R.id.language_back).setOnClickListener { finish() }
        buildRows()
    }

    override fun onResume() {
        super.onResume()
        // AppCompat recreates this activity when the language changes on most
        // releases; where it does not, the tick still has to follow.
        buildRows()
    }

    private fun buildRows() {
        rows.removeAllViews()
        val current = Languages.current()
        for (code in Languages.offered) {
            rows.addView(row(code, code == current))
        }
    }

    /** One language: a tick, its name, and the outline that says which is on. */
    private fun row(code: String, selected: Boolean): View {
        val arabic = code == Languages.ARABIC
        val density = resources.displayMetrics.density
        val container = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setBackgroundResource(
                if (selected) R.drawable.bg_language_row_selected else R.drawable.bg_language_row,
            )
            isClickable = true
            isFocusable = true
            minimumHeight = (52 * density).toInt()
            setPadding((12 * density).toInt(), (10 * density).toInt(), (12 * density).toInt(), (10 * density).toInt())
            val params = LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT,
            )
            params.topMargin = (8 * density).toInt()
            layoutParams = params
            contentDescription = if (selected) {
                getString(R.string.language_selected_entry, label(code))
            } else {
                label(code)
            }
        }

        val tick = TextView(this).apply {
            text = if (selected) "\u2713" else ""
            textSize = 18f
            setTextColor(getColor(R.color.pes_gold))
            gravity = Gravity.CENTER
            width = (24 * density).toInt()
        }
        container.addView(tick)

        val name = TextView(this).apply {
            text = label(code)
            textSize = 19f
            typeface = android.graphics.Typeface.create(
                "sans-serif-condensed", android.graphics.Typeface.BOLD_ITALIC,
            )
            setTextColor(getColor(R.color.pes_on_dark))
            // Arabic reads right to left even while the page is still English,
            // which is how the reference page shows it.
            if (arabic) {
                textDirection = View.TEXT_DIRECTION_RTL
                textAlignment = View.TEXT_ALIGNMENT_VIEW_END
                gravity = Gravity.END
            } else {
                textDirection = View.TEXT_DIRECTION_LTR
                textAlignment = View.TEXT_ALIGNMENT_VIEW_START
                gravity = Gravity.START
            }
            layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
        }
        container.addView(name)

        container.setOnClickListener {
            if (!selected) {
                Languages.apply(code)
                buildRows()
            }
        }
        return container
    }

    /**
     * The language's own name, so a player looking for Arabic finds العربية
     * rather than "Arabic" in a language they may not read. Outside an `ar`
     * locale the Arabic resource falls back to this same string.
     */
    private fun label(code: String): String = when (code) {
        Languages.ARABIC -> getString(R.string.language_arabic)
        else -> getString(R.string.language_english)
    }
}
