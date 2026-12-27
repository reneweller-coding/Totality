/**
 * @file Drone.cpp
 * @brief The drone and the texture.
 * @author Rene Weller
 */
#include "tot/synth/Drone.h"
#include "tot/Params.h"
#include "tot/synth/Kick.h"
#include <algorithm>
#include <cmath>

namespace tot
{

namespace
{
constexpr double TwoPiD = 6.283185307179586;   ///< 2 pi
constexpr float  BodyGain = 2.4f;              ///< brings a second body to the voices' level (testSecondBody)
/** The organ's drawbars as multiples of the note. */
constexpr int BarHarmonic[8] = { 1, 2, 3, 4, 5, 6, 8, 10 };
/** The breath's resonances as multiples of the note (the fourth harmonic, not the third: a fifth would sing along). */
constexpr double RingHarmonic[3] = { 1.0, 2.0, 4.0 };
/** Their share. */
constexpr float RingShare[3] = { 1.0f, 0.6f, 0.3f };
/** The rain's four resonances, Hz. */
constexpr float DropHz[4] = { 1900.0f, 3100.0f, 4700.0f, 7300.0f };
}   // namespace

// ------------------------------------------------------------------------------------------------------------ drone

void Drone::prepare( double sampleRate )
{
    m_sr = sampleRate;
    m_amp.setSampleRate( sampleRate );
    m_barber.prepare( sampleRate );
    prepareWavetables();
    m_body.prepare( sampleRate, 0x44524F4E45ull );   // "DRONE"
    reset();
}

void Drone::reset()
{
    m_amp.kill();
    m_lpL.reset();
    m_lpR.reset();
    m_barber.reset();
    m_body.silence();
    m_tick = 0;
    m_subPhase = 0.0;
    for ( int c = 0; c < 2; ++c )
    {
        m_source[c].start( 0.37 * c );
        m_lane[c].clear();
        m_phase[c] = 0.0;
        m_rng[c].seed( 0x44524F4E4500ull + static_cast<uint64_t>( c ) );   // "DRONE"
        for ( Svf &r : m_ring[c] ) r.reset();
    }
}

void Drone::update( const float *v )
{
    m_level = v[drone::LEVEL] <= -59.9f ? 0.0f : dbToGain( v[drone::LEVEL] );
    m_octave = static_cast<int>( std::lround( v[drone::OCTAVE] ) );
    m_detune = v[drone::DETUNE];
    m_cutoff = v[drone::CUTOFF];
    m_res = v[drone::RESONANCE];
    m_sweep = v[drone::SWEEP];
    m_sweepBeats = 4.0 * v[drone::SWEEP_BARS];
    m_attack = v[drone::ATTACK];
    m_release = v[drone::RELEASE];
    m_wave = static_cast<DroneWaveE>( std::lround( v[drone::WAVE] ) );
    m_colour = clampv( v[drone::COLOUR], 0.0f, 1.0f );
    m_octaveMix = clampv( v[drone::OCTAVE_MIX], 0.0f, 1.0f );
    m_barber.set( v[drone::BARBER_RATE], v[drone::BARBER] );
    m_waves = waveSettings( v + drone::WAVES );
    m_sub = 0.7f * clampv( v[drone::SUB], 0.0f, 1.0f );
    m_filter = clampv( static_cast<int>( std::lround( v[drone::FILTER] ) ), 0, FilterModels - 1 );   // (not the comb)
    m_filterMode = v[drone::FILTER_MODE];
    PadLayerSettings b = padLayerSettings( v + drone::BODY );
    b.m_gain = BodyGain;
    b.m_cutoffHz = m_cutoff;
    b.m_resonance = m_res;
    b.m_envOctaves = 0.0f;
    b.m_attackS = m_attack;
    b.m_releaseS = m_release;
    m_body.set( b );
}

void Drone::tune()
{
    const double spread = std::pow( 2.0, m_detune / 1200.0 );
    const double hz[2] = { m_hz / spread, m_hz * spread };
    switch ( m_wave )
    {
    case DroneWaveE::ORGAN:
    {
        // A formant over the drawbars, from the lowest to the highest; as loud wherever it stands.
        const float at = 3.4f * m_colour;
        float       sum = 0.0f;
        for ( int k = 0; k < Bars; ++k )
        {
            const float d = ( std::log2( static_cast<float>( BarHarmonic[k] ) ) - at ) / 1.1f;
            float       a = std::exp( -d * d );
            if ( BarHarmonic[k] == 2 || BarHarmonic[k] == 4 || BarHarmonic[k] == 8 ) a += m_octaveMix * 0.6f;
            if ( BarHarmonic[k] * hz[1] > 0.45 * m_sr ) a = 0.0f;
            m_bar[k] = a;
            sum += 0.5f * a * a;
        }
        const float norm = 0.5f / std::sqrt( std::max( sum, 1.0e-6f ) );
        for ( float &a : m_bar ) a *= norm;
        for ( int c = 0; c < 2; ++c ) m_step[c] = hz[c] / m_sr;
        break;
    }
    case DroneWaveE::FM:
        for ( int c = 0; c < 2; ++c ) m_step[c] = hz[c] / m_sr;
        // The index no higher than its side bands fit under the Nyquist frequency.
        m_index = std::min( 0.3f + 5.0f * m_colour * m_colour,
                            static_cast<float>( std::max( 0.0, 0.22 * m_sr / m_hz - 1.0 ) ) );
        break;
    case DroneWaveE::BREATH:
    {
        const float q = 5.0f * std::pow( 24.0f, m_colour );
        for ( int c = 0; c < 2; ++c )
            for ( int k = 0; k < Rings; ++k )
                m_ring[c][k].setQ( static_cast<float>( std::min( hz[c] * RingHarmonic[k], 0.4 * m_sr ) ), q,
                                   static_cast<float>( m_sr ) );
        // White noise of a third's power through a band of pi / 2 f / Q: back to a saw's level.
        const double through = TwoPiD / 4.0 * m_hz / q / ( 0.5 * m_sr ) / 3.0;
        m_ringGain = static_cast<float>( 0.42 / std::sqrt( through ) );
        break;
    }
    default:
        for ( int c = 0; c < 2; ++c )
        {
            const bool  pulse = m_wave == DroneWaveE::PULSE;
            const float width = pulse ? 0.5f - 0.38f * m_colour + 0.07f * m_breathe[c] : 0.5f;
            m_osc[c].set( hz[c], m_sr, pulse ? 1.0f : 0.0f, width );
            if ( m_octaveMix > 0.0f ) m_up[c].set( 2.0 * hz[1 - c], m_sr, pulse ? 1.0f : 0.0f, width );
        }
        break;
    }
}

void Drone::noteOn( int pitch, float velocity )
{
    m_hz = midiToHz( pitch + 12 * m_octave );
    while ( m_hz < 150.0 ) m_hz *= 2.0;   // above the band the kick and the rumble own
    m_vel = clampv( velocity, 0.0f, 1.0f );
    tune();
    m_body.noteOff( m_note );
    m_body.noteOn( static_cast<int>( std::lround( 69.0 + 12.0 * std::log2( m_hz / 440.0 ) ) ), m_vel, ++m_note );
    m_amp.setTimes( m_attack, 0.1f, 1.0f, m_release );
    m_amp.noteOn();
}

void Drone::noteOff()
{
    m_amp.noteOff();
    m_body.noteOff( m_note );
}

void Drone::at( double beat )
{
    const float  fs = static_cast<float>( m_sr );
    const double turn = std::sin( TwoPiD * beat / m_sweepBeats );
    const float  fc = std::min( 0.45f * fs, m_cutoff * static_cast<float>( std::pow( 2.0, m_sweep * turn ) ) );
    m_lpL.set( fc, m_res, fs );
    m_lpR.copyCoefficients( m_lpL );
    m_g = std::tan( Pi * fc / fs );
    // The pulses breathe over 13 and 17 beats, the FM's index follows the sweep.
    m_breathe[0] = static_cast<float>( std::sin( TwoPiD * beat / 13.0 ) );
    m_breathe[1] = static_cast<float>( std::sin( TwoPiD * beat / 17.0 + 1.0 ) );
    m_indexMotion = static_cast<float>( 0.7 + 0.3 * std::sin( TwoPiD * beat / m_sweepBeats + 0.8 ) );
    if ( m_amp.isActive() ) tune();
}

float Drone::tone( int c )
{
    switch ( m_wave )
    {
    case DroneWaveE::ORGAN:
    case DroneWaveE::FM:
    {
        m_phase[c] += m_step[c];
        m_phase[c] -= std::floor( m_phase[c] );
        if ( m_wave == DroneWaveE::ORGAN )
        {
            float x = 0.0f;
            for ( int k = 0; k < Bars; ++k )
                if ( m_bar[k] > 0.001f ) x += m_bar[k] * sin01( BarHarmonic[k] * m_phase[c] );
            return x;
        }
        const double bend = static_cast<double>( m_index * m_indexMotion * sin01( 2.0 * m_phase[c] ) ) / TwoPiD;
        return 0.7f * ( sin01( m_phase[c] + bend ) + m_octaveMix * 0.7f * sin01( 2.0 * m_phase[c] + bend ) ) /
               ( 1.0f + 0.5f * m_octaveMix );
    }
    case DroneWaveE::BREATH:
    {
        const float nz = m_rng[c].bipolar();
        float       x = 0.0f, lp, bp, hp;
        for ( int k = 0; k < Rings; ++k )
        {
            m_ring[c][k].tick( nz, lp, bp, hp );
            x += bp * m_ring[c][k].m_k * ( k == 0 ? 1.0f : RingShare[k] * ( 0.5f + m_octaveMix ) );
        }
        return x * m_ringGain;
    }
    default:
    {
        const float x = m_osc[c].next();
        return m_octaveMix > 0.0f ? ( x + 0.7f * m_octaveMix * m_up[c].next() ) / ( 1.0f + 0.25f * m_octaveMix ) : x;
    }
    }
}

void Drone::process( float *L, float *R, int n )
{
    const double       spread = std::pow( 2.0, m_detune / 1200.0 );
    const FilterModelE model = static_cast<FilterModelE>( std::max( 0, m_filter - 1 ) );
    const float        feedback = FilterVoicing::feedback( model, m_res );
    // The sub: an octave under the note, or on it where an octave under would be the kick's (under 32 Hz nobody hears it).
    const double subStep = ( m_hz >= 64.0 ? 0.5 : 1.0 ) * m_hz / m_sr;
    for ( int i = 0; i < n; ++i )
    {
        if ( !m_amp.isActive() )
        {
            for ( ; i < n; ++i ) L[i] = R[i] = 0.0f;
            break;
        }   // resting, from the sample it ended
        if ( m_tick <= 0 )
        {
            m_tick = 16;
            m_source[0].control( m_waves, m_hz / spread, m_sr, 16 );
            m_source[1].control( m_waves, m_hz * spread, m_sr, 16 );
        }
        --m_tick;
        const float e = m_amp.process() * m_vel;
        float       l = m_source[0].tick( m_source[0].own() ? tone( 0 ) : 0.0f );
        float       r = m_source[1].tick( m_source[1].own() ? tone( 1 ) : 0.0f );
        if ( m_sub > 0.0f )
        {
            const float s = m_sub * subWave( m_waves.m_subWave, m_subPhase );
            m_subPhase += subStep;
            m_subPhase -= std::floor( m_subPhase );
            l += s;
            r += s;
        }
        L[i] = e *
               ( m_filter > 0 ? 1.4f * m_lane[0].tick( model, 0.5f * l, m_g, feedback, m_filterMode ) : m_lpL.lp( l ) );
        R[i] = e *
               ( m_filter > 0 ? 1.4f * m_lane[1].tick( model, 0.5f * r, m_g, feedback, m_filterMode ) : m_lpR.lp( r ) );
    }
    m_body.process( L, R, n );
    for ( int i = 0; i < n; ++i )
    {
        L[i] *= m_level;
        R[i] *= m_level;
    }
    m_barber.process( L, R, n );
}

// ---------------------------------------------------------------------------------------------------------- texture

void Texture::prepare( double sampleRate )
{
    m_sr = sampleRate;
    m_gainStep = static_cast<float>( 1.0 / ( 2.0 * sampleRate ) );
    reset();
}

void Texture::reset()
{
    for ( int c = 0; c < 2; ++c )
    {
        Side &s = m_s[c];
        s.m_rng.seed( 0x5445585455524500ull + static_cast<uint64_t>( c ) );   // "TEXTURE"
        s.m_burst = 0.0f;
        s.m_walk = 0.0f;
        s.m_crackleBand.reset();
        s.m_erosionBand.reset();
        s.m_hissLp.reset();
        const float fs = static_cast<float>( m_sr );
        s.m_crackleBand.setQ( 2500.0f, 1.2f, fs );
        s.m_erosionBand.setQ( 900.0f, 0.8f, fs );
        s.m_hissLp.setQ( 6000.0f, 0.7071f, fs );
        s.m_burstDecay = static_cast<float>( std::exp( -1.0 / ( 0.0015 * m_sr ) ) );
        s.m_more.seed( 0x5745415448455200ull + static_cast<uint64_t>( c ) );   // "WEATHER"
        s.m_turn = 0.0f;
        for ( int k = 0; k < 4; ++k )
        {
            s.m_drop[k].reset();
            s.m_drop[k].setQ( DropHz[k] * ( c == 0 ? 1.0f : 1.07f ), 9.0f, fs );
            s.m_dropHit[k] = 0.0f;
        }
        for ( int k = 0; k < 2; ++k )
        {
            s.m_gust[k].reset();
            s.m_formant[k].reset();
        }
        s.m_hush.reset();
        s.m_hush.setQ( 3200.0f, 0.7071f, fs );
        // The locked groove: thirty clicks of one bar, their places and sizes drawn once.
        Rng g;
        g.seed( 0x4C4F434B45440000ull + static_cast<uint64_t>( c ) );   // "LOCKED"
        s.m_groove.assign( GrooveTicks, 0.0f );
        for ( int k = 0; k < 30; ++k )
        {
            const float u = g.uniform();
            s.m_groove[static_cast<size_t>( g.below( GrooveTicks ) )] = 0.3f + 2.2f * u * u * u;
        }
    }
    m_humPhase = 0.0;
    m_gain = 0.0f;
    m_on = false;
    m_slow.seed( 0x534C4F5700ull );   // "SLOW"
    m_count = 0;
    m_beat = m_beatStep = 0.0;
    m_since = 0;
    m_tick = -1;
    m_gustSlow = m_gustFast = m_gustGain = 0.0f;
    m_syllable = m_sylTarget = 0.0f;
    m_sylLeft = m_phrase = 0;
}

void Texture::update( const float *v, int keyRoot )
{
    m_level = v[texture::LEVEL] <= -59.9f ? 0.0f : dbToGain( v[texture::LEVEL] );
    m_crackle = v[texture::CRACKLE];
    m_hum = v[texture::HUM];
    // 03.12.2026: on the kick's note, not at the mains' 50 Hz, G1 +35 cents in every key (Drone.h).
    m_humHz = Kick::tuneToKey( keyRoot, static_cast<int>( KickTuneE::KEY ), v[texture::HUM_HZ] );
    m_erosion = v[texture::EROSION];
    m_width = v[texture::WIDTH];
    m_wind = v[texture::WIND];
    m_rain = v[texture::RAIN];
    m_locked = v[texture::LOCKED];
    m_whisper = v[texture::WHISPER];
}

void Texture::at( double beat, double bpm )
{
    m_beat = beat;
    m_beatStep = bpm / 60.0 / m_sr;
    m_since = 0;
}

void Texture::control()
{
    const float fs = static_cast<float>( m_sr ), dt = static_cast<float>( ControlStep / m_sr );
    // The gusts: two processes that wander about nought (Ornstein and Uhlenbeck's), 9 s and 1.5 s long.
    const auto wander = [&]( float x, float tau )
    { return x + dt / tau * -x + std::sqrt( 2.0f * dt / tau ) * 1.7f * m_slow.bipolar(); };
    m_gustSlow = wander( m_gustSlow, 9.0f );
    m_gustFast = wander( m_gustFast, 1.5f );
    const float g = clampv( 0.8f * m_gustSlow + 0.4f * m_gustFast, -1.6f, 1.6f );
    m_gustGain = 0.7f * std::exp( 0.5f * g );   // 7 dB either way
    // The syllables: every 0.12 to 0.26 s new formants, five to twelve of them a phrase, then 1 to 4 s of nothing.
    if ( --m_sylLeft <= 0 )
    {
        if ( m_phrase <= 0 )
        {
            m_phrase = 5 + m_slow.below( 8 );
            m_sylTarget = 0.0f;
            m_sylLeft = static_cast<int>( ( 1.0f + 3.0f * m_slow.uniform() ) / dt );
        }
        else
        {
            --m_phrase;
            m_sylTarget = 0.4f + 0.6f * m_slow.uniform();
            m_sylLeft = static_cast<int>( ( 0.12f + 0.14f * m_slow.uniform() ) / dt );
            const float f1 = 350.0f * std::pow( 2.4f, m_slow.uniform() ),
                        f2 = 1000.0f * std::pow( 2.6f, m_slow.uniform() );
            for ( Side &s : m_s )
            {
                s.m_formant[0].setQ( f1, 5.0f, fs );
                s.m_formant[1].setQ( f2, 7.0f, fs );
            }
        }
    }
    // The last third of a syllable closes.
    const float to = m_sylLeft * dt < 0.05f ? 0.0f : m_sylTarget;
    m_syllable += ( to - m_syllable ) * std::min( 1.0f, dt / 0.018f );
    for ( int c = 0; c < 2; ++c )
    {
        const float off = c == 0 ? 0.94f : 1.06f;
        m_s[c].m_gust[0].setQ( off * 420.0f * std::pow( 2.0f, 0.55f * g ), 3.5f, fs );
        m_s[c].m_gust[1].setQ( off * 1150.0f * std::pow( 2.0f, 0.45f * g ), 6.0f, fs );
    }
}

void Texture::process( float *L, float *R, int n )
{
    const float rate = static_cast<float>( 10.0 * m_crackle / m_sr );   // clicks per sample
    const float walkStep = static_cast<float>( 1.0 / m_sr );
    float       out[2];
    for ( int i = 0; i < n; ++i )
    {
        if ( !m_on && m_gain <= 0.0f )
        {
            for ( ; i < n; ++i ) L[i] = R[i] = 0.0f;
            break;
        }   // faded out: resting
        m_gain = m_on ? std::min( 1.0f, m_gain + m_gainStep ) : std::max( 0.0f, m_gain - m_gainStep );
        m_humPhase += m_humHz / m_sr;
        m_humPhase -= std::floor( m_humPhase );
        const double p = TwoPiD * m_humPhase;
        const float  hum = static_cast<float>( std::sin( p ) + 0.5 * std::sin( 2 * p ) + 0.3 * std::sin( 3 * p ) +
                                               0.15 * std::sin( 5 * p ) ) *
                           0.35f * m_hum;
        const bool weather = m_wind > 0.0f || m_whisper > 0.0f;
        if ( weather && --m_count <= 0 )
        {
            m_count = ControlStep;
            control();
        }
        // The locked groove's place in its bar.
        bool click = false;
        if ( m_locked > 0.0f )
        {
            const double bar = 0.25 * ( m_beat + m_since * m_beatStep );
            const int    tick = static_cast<int>( ( bar - std::floor( bar ) ) * GrooveTicks );
            click = tick != m_tick;
            m_tick = tick;
        }
        ++m_since;
        for ( int c = 0; c < 2; ++c )
        {
            Side &s = m_s[c];
            // A click: a burst whose size is heavy-tailed (the cube of a uniform: many ticks, a few pops).
            if ( s.m_rng.uniform() < rate )
            {
                const float u = s.m_rng.uniform();
                s.m_burst += 0.2f + 2.5f * u * u * u;
            }
            const float nz = s.m_rng.bipolar();
            float       lp, bp, hp;
            s.m_crackleBand.tick( nz * s.m_burst, lp, bp, hp );
            const float crackle = bp * s.m_crackleBand.m_k;
            s.m_burst *= s.m_burstDecay;
            const float hiss = s.m_hissLp.lp( nz ) * 0.02f * m_crackle;
            // Erosion: band noise under a slow random walk of its level.
            s.m_walk += walkStep * ( s.m_rng.bipolar() * 3.0f - s.m_walk * 0.3f );
            s.m_erosionBand.tick( s.m_rng.bipolar(), lp, bp, hp );
            const float erosion =
                bp * s.m_erosionBand.m_k * m_erosion * 0.25f * ( 0.6f + 0.4f * std::tanh( s.m_walk * 4.0f ) );
            out[c] = crackle * 0.5f + hiss + erosion + hum;
            if ( m_wind > 0.0f )
            {
                const float w = s.m_more.bipolar() * m_gustGain;
                float       a, b;
                s.m_gust[0].tick( w, lp, a, hp );
                s.m_gust[1].tick( w, lp, b, hp );
                out[c] += m_wind * 1.3f * ( a * s.m_gust[0].m_k + 0.45f * b * s.m_gust[1].m_k );
            }
            if ( m_rain > 0.0f )
            {
                const float u = s.m_more.uniform(), perSample = static_cast<float>( 420.0 / m_sr ) * m_rain;
                if ( u < perSample )
                {
                    const float size = s.m_more.uniform();
                    s.m_dropHit[s.m_more.below( 4 )] += 0.25f + 2.6f * size * size * size;
                }
                float drops = 0.0f;
                for ( int k = 0; k < 4; ++k )
                {
                    s.m_drop[k].tick( s.m_dropHit[k], lp, bp, hp );
                    s.m_dropHit[k] = 0.0f;
                    drops += bp;
                }
                s.m_hush.tick( u - 0.5f, lp, bp, hp );
                out[c] += 0.36f * drops * ( 0.4f + 0.6f * m_rain ) + 0.022f * m_rain * hp;
            }
            if ( m_locked > 0.0f )
            {
                if ( click ) s.m_turn += s.m_groove[static_cast<size_t>( m_tick )];
                if ( s.m_turn > 1.0e-5f )
                {
                    out[c] += m_locked * 0.55f * s.m_turn * nz;
                    s.m_turn *= s.m_burstDecay;
                }
            }
            if ( m_whisper > 0.0f )
            {
                const float w = s.m_more.bipolar() * m_syllable;
                float       a, b;
                s.m_formant[0].tick( w, lp, a, hp );
                s.m_formant[1].tick( w, lp, b, hp );
                out[c] += m_whisper * 1.5f * ( 0.7f * a * s.m_formant[0].m_k + b * s.m_formant[1].m_k );
            }
        }
        const float mid = 0.5f * ( out[0] + out[1] ), side = 0.5f * ( out[0] - out[1] ) * m_width;
        L[i] = ( mid + side ) * m_level * m_gain;
        R[i] = ( mid - side ) * m_level * m_gain;
    }
}

}   // namespace tot
