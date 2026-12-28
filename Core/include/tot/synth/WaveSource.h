/**
 * @file WaveSource.h
 * @brief What a voice of the smaller synths has beside its own oscillator (27.12.2026): any of Ephemeris' wavetables in its
 *        place, a second oscillator with a table of its own at an interval, phase modulation of the one by the other, a slow
 *        walk through the tables, and the sub's shape.
 *
 * The Juno, the mono synth and the dub chord knew a saw and a pulse, so their banks were one sound with its filter turned. The
 * tables are read as in Ephemeris (Wavetable.h): "Classic" runs from a sine over the triangle and the saw to the square without
 * a seam, "PWM" is a pulse whose width the position sets, so a walk through it is pulse width modulation; the others are
 * formants, organs, glass, metal, forty sampled ones and the waves of five VCOs.
 *
 * Both oscillators stand on the note. The second runs two cents beside it, under what is heard as out of tune, so that a unison
 * beats slowly instead of standing still.
 * @note Shared by the generators; its home is in Skybreak: change it there, then run Tools/family/sync_shared.py.
 * @note Shared by the generators; its home is in Skybreak: change it there, then run Tools/family/sync_shared.py.
 * @author Rene Weller
 */
#pragma once
#include "tot/Params.h"
#include "tot/synth/PadLayer.h"
#include "tot/synth/Wavetable.h"
#include <algorithm>
#include <cmath>

