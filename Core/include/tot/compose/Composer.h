/**
 * @file Composer.h
 * @brief The composer (PLAN 7): one track from a seed and a style profile.
 *
 * **Form** (PLAN 7.2, Dok. 8.5, Erg. 8). Three types: the **Arc** (the tool: intro, body, outro; no kick-out or a short
 * one of 4 or 8 bars), the **Peak** (a kick-out of 8, 16 or 32 bars at 50 to 65 % of the body, a swell, a cut, the
 * densest block after the return) and the **Endless** (full from bar 1, no intro, no outro, no mute, no reduction: all
 * dynamics in the automation and the cycles). Intro and outro are 32 or 64 bars of beat -- kick, hats, one perc, no bass,
 * no stab, and with p 0.7 no rumble either (it comes with the body, where a set swaps the low end) -- the outro the
 * intro's mirror, subtractive. Every block has exactly one operation (Add, Remove, Swap, Hold),
 * chosen by a density profile over the track (Tool 0.3 -> 0.6 -> 0.85 -> 1.0 -> 0.6 -> 0.3; the Peak cut in its
 * reduction and full after it); the layers enter in Dok. 8.5's order (hats and ride, clap and perc, bass, stab, pad and
 * texture), at least two of them only in the second half; a sub bass enters with the body. Big changes (bass,
 * reduction, return) fall on 16 or 32-bar lines, everything on 4-bar lines; no tonal material in the first and last 32
 * bars (except the Endless). Phase 10: a block under its density brings up to two further hats or percs on its 8-bar
 * lines after that operation, so the groove is full by about bar 97 (Mix-Dok. 3, the Tool template); the pool holds at
 * least the style's cap less three, two or three of them percussion beyond the hats; a set's short track keeps its
 * kick-out to 8 or 16 bars.
 *
 * **Events** on the body's 8-bar lines at the profile's rate: a mute of one expected hit, a one-bar dropout of the kick,
 * a delay throw (a ping, a stab or the hats into the echo, the feedback to the edge and back), a ghost more, a nudge of
 * a hat's decay; a sweep of the group high pass before a 32-bar line or a return.
 *
 * **Automation** on three time scales: micro (the hats' decays, every 16 bars), meso (two hands on a 16-beat grid moving
 * the filters and sends of what plays, their centre following the density; GestureEngine.h), macro (the rumble's hall and
 * the stab's brightness growing by a fifth over the track).
 *
 * **Harmony** (PLAN 7.5, Dok. 8.6): the key drawn (Aeolian 0.6, Dorian 0.15, the hexachord 0.1, Phrygian 0.1, the minor
 * pentatonic 0.05) or monotonic (0.08: no pitched layer but the kick's and the bass's roots); Dok. 8.9's check as a
 * filter -- at most four pitch classes at a time (the ping's second tone, the 303's alphabet, the bass's second tone and
 * the chord's colour give way in that order), the bass at most two; its Camelot label. The chord's kind and its motion are
 * Harmony.h's (01.01.2027).
 *
 * **Candidates and the hypnosis corridor** (PLAN 7.9): each block is realised eight times, each with its own variant of
 * the rack's rolls (the motion seeds); the one whose corridor measures (Corridor.h) lie nearest the profile's targets is
 * kept. Blocks are judged on their own bars, and the operations and events come from their own streams (not, as PLAN 7.9
 * first had it, from the candidates), so one block drawn again changes its own bars and nothing that follows.
 *
 * **Streams.** Every part is drawn on its own stream of the seed: `form`, `harmony`, `rack` (and `rack.<layer>`),
 * `layers`, `blocks` (and `block<n>`), `events`, `hands`, `sounds` (SetFile.h). A set asks for a track with its own
 * tempo, key, form, owner and energy (TrackRequest) and names its units `track<n>.`.
 * @author Rene Weller
 */
