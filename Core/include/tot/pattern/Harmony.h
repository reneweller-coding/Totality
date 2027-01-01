/**
 * @file Harmony.h
 * @brief The chord of a track and how it moves (01.01.2027).
 *
 * Until then every track had one minor chord, and a second one a "shuttle" away in a fifth of the tracks; the check on the
 * track's pitch classes took it out again in all but three of a hundred. What techno does with harmony is little, but not
 * nothing (docs/research/Arrangement-und-Akkorde-2027-01-01.md):
 *
 * - **One chord**, held by its colour and its filter: the triad, the seventh, the open ninth without a third, stacked
 *   fifths, a suspended fourth, the cluster with the eleventh between the third and the fifth. Each style has its own
 *   weights.
 * - **Planing**: one shape moved as a block (i - VII, i - VII - VI - VII, i - iv, i - v; Attack Magazine's "parallel chord
 *   stabs", the sampled chord of house and dub techno). The shape leaves the key, so nothing wants to resolve; the bass and
 *   every other tonal voice move with it.
 * - **A pedal**: the bass, the drone and the lead stay, the chord over them moves by steps (i - VI, i - iv, i - VII). Only
 *   chords are taken whose tones lie no semitone beside a voice that stays.
 * - **Parallel stabs**: five or six short hits in two bars, off the downbeat, the same shape on i, iv and v.
 *
 * A chord holds for four or eight bars, in dub techno also for two. The cycle starts where a wave lands, not at the chord's
 * entry: the track shows its one chord first.
 * @author Rene Weller
 */
#pragma once
#include "tot/pattern/Rack.h"
#include <cstdint>
#include <string>

namespace tot
{

/** @brief What the harmony has to know of the track beside its plan. */
struct HarmonyAsk
{
    float m_mix[4] = { 1.0f, 0.0f, 0.0f, 0.0f };   ///< how much of Hypnotic, Ostgut, Dub and Raw the track is
    bool  m_bass = false;                          ///< the sub bass owns the low end and plays
    bool  m_ping = false;                          ///< the ping plays
    bool  m_acid = false;                          ///< the 303 plays
    bool  m_drone = false;                         ///< the drone plays
    bool  m_still = false;                         ///< one chord, whatever the draw says
};

/**
 * @brief Draws the kind of chord the track holds by the style's weights and voices it: no tone but the root and its fifth
 *        under E3, so a third or a fourth over a low root lies an octave higher.
 * @param[in,out] plan  the rack plan; its chord is replaced
 * @param[in]     ask   the styles' shares
 * @param[in]     seed  the harmony's seed
 */
void drawChord( RackPlan &plan, const HarmonyAsk &ask, uint64_t seed );

/**
 * @brief Draws whether the track's chord moves, and how: a planed cycle, a cycle over the pedal, or parallel stabs where the
 *        chord is the figure. Voices that stay and would rub against a chord of the cycle give way (the bass's second tone,
 *        the ping's, the drone's fifth, the 303's alphabet), unless they are the track's figure: then that cycle is no
 *        candidate.
 * @param[in,out] plan  the rack plan
 * @param[in]     ask   the track's voices and styles' shares
 * @param[in]     seed  the motion's seed
 * @return true when the chord moves (RackPlan::m_moveN is above one)
 */
bool drawMotion( RackPlan &plan, const HarmonyAsk &ask, uint64_t seed );

/**
 * @brief The cycle in words, for the displays: "i - VII, 4 bars each, everything moves with it".
 * @param[in] plan  the rack plan
 * @return the text, empty for a track of one chord
 */
std::string motionText( const RackPlan &plan );

}   // namespace tot
