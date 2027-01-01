/**
 * @file Set.h
 * @brief The set composer (PLAN 7.1, 7.7): hours of tracks on two decks, mixed as a Berlin DJ mixes them.
 *
 * **Dramaturgy.** A set follows one of seven arcs of energy and tempo: Warm-up (125 -> 130 BPM, rising), Peak
 * (128 -> 134, highest at 70 %), Closing (132 -> 127, falling), Sunday (126 -> 128, a slow wave), Flat (130), and since
 * Phase 11 Cruise (Klock: hard from the start, easing into a long cruise within a tenth, building in the last quarter;
 * 129 -> 133) and Marathon (a night of many hours -- set.minutes goes to twelve hours --: a warm-up, two peaks with a
 * valley between, a long closing; 126 -> 134 at 60 %, gliding to 128). The tempo moves at most 1 BPM a track and ramps
 * inside the blend. The first track, with nothing under its intro, is under way in 16 bars (TrackRequest::quickStart). With set.journey the styles wander with the
 * energy along Dub, Hypnotic, Ostgut, Raw (morphed between neighbours), centred on the knobs' style (energy 0.5 is it,
 * the extremes a rung and a fifth away); else the knobs' style plays throughout.
 *
 * **Keys.** No transposition (Dok. 6): each track draws its own key, a Camelot neighbour of the last (p 0.6: a fifth up or
 * down), the same (p 0.25) or any (p 0.15).
 *
 * **A track's time** (Phase 9, Mix-Dok. 6 and 8: "Klocks Berghain 04: jeder Track 'a good two or three minutes'",
 * Fabric 66: 24 tracks in 73 minutes). A set's track is as long as its own time asks (set.track_minutes, three minutes
 * by default: its body, swap to swap, in whole blocks at its tempo, the fraction drawn), with an intro and an outro of 32
 * bars each that lie under its neighbours -- about twenty tracks an hour, each heard for four to five minutes, a third of
 * it under another.
 *
 * **Five ways from one track to the next** (01.01.2027, BlendE). Until then every pair was blended alike, the incoming
 * track's voice landing with its bass, and every track of a set was built alike for it. Each pair draws its own, by the
 * outgoing track's style: the long blend below; the incoming voice first, over the outgoing track, its bass with the swap;
 * the incoming bass first, under the outgoing voice, which sings on until the new one is there; over the tail, where the
 * outgoing kick leaves four or eight bars before its end and the new one lands on the line; and the cut, both tracks whole
 * to the line. What the two tracks need for it -- entry, ending, length -- is asked of the composer (TrackRequest::m_entry,
 * m_ending), and a far key is only ever cut to or reached over the tail. The blends are 8 to 48 bars long, in steps of 8:
 * in 20,765 measured transitions the lengths cluster at the multiples of 32 beats (Kim et al., ISMIR 2020, fig. 6). How
 * often each way comes is a judgement by the styles' descriptions, not a measurement.
 *
 * **The long blend** (Dok. 6, 8.8; Mix-Dok. 7, "Ablauf Takt für Takt"). The outgoing track's outro begins on a 32-bar line; that
 * line is the **bass swap**: the incoming track, on the other deck, is placed so its figure's entry -- its body's second
 * block, bar 65 -- lands exactly there (Phase 19, 29.09.2026: placed by its bass's entry, bar 33, the swap left the
 * incoming track alone with its kick, its hats and its bass for the 32 bars to its figure, over the outgoing track's
 * outro, and the user heard "two minutes of kick and hi-hat" at every track). Its intro and its first body block run
 * under the outgoing track's last two body blocks with its low band killed at the isolator; its fader opens 16 or
 * 32 bars before the swap (set.blend) with its highs 8 dB and its mids 10 dB down, the highs coming up over the
 * first quarter of the blend and the mids over its last 16 bars; the outgoing deck's low band comes down 6 dB over those
 * 16 bars. At the swap the outgoing deck's low band closes and the incoming one's opens in the same sample; the outgoing
 * deck keeps its hats and percussion (its mids 6 dB down in 8 bars, its highs out over 16) and its fader falls through
 * the next 16 bars. Only one deck ever owns the band under 200 Hz.
 *
 * **Live recomposition** (Rodhad, DVS1; Mix-Dok. 6: "Zwei bis drei Tracks laufen ständig, einzelne Elemente werden aus
 * einer Platte geborgt"). The third deck plays what is borrowed, in the source track's own sounds and with its low band
 * always killed, one thing at a time (p set.loops each):
 *  - **the carry**: a loop of four or eight bars of the outgoing track's hats and percussion (from its loudest block) plays
 *    on for 32 or 64 bars as its own fader falls;
 *  - **the tease**: the incoming track's figure (its first bars) comes in 16 or 32 bars before its blend, high-passed and
 *    opening, and hands over to the track itself -- only where the keys agree (the same or a fifth apart);
 *  - **the layer**: a percussion loop of the track before last under a track's core for 16 or 32 bars ("ein dritter
 *    Layer, Hat- oder Perc-Loop eines weiteren Tracks").
 *
 * **The DJ's hand** (Phase 9, set.dj_hand; Mix-Dok. 6: "working the EQs, the effects, all precision"). Between the blends,
 * on a track's 16-bar lines, the channel moves: the low band killed for the last one or two bars before the line (the
 * kick slams back), the highs taken down 10 dB and brought back over 8 or 16 bars, a dip of the mids, the filter's high
 * pass drawn up into the line, an echo throw on the phrase's last beat. Never within four bars of the track's own
 * moments (its downs and breaths, Composer.h), so the two hands do not double.
 *
 * **Breaks from the mixer** (p set.fx_breaks): at a swap the outgoing deck is thrown into the mixer's echo and hall for a
 * beat, a break where the track has none; and the rest of a fading track goes into the echo as its fader closes.
 *
 * **Streams.** The set's own choices (keys, lengths, loops) on the stream `set`; each track on its own seed (reroll
 * `track<n>`) and its units as `track<n>.form` and so on (SetFile.h).
 * @author Rene Weller
 */