namespace tot
{

/** @brief The settings (waves::). */
struct WaveSettings
{
    int   m_table = 0;          ///< the first oscillator: 0 the synth's own, else a wavetable + 1
    float m_position = 0.0f;    ///< its place in the table, 0..1
    float m_scan = 0.0f;        ///< how far both places walk, 0..1 of the table
    float m_scanHz = 0.1f;      ///< how fast
    int   m_table2 = 0;         ///< the second oscillator: 0 none, else a wavetable + 1
    float m_position2 = 0.3f;   ///< its place
    int   m_semis2 = 0;         ///< its interval over the first, semitones
    float m_mix = 0.5f;         ///< 0 the first alone .. 1 the second alone
    float m_fm = 0.0f;     ///< the second's phase modulation of the first (of a table, not of the synth's own wave)
    int   m_subWave = 3;   ///< the sub: sine, triangle, saw, square
};

/**
 * @brief The settings from a module's knobs.
 * @param[in] v  the module's values from its first waves:: knob on
 * @return the settings
 */
inline WaveSettings waveSettings( const float *v )
{
    static constexpr int Semis[] = { -12, 0, 12, 19, 24 };
    auto         pick = [&]( int k, int top ) { return std::clamp( static_cast<int>( std::lround( v[k] ) ), 0, top ); };
    WaveSettings s;
    s.m_table = pick( waves::TABLE, WavetableCount );
    s.m_position = v[waves::TABLE_POS];
    s.m_scan = v[waves::SCAN];
    s.m_scanHz = v[waves::SCAN_HZ];
    s.m_table2 = pick( waves::WAVE2, WavetableCount );
    s.m_position2 = v[waves::POSITION2];
    s.m_semis2 = Semis[pick( waves::OSC2_PITCH, 4 )];
    s.m_mix = v[waves::OSC_MIX];
    s.m_fm = v[waves::FM];
    s.m_subWave = pick( waves::SUB_WAVE, 3 );
    return s;
}

/**
 * @brief A second body's and a motion's settings (PadLayer.h) from a module's knobs; the pad's own (cutoff, envelope, gain) are
 *        the synth's to fill in.
 * @param[in] v  the module's values from its first body:: knob on
 * @return the settings
 */
inline PadLayerSettings padLayerSettings( const float *v )
{
    PadLayerSettings s;
    s.m_tone = std::clamp( static_cast<int>( std::lround( v[body::TONE] ) ), 0, PadToneCount - 1 );
    s.m_mix = v[body::TONE_MIX];
    s.m_colour = v[body::TONE_COLOUR];
    s.m_walk = v[body::TONE_WALK];
    s.m_walkHz = v[body::TONE_RATE];
    s.m_dust = v[body::DUST];
    s.m_air = v[body::AIR];
    s.m_low = v[body::LOW];
    s.m_motion = std::clamp( static_cast<int>( std::lround( v[body::MOTION] ) ), 0, PadMotionCount - 1 );
    s.m_depth = v[body::MOTION_DEPTH];
    s.m_rateHz = v[body::MOTION_RATE];
    s.m_tint = v[body::MOTION_TINT];
    return s;
}

/**
 * @brief The sub's wave.
 * @param[in] kind   sine, triangle, saw, square
 * @param[in] phase  its phase, cycles in [0, 1)
 * @return the sample, about as loud in every shape
 */
inline float subWave( int kind, double phase )
{
    const float t = static_cast<float>( phase );
    switch ( kind )
    {
    case 0: return 1.41421356f * std::sin( 6.2831853f * t );
    case 1: return 1.6f * ( t < 0.5f ? 4.0f * t - 1.0f : 3.0f - 4.0f * t );
    case 2: return 1.6f * ( 2.0f * t - 1.0f );
    default: return t < 0.5f ? 1.0f : -1.0f;
    }
}

/** @brief One voice's further oscillators. */
class WaveSource
{
public:
    /**
     * @brief A note begins.
     * @param[in] at  the second oscillator's phase and the walk's, 0..1
     */
    void start( double at )
    {
        m_phase1 = 0.0;
        m_phase2 = at;
        m_walk = at;
        m_level1 = m_level2 = -1;
    }
    /**
     * @brief The slow things, every few samples.
     * @param[in] s        the settings
     * @param[in] hz       the voice's frequency
     * @param[in] sr       the rate tick() is called at
     * @param[in] samples  how many ticks until the next call
     */
    void control( const WaveSettings &s, double hz, double sr, int samples )
    {
        m_first = s.m_table > 0 ? &wavetable( s.m_table - 1 ) : nullptr;
        m_second = s.m_table2 > 0 ? &wavetable( s.m_table2 - 1 ) : nullptr;
        if ( m_first == nullptr && m_second == nullptr ) return;
        if ( s.m_semis2 != m_semis )
        {
            m_semis = s.m_semis2;
            m_ratio = std::exp2( ( m_semis + 0.02 ) / 12.0 );
        }
        m_step = hz / sr;
        m_walk += s.m_scanHz * samples / sr;
        m_walk -= std::floor( m_walk );
        const float by = 0.5f * s.m_scan * std::sin( 6.2831853f * static_cast<float>( m_walk ) );
        m_at1 = std::clamp( s.m_position + by, 0.0f, 1.0f );
        m_at2 = std::clamp( s.m_position2 - by, 0.0f, 1.0f );   // the two walk against each other
        m_fm = 0.4f * s.m_fm;
        if ( m_first != nullptr ) m_level1 = cycleLevelFor( hz * ( 1.0 + 2.0 * m_fm ), sr, m_level1 );
        if ( m_second != nullptr ) m_level2 = cycleLevelFor( hz * m_ratio, sr, m_level2 );
        const float mix = m_second != nullptr ? 1.5707963f * std::clamp( s.m_mix, 0.0f, 1.0f ) : 0.0f;
        m_gain1 = std::cos( mix );
        m_gain2 = std::sin( mix );
    }
    /**
     * @brief Whether the synth's own oscillator is heard at all.
     * @return true if so
     */
    bool own() const { return m_first == nullptr; }
    /**
     * @brief The next sample.
     * @param[in] x  the synth's own oscillator, taken where no table stands in its place
     * @return both oscillators mixed
     */
    float tick( float x )
    {
        if ( m_first == nullptr && m_second == nullptr ) return x;
        float second = 0.0f;
        if ( m_second != nullptr )
        {
            second = Level * m_second->at( m_level2, m_at2, m_phase2 );
            m_phase2 += m_step * m_ratio;
            m_phase2 -= std::floor( m_phase2 );
        }
        if ( m_first != nullptr )
        {
            double p = m_phase1 + static_cast<double>( m_fm * second );
            p -= std::floor( p );
            x = Level * m_first->at( m_level1, m_at1, p );
            m_phase1 += m_step;
            m_phase1 -= std::floor( m_phase1 );
        }
        return m_gain1 * x + m_gain2 * second;
    }

private:
    static constexpr float Level = 1.63f;         ///< a table's 0.354 rms at a saw's 0.577
    const CycleTable      *m_first = nullptr;     ///< the first oscillator's table
    const CycleTable      *m_second = nullptr;    ///< the second's
    double                 m_phase1 = 0.0;        ///< their phases, cycles
    double                 m_phase2 = 0.0;        ///< ...
    double                 m_step = 0.0;          ///< the first's step
    double                 m_ratio = 1.0011559;   ///< the second's over it
    int                    m_semis = 0;           ///< the interval m_ratio stands for
    double                 m_walk = 0.0;          ///< the walk, cycles
    int                    m_level1 = -1;         ///< the tables' resolutions
    int                    m_level2 = -1;         ///< ...
    float                  m_at1 = 0.0f;          ///< the places in the tables
    float                  m_at2 = 0.0f;          ///< ...
    float                  m_fm = 0.0f;           ///< the phase modulation, cycles
    float                  m_gain1 = 1.0f;        ///< the mixer
    float                  m_gain2 = 0.0f;        ///< ...
};

}   // namespace tot
