/**
 * @file LowEnd.h
 * @brief The pull between kick and rumble (28.12.2026): the composer plays a track's own kick and rumble to itself and sets
 *        the kick's length and the rumble's level from what it measures.
 *
 * The presets of both vary in everything that decides how loud the rumble returns (split, hall, damping, low pass), and
 * nothing held the two against each other: in four tracks taken apart the rumble came back 4, 14, 14 and 15 dB under the
 * kick, and in five of twelve the low end only died away after the kick instead of breathing.
 * @author Rene Weller
 */
#pragma once
#include "tot/Params.h"

namespace tot
{

/** @brief What a kick and its rumble do in the band from 30 to 150 Hz over a beat. */
struct LowEndFit
{
    float m_kickHoldMs = 0.0f;    ///< kick.amp_hold, shortened where the kick rang on under the rumble
    float m_kickDecayMs = 0.0f;   ///< kick.amp_decay, likewise
    float m_rumbleDb = 0.0f;      ///< rumble.level that brings the rumble's swell to the wanted distance
    float m_kickMidDb = 0.0f;     ///< the kick in the slot that shall be free, dB re its own peak
    float m_swellDb =
        0.0f;   ///< the rumble's loudest sixteenth of the beat after its middle at that level, dB re the kick
};

/**
 * @brief Fits a kick and its rumble to each other.
 * @param[in] kick     the kick's knobs (real units, kick::COUNT of them)
 * @param[in] rumble   the rumble's knobs (rumble::COUNT)
 * @param[in] bpm      the track's tempo
 * @param[in] keyRoot  the key's pitch class, which tunes the kick
 * @param[in] swellDb  how far under the kick's peak the rumble shall swell after the middle of the beat
 * @param[in] free     by when the kick shall be out of the way, sixteenths of the beat (5: a third of the beat)
 * @return the two knobs of the kick, the rumble's level, and what they measure; the values in steps of 5 ms and 0.5 dB, so
 *         that every compiler's build sets the same
 */
LowEndFit fitLowEnd( const float *kick, const float *rumble, double bpm, int keyRoot, float swellDb, int free );

}   // namespace tot