#pragma once
#include "tot/Params.h"
#include "tot/Score.h"
#include "tot/SetFile.h"
#include "tot/compose/Composer.h"
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace tot
{

extern const char *const DramaturgyNames[];   ///< "Warm-up", "Peak", "Closing", "Sunday", "Flat"

/** @brief How one track gives way to the next (01.01.2027). */
enum class BlendE : int
{
    LONG = 0,       ///< the template: under the outgoing track's last bars, voice and bass with the swap
    FIGURE_FIRST,   ///< the incoming voice over the outgoing track, its bass with the swap
    BASS_FIRST,     ///< the incoming bass under the outgoing voice, the new voice 8 or 16 bars later
    TAIL,           ///< the outgoing kick leaves 4 or 8 bars before the line, the incoming one lands on it
    CUT,            ///< both whole to the line
    COUNT
};
extern const char *const BlendWayNames[];   ///< "long blend", "voice first", "bass first", "over the tail", "cut"

/** @brief One track of a set, where it lies. */
struct SetTrack
{
    int    m_deck = 0;       ///< 0 or 1
    double m_start = 0.0;    ///< set beat of its first bar
    double m_swapIn = 0.0;   ///< set beat where its low end opens (its body's first or second block; the set's start)
    double m_swapOut = 0.0;   ///< set beat where it gives the low end up (the next track's swap; its end for the last)
    double m_end = 0.0;       ///< set beat of its end
    float  m_energy = 0.0f;   ///< the set's energy at its start
    uint64_t  m_seed = 0;     ///< its seed
    BlendE    m_way = BlendE::LONG;   ///< how it comes in (the first one: no meaning)
    int       m_blendBars = 32;       ///< how many bars before its swap its fader opens; a cut's 0
    TrackInfo m_info;                 ///< what it told
};

/** @brief What the third deck borrows (Phase 9). */
enum class LoopKindE : int
{
    CARRY = 0,
    TEASE,
    LAYER,
    COUNT
};
extern const char *const LoopKindNames[];   ///< "carry", "tease", "layer"

/** @brief A loop on the third deck. */
struct SetLoop
{
    int       m_from = 0;                  ///< the track it comes from
    double    m_start = 0.0;               ///< set beat
    double    m_end = 0.0;                 ///< set beat where it ends
    int       m_bars = 4;                  ///< the loop's length
    LoopKindE m_kind = LoopKindE::CARRY;   ///< what it does (LoopKind)
};

/** @brief A move of the DJ's hand on a channel (Phase 9). */
enum class MoveKindE : int
{
    LOW_KILL = 0,
    HIGH_SWELL,
    MID_DIP,
    FILTER_BUILD,
    ECHO_THROW,
    COUNT
};
extern const char *const MoveNames[];   ///< "low kill", "high swell", "mid dip", "filter build", "echo throw"

/** @brief A move of the DJ's hand: where, on which deck, which. */
struct SetMove
{
    double    m_beat = 0.0;                   ///< the line it leads into (or starts on)
    int       m_deck = 0;                     ///< the deck it moves
    MoveKindE m_kind = MoveKindE::LOW_KILL;   ///< which move
};

/** @brief What a set tells. */
struct SetInfo
{
    DramaturgyE           m_dramaturgy = DramaturgyE::PEAK;   ///< the set's arc
    std::vector<SetTrack> m_tracks;                           ///< its tracks, in order
    std::vector<SetLoop>  m_loops;                            ///< the loops on the third deck
    std::vector<double>   m_breaks;                           ///< set beats of the mixer's breaks
    std::vector<SetMove>  m_moves;                            ///< Phase 9: the DJ's hand
};

/**
 * @brief Writes a set of about @p minutes.
 * @param[in]  p         the knobs (set.*, compose.*)
 * @param[in]  seed      the set's seed
 * @param[in]  minutes   its length; the last track ends at or after it
 * @param[in]  curation  rerolls, or null
 * @param[out] info      receives where everything lies, or null
 * @param[in]  prefs     Phase 17: the ratings' weights, or null
 * @param[in]  stop      asked before every track: true breaks off with what is composed (a newer set is wanted; the
 *                       plugin throws the rest away) -- a set of twelve hours is some two hundred tracks
 * @return the set's score
 */
SetScore composeSet( const ParamStore &p, uint64_t seed, double minutes, const Curation *curation = nullptr,
                     SetInfo *info = nullptr, const Preferences *prefs = nullptr,
                     const std::function<bool()> &stop = {} );

/**
 * @brief The energy of dramaturgy @p d at @p t (0..1 of the set).
 * @param[in] d  the dramaturgy
 * @param[in] t  the position in the set, 0..1
 * @return the energy, 0..1
 */
float setEnergy( DramaturgyE d, float t );
/**
 * @brief The tempo of dramaturgy @p d at @p t, before the 1-BPM rule.
 * @param[in] d  the dramaturgy
 * @param[in] t  the position in the set, 0..1
 * @return the tempo in BPM, for a style whose own lies at 134
 */
float setTempo( DramaturgyE d, float t );

/**
 * @brief All of a set as one score (the decks' notes and markers on the set's tempo; for MIDI and the displays).
 * @param[in] set  the set
 * @return its decks in one score
 */
Score flattenSet( const SetScore &set );

}   // namespace tot
