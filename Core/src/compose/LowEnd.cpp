/**
 * @file LowEnd.cpp
 * @brief The pull between kick and rumble, measured and set.
 * @author Rene Weller
 */
#include "tot/compose/LowEnd.h"
#include "tot/synth/Kick.h"
#include "tot/synth/Rumble.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>

namespace tot
{

namespace
{

constexpr double Rate = 24000.0;   ///< enough for a band that ends at 150 Hz, and half the work
constexpr int    Block = 32;       ///< samples rendered at a time
constexpr int    Slots = 16;            ///< the beat in sixteen slots
constexpr int    Beats = 5;             ///< the hall's level has settled after four beats; the fifth is measured
constexpr float  KickFreeDb = -20.0f;   ///< the kick re its peak where it is out of the rumble's way
constexpr float  ShortestDecay = 140;   ///< ms: a kick shorter than that is a click

/** @brief The power in the sixteen slots of the beat. */
using BeatT = std::array<double, Slots>;

/**
 * @brief The kick and the rumble over the beat, 30 to 150 Hz, the last beat of @p beats (less than one: from the kick's
 *        start as far as that; without a rumble).
 * @param[in]  kick       the kick's values
 * @param[in]  rumble     the rumble's values
 * @param[in]  bpm        the tempo
 * @param[in]  keyRoot    the key's root, 0 = C
 * @param[in]  beats      how many beats are played
 * @param[out] kickOut    the kick's power per slot
 * @param[out] rumbleOut  the rumble's power per slot, or null: no rumble is played
 */
void play( const float *kick, const float *rumble, double bpm, int keyRoot, double beats, BeatT &kickOut,
           BeatT *rumbleOut )
{
    float kv[64] = {};
    std::copy_n( kick, static_cast<int>( kick::COUNT ), kv );
    Kick::constrain( kv, 0.0, keyRoot );
    auto k = std::make_unique<Kick>();
    k->prepare( Rate );
    k->update( kv, keyRoot );
    std::unique_ptr<Rumble> r;
    if ( rumbleOut != nullptr )
    {
        r = std::make_unique<Rumble>();
        r->prepare( Rate, Block );
        r->setTempo( bpm );
        r->update( rumble, k->tunedEndHz() );
    }
    // 30 to 150 Hz: two Butterworth sections.
    Svf hp[2], lp[2];
    for ( int i = 0; i < 2; ++i )
    {
        hp[i].setK( 30.0f, 1.41421356f, static_cast<float>( Rate ) );
        lp[i].setK( 150.0f, 1.41421356f, static_cast<float>( Rate ) );
        hp[i].reset();
        lp[i].reset();
    }
    const auto band = [&]( int i, float x )
    {
        float l, b, h;
        hp[i].tick( x, l, b, h );
        lp[i].tick( h, l, b, h );
        return static_cast<double>( l );
    };
    const double beat = 60.0 / bpm * Rate;
    const int    n = static_cast<int>( beat * beats );
    kickOut.fill( 0.0 );
    if ( rumbleOut != nullptr ) rumbleOut->fill( 0.0 );
    std::vector<float> ko( Block ), body( Block ), ro( Block );
    int                next = 0;
    for ( int s = 0; s < n; )
    {
        const int at = static_cast<int>( std::ceil( next * beat ) );
        if ( next < beats && at <= s )
        {
            const double late = at - next * beat;
            k->trigger( 1.0f, late );
            if ( r ) r->kick( late, k->asymptoticPhase(), k->tunedEndHz() );
            ++next;
        }
        int m = std::min( Block, n - s );
        if ( next < beats ) m = std::min( m, std::max( 1, static_cast<int>( std::ceil( next * beat ) ) - s ) );
        k->process( ko.data(), body.data(), m );
        if ( r ) r->process( body.data(), ro.data(), m );
        for ( int i = 0; i < m; ++i )
        {
            const double pos = ( s + i ) / beat;
            const size_t slot =
                static_cast<size_t>( std::min( Slots - 1, static_cast<int>( ( pos - std::floor( pos ) ) * Slots ) ) );
            const double a = band( 0, ko[static_cast<size_t>( i )] );
            const double b = r ? band( 1, ro[static_cast<size_t>( i )] ) : 0.0;
            if ( pos < beats - 1.0 ) continue;
            kickOut[slot] += a * a;
            if ( rumbleOut != nullptr ) ( *rumbleOut )[slot] += b * b;
        }
        s += m;
    }
}

/**
 * @brief A power ratio in dB.
 * @param[in] a  the power
 * @param[in] b  the one it is held against
 * @return the ratio in dB
 */
float db( double a, double b )
{
    return static_cast<float>( 10.0 * std::log10( ( a + 1e-20 ) / ( b + 1e-20 ) ) );
}

/**
 * @brief @p v on the grid of @p step.
 * @param[in] v     the value
 * @param[in] step  the grid
 * @return the nearest value on it
 */
float snap( float v, float step )
{
    return std::round( v / step ) * step;
}

}   // namespace

namespace
{

/**
 * @brief The fit itself (fitLowEnd without its memory).
 * @param[in] kick     the kick's values
 * @param[in] rumble   the rumble's values
 * @param[in] bpm      the tempo
 * @param[in] keyRoot  the key's root, 0 = C
 * @param[in] swellDb  how far under the kick the rumble swells back to, in dB
 * @param[in] free     the sixteenth of the beat by which the kick is out of the way
 * @return what the kick and the rumble are set to
 */
LowEndFit measureFit( const float *kick, const float *rumble, double bpm, int keyRoot, float swellDb, int free )
{
    LowEndFit fit;
    float     kv[64] = {}, rv[64] = {};
    std::copy_n( kick, static_cast<int>( kick::COUNT ), kv );
    std::copy_n( rumble, static_cast<int>( rumble::COUNT ), rv );
    // The kick: shorter by an eighth at a time until its slot is free.
    const int slot = std::clamp( free, 2, Slots - 1 );
    BeatT     k{}, r{};
    for ( int i = 0; i < 12; ++i )
    {
        play( kv, nullptr, bpm, keyRoot, static_cast<double>( slot + 1 ) / Slots, k, nullptr );
        fit.m_kickMidDb = db( k[static_cast<size_t>( slot )], *std::max_element( k.begin(), k.end() ) );
        if ( fit.m_kickMidDb <= KickFreeDb || kv[kick::AMP_DECAY] <= ShortestDecay ) break;
        kv[kick::AMP_DECAY] = std::max( ShortestDecay, snap( kv[kick::AMP_DECAY] * 0.875f, 5.0f ) );
        kv[kick::AMP_HOLD] = snap( kv[kick::AMP_HOLD] * 0.8f, 5.0f );
    }
    fit.m_kickHoldMs = kv[kick::AMP_HOLD];
    fit.m_kickDecayMs = kv[kick::AMP_DECAY];
    // The rumble: its level is a plain gain at its end, so one measurement at 0 dB gives it.
    rv[rumble::LEVEL] = 0.0f;
    play( kv, rv, bpm, keyRoot, Beats, k, &r );
    const float swell =
        db( *std::max_element( r.begin() + Slots / 2, r.end() ), *std::max_element( k.begin(), k.end() ) );
    fit.m_rumbleDb = std::clamp( snap( swellDb - swell, 0.5f ), -30.0f, 6.0f );
    fit.m_swellDb = swell + fit.m_rumbleDb;
    return fit;
}

}   // namespace

LowEndFit fitLowEnd( const float *kick, const float *rumble, double bpm, int keyRoot, float swellDb, int free )
{
    // A set composes its tracks again with every change: the last fits are kept, per thread, and found by all they hang on.
    struct Known
    {
        std::vector<double> m_key;
        LowEndFit           m_fit;
    };
    static thread_local std::vector<Known> known;
    static thread_local size_t             next = 0;
    std::vector<double>                    key( kick, kick + static_cast<int>( kick::COUNT ) );
    key.insert( key.end(), rumble, rumble + static_cast<int>( rumble::COUNT ) );
    key.insert( key.end(),
                { bpm, static_cast<double>( keyRoot ), static_cast<double>( swellDb ), static_cast<double>( free ) } );
    for ( const Known &k : known )
        if ( k.m_key == key ) return k.m_fit;
    const LowEndFit  fit = measureFit( kick, rumble, bpm, keyRoot, swellDb, free );
    constexpr size_t Kept = 64;
    if ( known.size() < Kept ) known.emplace_back();
    known[next % known.size()] = Known{ std::move( key ), fit };
    next = ( next + 1 ) % Kept;
    return fit;
}

}   // namespace tot