#pragma once
#include "tot/Params.h"
#include "tot/Score.h"
#include "tot/SetFile.h"
#include "tot/Preferences.h"
#include "tot/compose/Style.h"
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace tot
{

/** @brief The three forms (PLAN 7.2). */
enum class FormTypeE : int
{
    ARC = 0,
    PEAK,
    ENDLESS,
    COUNT
};
extern const char *const FormNames[];   ///< "Arc", "Peak", "Endless"

/**
 * @brief Phase 13: what kind of track it is, beside its style -- a set changes between them as the records of a night do.
 *
 * - **Tool**: the DJ's functional track -- the groove and its automation, one voice beside it: half the time a bass riff
 *   where the sub owns the low end, else the style's lead (the chord or the 303, seldom the ping); Arc rather than Peak.
 * - **Roller**: the hypnotic percussive roller -- toms, shaker, rim and ghosts in polymeters, over them one voice as the
 *   Tool's (a bass riff wherever the sub owns the low end); the percussion 3 dB up; Endless and Arc.
 * - **Stab**: the chord's stabs as the figure, the echo throws more often.
 * - **Acid**: the 303 line as the figure, its filter waves deeper; Peak more often.
 * - **Bleep**: the ping as the figure, its waves deeper: a struck accent among the percussion. Rare in every style.
 * - **Dub Chord**: the dub chord with its chain as the figure -- more echo, texture and drone, the throws most often.
 * - **Tribal**: toms, claps, rims and shaker, fills, the percussion 4 dB up; Peak; the style's lead as the Tool's.
 *
 * Each style draws them with its own weights (Hypnotic: Roller and Tool; Ostgut: Stab and Tool; Dub: Dub Chord; Raw:
 * Acid and Tribal); compose.archetype fixes one, a set draws each track's so that none follows its own kind.
 */
enum class ArchetypeE : int
{
    TOOL = 0,
    ROLLER,
    STAB,
    ACID,
    BLEEP,
    DUB_CHORD,
    TRIBAL,
    COUNT
};
extern const char *const ArchetypeNames[];   ///< "Tool", "Roller", "Stab", "Acid", "Bleep", "Dub Chord", "Tribal"

/**
 * @brief Phase 20 (30.09.2026): how a track begins -- never with the kick alone. Of the 30 reference records two begin
 * so; twenty have percussion from their first bars, eighteen hold back the kick (or play it filtered) for 8 to 24 bars
 * under percussion, hats or an atmosphere, and the Raw records start with the kick and percussion together
 * (Tools, intro measurement). The literature's intro is "drums and percussion only: kick, hats, maybe a filtered loop"
 * (TrackSensei; Dok. 8.5: Kick, closed hat, one perc).
 * - **Drums**: kick, closed hat and the intro's perc from bar 1, the rolling hat on the first 8-bar line;
 * - **PercussionFirst**: closed hat, rolling hat and the perc from bar 1, the kick on bar 9 or 17;
 * - **Atmosphere**: the texture and the perc from bar 1, the hats on the 8- and 16-bar lines, the kick on bar 9 or 17;
 * - **Figure** (01.01.2027): the track's signature voice and the perc from bar 1, its filter shut and opening over the
 *   intro, the rest as the atmosphere's: what a record begins with that has a tonal bed first.
 * Each style draws them with its own weights; the Endless has none (everything from its first bar).
 */
enum class OpeningE : int
{
    DRUMS = 0,
    PERCUSSION_FIRST,
    ATMOSPHERE,
    FIGURE,
    COUNT
};
extern const char *const OpeningNames[];   ///< "drums", "percussion first", "atmosphere first", "figure first"

/**
 * @brief When a track on its own brings its low end and its signature voice (01.01.2027). Until then every one had the bass at
 *        bar 33 and the figure at bar 65, a template for DJs' intros; the 222 records a producer measured bring both early
 *        and the tops between (docs/research/Arrangement-und-Akkorde-2027-01-01.md). In a set the blend decides (Set.h:
 *        BlendE, TrackRequest::m_entry).
 */
enum class EntryE : int
{
    FIGURE_FIRST = 0,   ///< the figure from bar 1 or 9, the bass at 17 or 33
    FIGURE_EARLY,       ///< the figure at 17 or with the body, the bass beside it
    BASS_FIRST,         ///< the low end with the kick, the figure at 33 or 49
    LATE,               ///< the template: bass 33, figure 65
    COUNT
};
extern const char *const EntryNames[];   ///< "figure first", ...

/** @brief How a track on its own ends (01.01.2027): of the same records a third have a short tail behind the last kick, an
 *         eighth each take their layers out one by one or stop with everything playing. */
enum class EndingE : int
{
    DRUMS = 0,   ///< the DJ's outro: 32 bars of drums and the atmosphere, as a set's tracks have it
    STRIP,       ///< the layers leave one after another, the figure last
    TAIL,        ///< the groove runs on to the last kick, the figure and its echo carry four or eight bars more
    ABRUPT,      ///< everything to the last bar
    COUNT
};
extern const char *const EndingNames[];   ///< "drums", "layer by layer", ...

/**
 * @brief How a reduction gives the kick back (25.12.2026, after Iler 2011 on the ways into an arrival): until then every
 *        one swelled into its return.
 */
enum class ReturnE : int
{
    SWELL = 0,   ///< noise rises over the last eight or sixteen bars, the group's low end thins out
    BARE,        ///< nothing announces it: the loop runs on, and on the line the kick is back
    THIN,        ///< the group's high pass climbs through the whole reduction until only the tops are left
    ROLL,        ///< the kick itself rolls over the last bar, in eighths, then in sixteenths
    TRICK,       ///< one kick where everybody expects the return, and then four or eight bars of nothing more
    COUNT
};

/** @brief What a set asks of a track; every field left at its default is the composer's (or the knobs') to decide. */
struct TrackRequest
{
    const StyleProfile *m_profile = nullptr;         ///< the profile (null: profileOf(the knobs))
    FormTypeE           m_form = FormTypeE::COUNT;   ///< Count: compose.form, else drawn from the profile
    float               m_bpm = 0.0f;                ///< 0: drawn (compose.auto) or compose.bpm
    int                 m_key = -1;                  ///< -1: drawn (compose.auto) or compose.key
    int                 m_scale = -1;                ///< -1: drawn or compose.scale
    int                 m_lowOwner = -1;             ///< -1: drawn or compose.low_owner (0 rumble, 1 sub)
    int                 m_blocks = 0;                ///< 0: from compose.minutes
    float               m_energy = -1.0f;    ///< the set's energy here, 0..1: towards the Peak and a higher density
    bool                m_mixable = false;   ///< a set's track: never Endless
    /** Phase 11: a set's first track -- nothing under its intro -- brings its hats, its rolling hat and its perc at bars
     *  3, 5 and 9 instead of 9, 17 and 25, and opens the hats' bus over eight bars: the set is under way in 16 bars. */
    bool m_quickStart = false;
    int  m_archetype = -1;   ///< Phase 13: -1 drawn (compose.archetype, else by the style), else an Archetype
    int  m_opening = -1;     ///< Phase 20: -1 drawn by the style, else an Opening
    int  m_entry = -1;       ///< 01.01.2027: an EntryE; -1: drawn for a track alone, LATE in a set
    int  m_ending = -1;      ///< 01.01.2027: an EndingE; -1: drawn for a track alone, DRUMS in a set
    const Preferences *m_prefs =
        nullptr;   ///< Phase 17: the ratings' weights (the player's, when compose.use_ratings), or null
};

/** @brief What a track tells the set, the cues and the displays. */
struct TrackInfo
{
    FormTypeE        m_form = FormTypeE::ARC;   ///< the track's form
    std::string      m_style;                   ///< the profile's name
    float            m_bpm = 130.0f;            ///< the tempo
    int              m_key = 9;                 ///< the key's root, 0 = C
    int              m_scale = 0;               ///< the scale (compose.scale)
    bool             m_monotonic = false;       ///< no pitched layer
    bool             m_subOwns = false;         ///< the sub bass owns the low end
    int              m_bars = 0;                ///< length
    int              m_introBars = 0;           ///< the intro's length (0 for the Endless)
    int              m_outroBar = 0;            ///< where the outro begins (bars for the Endless)
    int              m_bassBar = 0;             ///< where the body begins: the bass's entry, a set's bass swap
    std::vector<int> m_reductions;              ///< the first bar of each kick-out
    std::vector<int> m_returns;                 ///< the bar of each return
    std::vector<int> m_returnWays;              ///< how each gives the kick back (ReturnE)
    int              m_peakBar = 0;             ///< where the loudest part begins (the LevelMark)
    std::string      m_camelot;                 ///< "8A", or "monotonic"
    std::vector<int> m_layers;                  ///< the pool, in order of entry (LayerId)
    float            m_similarity = 0.0f;       ///< the corridor over the body: bar similarity
    float            m_micro = 0.0f;            ///< micro-change, dB
    float            m_density = 0.0f;          ///< onsets per bar
    int              m_archetype = 0;           ///< Phase 13: its Archetype
    int              m_opening = 0;             ///< Phase 20: its Opening
    int              m_entry = 3;               ///< 01.01.2027: its EntryE
    int              m_ending = 0;              ///< 01.01.2027: its EndingE
    std::string      m_chords;                  ///< 01.01.2027: how its chord moves (Harmony.h: motionText), empty: it stays
    int              m_chordsFrom = 0;          ///< the bar the chords start to move at
    int              m_chordsTo = 0;            ///< the bar the first one stays again from
    int              m_chordBars = 0;           ///< how long each holds
    std::vector<int> m_chordRoots;              ///< their roots, semitones from the first
    bool             m_chordsPlaned = false;    ///< every tonal voice moves with them
    int              m_kickBar = 0;             ///< Phase 20: where its kick enters (0: with its first bar)
    int m_kickLeaves = 0;   ///< Phase 20: how many bars before the end its kick leaves (0: it plays to the end)
    std::vector<std::string> m_groups;   ///< Phase 17: the groups of the presets it plays (what a rating remembers)
    int                      m_figure = -1;      ///< Phase 8: the signature voice (LayerId), -1: none
    int                      m_figureBar = -1;   ///< where it enters
    int                      m_figureBars = 1;   ///< its motif's length in bars
    std::vector<int>         m_landings;         ///< Phase 8: the bars where a wave lands
    /** @brief Phase 8: what moves between the operations -- the waves' downs and breaths -- as (bar, text). */
    std::vector<std::pair<int, std::string>> m_moments;
};

/**
 * @brief Writes one track, beat 0 its first bar.
 * @param[in]  p         the knobs
 * @param[in]  seed      the track's seed
 * @param[in]  req       what a set asks (all defaults: a track alone)
 * @param[in]  curation  rerolls, or null
 * @param[in]  unit      prefix of this track's units in @p curation ("" alone, "track3." in a set)
 * @param[out] info      receives what the track tells, or null
 * @return the track's score
 */
Score composeTrack( const ParamStore &p, uint64_t seed, const TrackRequest &req = TrackRequest{},
                    const Curation *curation = nullptr, const std::string &unit = std::string(),
                    TrackInfo *info = nullptr );

/** @brief The names of a track's units, in stream order. */
extern const char *const UnitNames[9];

/**
 * @brief Phase 13: an archetype for a track of profile @p prof, drawn with @p u (0..1) by the style's weights; never
 *        @p exclude (a set's last track's kind, -1: none).
 * @param[in] prof     the profile
 * @param[in] u        the draw, 0..1
 * @param[in] exclude  the archetype never drawn, -1 for none
 * @param[in] prefs    the ratings' weights, or null
 * @return the archetype
 */
ArchetypeE pickArchetype( const StyleProfile &prof, float u, int exclude = -1, const Preferences *prefs = nullptr );

/**
 * @brief The Camelot label of a minor key on pitch class @p key ("8A" for A).
 * @param[in] key  the key's root, 0 .. 11
 * @return its Camelot label
 */
std::string camelotOf( int key );

}   // namespace tot
