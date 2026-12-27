/**
 * @file Chord.cpp
 * @brief The dub chord's voices and bus.
 * @author Rene Weller
 */
#include "tot/synth/Chord.h"
#include "tot/Params.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace tot
{

namespace
{
constexpr double TwoPiD = 6.283185307179586;   ///< 2 pi
constexpr double Ln1000 = 6.907755278982137;   ///< ln 1000: a decay of 60 dB
constexpr float  BodyGain = 1.2f;              ///< brings a second body to the voices' level (testSecondBody)
}   // namespace

void ChordSynth::prepare( double sampleRate )
{
    m_sr = sampleRate;
    for ( Voice &v : m_v )
    {
        v.m_amp.setSampleRate( sampleRate );
        v.m_filt.setSampleRate( sampleRate );
    }
    prepareWavetables();
    m_body.prepare( sampleRate, 0x43484F5244ull );   // "CHORD"
    reset();
}

void ChordSynth::reset()
{
    for ( Voice &v : m_v )
    {
        v.m_active = false;
        v.m_amp.kill();
        v.m_lpA.reset();
        v.m_lpB.reset();
        v.m_filt.kill();
        for ( int c = 0; c < 2; ++c )
        {
            v.m_lane[c].clear();
            v.m_wave[c].start( 0.37 * c );
        }
        v.m_pitch = -1;
    }
    m_bandL.reset();
    m_bandR.reset();
    m_dipL.reset();
    m_dipR.reset();
    for ( int i = 0; i < 4; ++i ) m_apL[i] = m_apR[i] = 0.0f;
    m_body.silence();
    setBus( 0 );
}

void ChordSynth::update( const float *p )
{
    m_detune = p[chord::DETUNE];
    m_width = p[chord::WIDTH];
    m_octave = static_cast<int>( std::lround( p[chord::OCTAVE] ) );
    m_attack = p[chord::ATTACK] * 0.001f;
    m_decay = p[chord::DECAY] * 0.001f;
    m_sustain = p[chord::SUSTAIN];
    m_release = p[chord::RELEASE] * 0.001f;
    m_bright = p[chord::BRIGHT];
    m_envAmt = p[chord::ENV_AMOUNT];
    m_fenvDecay = std::exp( -Ln1000 / ( std::max( 0.01, static_cast<double>( m_decay ) ) * m_sr ) );
    m_bandHz = p[chord::BAND];
    m_band = clampv( static_cast<int>( std::lround( p[chord::BAND_MODE] ) ), 0, 2 );
    m_bandK = 1.0f / std::max( 0.2f, p[chord::BAND_Q] );
    m_sweep = p[chord::SWEEP];
    m_sweepRate = p[chord::SWEEP_RATE];
    m_bits = p[chord::CRUSH];
    m_crushMix = p[chord::CRUSH_MIX];
    m_phaser = p[chord::PHASER];
    m_phaserRate = p[chord::PHASER_RATE];
    m_dipGain = dbToGain( p[chord::DIP] );
    m_wave = p[chord::WAVE];
    m_pw = p[chord::PULSE_WIDTH];
    m_pwm = p[chord::PWM];
    m_pwmRate = p[chord::PWM_RATE];
    m_sub = p[chord::SUB];
    m_noise = p[chord::NOISE];
    m_filter = clampv( static_cast<int>( std::lround( p[chord::FILTER] ) ), 0, FilterModels - 1 );   // (not the comb)
    m_filterMode = p[chord::FILTER_MODE];
    m_res = p[chord::RESONANCE];
    m_filtLink = p[chord::FILT_LINK] > 0.5f;
    m_filtA = p[chord::FILT_ATTACK] * 0.001f;
    m_filtD = p[chord::FILT_DECAY] * 0.001f;
    m_filtS = p[chord::FILT_SUSTAIN];
    m_waves = waveSettings( p + chord::WAVES );
    PadLayerSettings b = padLayerSettings( p + chord::BODY );
    b.m_gain = BodyGain;
    b.m_cutoffHz = m_bright;
    b.m_resonance = m_res;
    b.m_envOctaves = m_envAmt;
    b.m_attackS = m_attack;
    b.m_decayS = m_decay;
    b.m_sustain = m_sustain;
    b.m_releaseS = m_release;
    m_body.set( b );
}

void ChordSynth::noteOn( int pitch, float velocity, double late )
{
    // A free voice, else the oldest.
    int      pick = 0;
    uint32_t oldest = 0;
    for ( int i = 0; i < Voices; ++i )
    {
        if ( !m_v[i].m_active )
        {
            pick = i;
            break;
        }
        const uint32_t age = m_clock - m_v[i].m_age;
        if ( age >= oldest )
        {
            oldest = age;
            pick = i;
        }
    }
    Voice &v = m_v[pick];
    if ( v.m_active )
        m_body.noteOff( static_cast<int>( v.m_age & 0x7FFFFFFFu ) );   // (a voice taken from a tone still held)
    v.m_active = true;
    v.m_pitch = pitch;
    v.m_vel = clampv( velocity, 0.0f, 1.0f );
    v.m_age = m_clock++;
    v.m_n = 0;
    v.m_rng.seed( 0x4E4F495345ull + static_cast<uint64_t>( v.m_age ) * 0x9E3779B97F4A7C15ull );   // "NOISE"
    const double hz = midiToHz( pitch + 12 * m_octave );
    const double spread = std::pow( 2.0, m_detune / 1200.0 );
    v.m_hz = hz;
    v.m_a.set( hz / spread, m_sr, m_wave, m_pw );
    v.m_b.set( hz * spread, m_sr, m_wave, m_pw );
    v.m_subPhase = 0.0;
    v.m_subStep = 0.5 * hz / m_sr;
    v.m_a.restart( 0.0, late );
    v.m_b.restart( 0.37, late );
    v.m_amp.setTimes( m_attack, m_decay, m_sustain, m_release );
    v.m_amp.noteOn();
    v.m_amp.advanceAttack( late );
    v.m_fenv = std::pow( m_fenvDecay, late );
    v.m_filt.setTimes( m_filtA, m_filtD, m_filtS, m_release );
    v.m_filt.noteOn();
    m_body.noteOn( pitch + 12 * m_octave, v.m_vel, static_cast<int>( v.m_age & 0x7FFFFFFFu ) );
}

void ChordSynth::noteOff( int pitch )
{
    for ( Voice &v : m_v )
        if ( v.m_active && v.m_pitch == pitch )
        {
            v.m_amp.noteOff();
            v.m_filt.noteOff();
            m_body.noteOff( static_cast<int>( v.m_age & 0x7FFFFFFFu ) );
        }
}

void ChordSynth::setBus( int64_t sample )
{
    const float  fs = static_cast<float>( m_sr );
    const double t = static_cast<double>( sample ) / m_sr;
    const float  centre =
        m_bandHz * static_cast<float>( std::pow( 2.0, m_sweep * std::sin( TwoPiD * m_sweepRate * t ) ) );
    m_bandL.setK( centre, m_bandK, fs );
    m_bandR.setK( centre, m_bandK, fs );
    m_dipL.setQ( 600.0f, 0.7f, fs );
    m_dipR.setQ( 600.0f, 0.7f, fs );
    // The phaser's notches sweep 300 Hz .. 3 kHz; one first-order all-pass coefficient for all four stages.
    const double ph = 0.5 + 0.5 * std::sin( TwoPiD * m_phaserRate * t + 1.1 );
    const double fc = 300.0 * std::pow( 10.0, ph );
    const double w = std::tan( TwoPiD * 0.5 * std::min( fc, 0.45 * m_sr ) / m_sr );
    m_apCoef = static_cast<float>( ( w - 1.0 ) / ( w + 1.0 ) );
}

void ChordSynth::process( float *L, float *R, int n, int64_t sample )
{
    const float fs = static_cast<float>( m_sr );
    // Width 1: oscillator a hard left, b hard right; width 0: both in the middle (constant power).
    const float near = std::cos( 0.25f * Pi * ( 1.0f - m_width ) ), far = std::sin( 0.25f * Pi * ( 1.0f - m_width ) );
    const double       spread = std::pow( 2.0, m_detune / 1200.0 );
    const FilterModelE model = static_cast<FilterModelE>( std::max( 0, m_filter - 1 ) );
    const float        feedback = FilterVoicing::feedback( model, m_res );
    for ( int i = 0; i < n; ++i )
    {
        L[i] = 0.0f;
        R[i] = 0.0f;
    }
    // The tones that end within this span, in order: the second body lets each go at its very sample.
    std::pair<int, int> ends[Voices];
    int                 ended = 0;
    for ( Voice &v : m_v )
    {
        if ( !v.m_active ) continue;
        for ( int i = 0; i < n; ++i )
        {
            // The slow things follow every eighth sample of the note (its own clock, not the host's): the filter its
            // envelope, the pulse's width its breath, the tables their walk.
            if ( ( v.m_n & 7u ) == 0 )
            {
                const double open = m_filtLink ? v.m_fenv : v.m_filt.level();
                const float  fc =
                    std::min( 0.45f * fs, m_bright * static_cast<float>( std::pow( 2.0, m_envAmt * open ) ) );
                v.m_lpA.setQ( fc, 0.7071f + 6.0f * m_res * m_res, fs );
                v.m_lpB.copyCoefficients( v.m_lpA );
                if ( m_filter > 0 ) v.m_g = std::tan( Pi * fc / fs );
                if ( m_pwm > 0.0f )
                {
                    const double turn = TwoPiD * m_pwmRate * static_cast<double>( v.m_n ) / m_sr + 0.7 * v.m_pitch;
                    const float  by = 0.4f * m_pwm;
                    v.m_a.set( v.m_hz / spread, m_sr, m_wave,
                               clampv( m_pw + by * static_cast<float>( std::sin( turn ) ), 0.05f, 0.95f ) );
                    v.m_b.set( v.m_hz * spread, m_sr, m_wave,
                               clampv( m_pw + by * static_cast<float>( std::sin( turn + 1.9 ) ), 0.05f, 0.95f ) );
                }
                v.m_wave[0].control( m_waves, v.m_hz / spread, m_sr, 8 );
                v.m_wave[1].control( m_waves, v.m_hz * spread, m_sr, 8 );
            }
            ++v.m_n;
            const float e = v.m_amp.process() * v.m_vel;
            v.m_filt.process();
            // Its envelope ended: free at this very sample. (Freed at the span's end, it ran its filters on for a
            // host-dependent while, and a voice taken again started from a state the blocks had chosen.)
            if ( !v.m_amp.isActive() )
            {
                ends[ended++] = { i, static_cast<int>( v.m_age & 0x7FFFFFFFu ) };
                v.m_active = false;
                break;
            }
            float a = v.m_wave[0].tick( v.m_a.next() ), b = v.m_wave[1].tick( v.m_b.next() );
            if ( m_sub > 0.0f )
            {
                const float s = m_sub * subWave( m_waves.m_subWave, v.m_subPhase );
                v.m_subPhase += v.m_subStep;
                v.m_subPhase -= std::floor( v.m_subPhase );
                a += s;
                b += s;
            }
            if ( m_noise > 0.0f )
            {
                a += m_noise * v.m_rng.bipolar();
                b += m_noise * v.m_rng.bipolar();
            }
            if ( m_filter > 0 )
            {
                a = 1.4f * v.m_lane[0].tick( model, 0.5f * a, v.m_g, feedback, m_filterMode ) * e;
                b = 1.4f * v.m_lane[1].tick( model, 0.5f * b, v.m_g, feedback, m_filterMode ) * e;
            }
            else
            {
                a = v.m_lpA.lp( a ) * e;
                b = v.m_lpB.lp( b ) * e;
            }
            v.m_fenv *= m_fenvDecay;
            L[i] += a * near + b * far;
            R[i] += b * near + a * far;
        }
    }
    const float levels = std::pow( 2.0f, m_bits - 1.0f );
    for ( int i = 0; i < n; ++i )
    {
        if ( ( ( sample + i ) & 15 ) == 0 ) setBus( sample + i );
        float lp, bp, hp;
        m_bandL.tick( L[i], lp, bp, hp );
        float l = m_band == 2 ? 0.7f * L[i] : ( m_band == 1 ? hp : bp * m_bandL.m_k );
        m_bandR.tick( R[i], lp, bp, hp );
        float r = m_band == 2 ? 0.7f * R[i] : ( m_band == 1 ? hp : bp * m_bandR.m_k );
        // A few bits, mixed in.
        l += m_crushMix * ( std::round( l * levels ) / levels - l );
        r += m_crushMix * ( std::round( r * levels ) / levels - r );
        // The phaser: four first-order all-passes, their sum with the dry signal (notches), at the depth Phaser.
        float xl = l, xr = r;
        for ( int s = 0; s < 4; ++s )
        {
            const float yl = m_apCoef * xl + m_apL[s];
            m_apL[s] = xl - m_apCoef * yl;
            xl = yl;
            const float yr = m_apCoef * xr + m_apR[s];
            m_apR[s] = xr - m_apCoef * yr;
            xr = yr;
        }
        l = l + m_phaser * 0.5f * ( xl - l );
        r = r + m_phaser * 0.5f * ( xr - r );
        // The dip at 600 Hz.
        m_dipL.tick( l, lp, bp, hp );
        l += ( m_dipGain - 1.0f ) * bp * m_dipL.m_k;
        m_dipR.tick( r, lp, bp, hp );
        r += ( m_dipGain - 1.0f ) * bp * m_dipR.m_k;
        L[i] = l;
        R[i] = r;
    }
    std::sort( ends, ends + ended );
    int done = 0;
    for ( int k = 0; k < ended; ++k )
    {
        m_body.process( L + done, R + done, ends[k].first - done );
        done = ends[k].first;
        m_body.noteOff( ends[k].second );
    }
    m_body.process( L + done, R + done, n - done );
}

}   // namespace tot
