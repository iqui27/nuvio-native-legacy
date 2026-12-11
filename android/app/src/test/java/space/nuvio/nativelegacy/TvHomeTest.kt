package space.nuvio.nativelegacy

import org.junit.Assert.assertEquals
import org.junit.Test

class TvHomeTest {
    @Test
    fun nextEpisodeClearsPreviousWatchAndPreviewDetails() {
        val finishedEpisode = tvHomeEpisodeColumn(2, "Previous episode")
        val watch = tvHomePlaybackColumns(isNext = false, durationMs = 600_000) { 599_000 }
            .toMap<String, Any?>().toMutableMap()
        watch += finishedEpisode
        val preview = mutableMapOf(finishedEpisode)
        assertEquals(599_000, watch["last_playback_position_millis"])
        assertEquals(600_000, watch["duration_millis"])
        assertEquals("Previous episode", preview["episode_title"])

        val nextEpisode = tvHomeEpisodeColumn(3, "")
        watch.putAll(tvHomePlaybackColumns(isNext = true, durationMs = 600_000) {
            error("Next must ignore the previous position")
        })
        watch += nextEpisode
        preview += nextEpisode
        assertEquals(
            mapOf("last_playback_position_millis" to null, "duration_millis" to null, "episode_title" to null),
            watch
        )
        assertEquals(mapOf("episode_title" to null), preview)
    }

    @Test
    fun continueWithoutDurationClearsBothPlaybackColumns() {
        val values = tvHomePlaybackColumns(isNext = false, durationMs = 0) {
            error("Position is inapplicable without duration")
        }
        assertEquals(mapOf("last_playback_position_millis" to null, "duration_millis" to null), values.toMap())
    }
}
