package com.pes2017.recomp

import org.junit.Assert.assertEquals
import org.junit.Test

/**
 * The LANGUAGE page offers exactly two languages, in this order, and nothing
 * else can come out of it. The page itself is Android code; what can be
 * checked without a device is the rule that decides which tag is in force.
 */
class LanguagesTest {

    @Test
    fun offersExactlyEnglishAndArabicInThatOrder() {
        assertEquals(listOf("en", "ar"), Languages.offered)
        assertEquals(2, Languages.offered.size)
    }

    @Test
    fun englishIsEnglish() {
        assertEquals("en", Languages.normalise("en"))
        assertEquals("en", Languages.normalise("EN"))
        assertEquals("en", Languages.normalise(" en "))
    }

    @Test
    fun arabicIsArabic() {
        assertEquals("ar", Languages.normalise("ar"))
        assertEquals("ar", Languages.normalise("AR"))
    }

    @Test
    fun aRegionalTagIsItsLanguage() {
        assertEquals("ar", Languages.normalise("ar-SA"))
        assertEquals("ar", Languages.normalise("ar_EG"))
        assertEquals("en", Languages.normalise("en-GB"))
    }

    @Test
    fun anyThirdLanguageFallsBackToEnglish() {
        assertEquals("en", Languages.normalise("fr"))
        assertEquals("en", Languages.normalise("id"))
        assertEquals("en", Languages.normalise("hi"))
        assertEquals("en", Languages.normalise(""))
        assertEquals("en", Languages.normalise(null))
    }

    @Test
    fun everyOfferedTagNormalisesToItself() {
        for (code in Languages.offered) {
            assertEquals(code, Languages.normalise(code))
        }
    }
}
