/**
 * @file PresetWaves.h
 * @brief Free draws (PresetDraw.h) for the synths with the further oscillators of WaveSource.h: the Juno's pads and the mono
 *        synth's basses, sequences, leads and acid lines (27.12.2026).
 *
 * A group says what a sound is for -- its register, its length, how open it is --, the draw what it is made of. Everything here
 * stands on the note: the only detuning is a drift of a few cents that is the same on both sides of it.
 * @note Shared by the generators; its home is in Skybreak: change it there, then run Tools/family/sync_shared.py.
 * @note Shared by the generators; its home is in Skybreak: change it there, then run Tools/family/sync_shared.py.
 * @author Rene Weller
 */
#pragma once
#include "tot/PresetDraw.h"
#include "tot/synth/Filters.h"
#include "tot/synth/Wavetable.h"
#include <cstring>
#include <string>

namespace tot
{

/**
 * @brief A wavetable's place in the list.
 * @param[in] name  its name
 * @return its number, 0 for none of them
 */
inline float tableOf( const char *name )
{
    for ( int i = 0; i < WavetableCount; ++i )
        if ( std::strcmp( WavetableNames[i], name ) == 0 ) return static_cast<float>( i );
    return 0.0f;
}

/**
 * @brief A table for an oscillator.
 * @param[in,out] d      the preset
 * @param[in]     basic  how often one between sine, triangle, saw and square
 * @param[in]     pulse  how often a pulse with a moving width
 * @return its knob's value: the table + 1
 */
inline float anyWave( PresetDraw &d, float basic, float pulse )
{
    const float u = d.rng().uniform();
    if ( u < basic ) return 1.0f + tableOf( "Classic" );
    return 1.0f + ( u < basic + pulse ? tableOf( "PWM" ) : static_cast<float>( d.below( WavetableCount ) ) );
}

/**
 * @brief The further oscillators (waves::).
 * @param[in,out] d       the preset
 * @param[in]     table   how often a table stands in the synth's own oscillator's place
 * @param[in]     second  how often there is a second oscillator
 * @param[in]     far     how often it stands an octave or more away
 */
inline void drawWaves( PresetDraw &d, float table, float second, float far )
{
    if ( d.chance( table ) )
    {
        d.set( "table", anyWave( d, 0.42f, 0.23f ) );
        d.set( "table_pos", d.rng().uniform() );
    }
    if ( d.chance( second ) )
    {
        const float apart = d.rng().uniform();
        d.set( "wave2", anyWave( d, 0.5f, 0.2f ) );
        d.set( "position2", d.rng().uniform() );
        d.set( "osc2_pitch",
               apart >= far
                   ? 1.0f
                   : ( apart < 0.5f * far ? 2.0f
                                          : ( apart < 0.7f * far ? 0.0f : ( apart < 0.85f * far ? 3.0f : 4.0f ) ) ) );
        d.set( "osc_mix", d.between( 0.15f, 0.75f ) );
        if ( d.chance( 0.25f ) ) d.set( "osc_fm", d.ratio( 0.08f, 0.8f ) );
    }
    d.set( "sub_wave", static_cast<float>( d.below( 4 ) ) );
    d.set( "scan", d.chance( 0.35f ) ? d.between( 0.0f, 0.05f ) : d.between( 0.1f, 1.0f ) );
    d.set( "scan_hz", d.ratio( 0.03f, 0.8f ) );
    const float pwm = 1.0f + tableOf( "PWM" );
    if ( d.get( "table" ) == pwm || d.get( "wave2" ) == pwm )
    {
        d.set( "scan", d.between( 0.3f, 1.0f ) );
        d.set( "scan_hz", d.ratio( 0.08f, 1.2f ) );
    }
}

/**
 * @brief A held sound of the Juno.
 * @param[in,out] d      the preset
 * @param[in]     group  the group's name
 */
inline void widenJuno( PresetDraw &d, const std::string &group )
{
    auto       is = [&]( const char *word ) { return group.find( word ) != std::string::npos; };
    const bool struck = is( "Pluck" ) || is( "Short" ) || is( "Struck" ) || is( "Stab" );
    d.set( "engine", 1.0f );   // Skybreak's pad: the Juno, not the two saws
    const float own = d.rng().uniform();
    d.set( "saw", own < 0.65f ? d.between( 0.6f, 1.0f ) : 0.0f );
    d.set( "pulse", own > 0.4f ? d.between( 0.5f, 1.0f ) : 0.0f );
    d.set( "pulse_width", d.between( 0.12f, 0.5f ) );
    d.set( "pwm", d.chance( 0.6f ) ? d.between( 0.3f, 1.0f ) : 0.0f );
    d.set( "lfo_rate", d.ratio( 0.07f, is( "Tremolo" ) || is( "Vibrato" ) || is( "Leslie" ) ? 7.0f : 1.2f ) );
    d.set( "lfo_filter", d.chance( 0.35f ) ? d.ratio( 0.1f, 1.4f ) : 0.0f );
    d.set( "sub", d.chance( 0.45f ) ? d.between( 0.2f, 0.9f ) : 0.0f );
    d.set( "noise", d.chance( 0.18f ) || is( "Nois" ) || is( "Breath" ) ? d.ratio( 0.03f, 0.4f ) : 0.0f );
    d.set( "hpf", static_cast<float>( d.chance( 0.85f ) ? d.below( 2 ) : 2 ) );
    d.set( "chorus", static_cast<float>( d.chance( 0.92f ) ? d.below( 3 ) : 3 ) );
    drawWaves( d, 0.5f, 0.55f, 0.6f );
    d.set( "filter", d.chance( 0.45f ) ? static_cast<float>( 1 + d.below( FilterModels - 1 ) ) : 0.0f );
    d.set( "filter_mode", d.chance( 0.5f ) ? 0.0f : d.rng().uniform() );
    d.set( "resonance", d.chance( 0.6f ) ? d.between( 0.0f, 0.3f ) : d.between( 0.3f, 0.75f ) );
    if ( struck )
    {
        d.scale( "cutoff", 0.45f, 2.0f );
        d.scale( "decay", 0.5f, 2.2f );
        d.scale( "release", 0.5f, 2.0f );
        d.scale( "env_amount", 0.6f, 1.8f );
        return;
    }
    d.set( "cutoff",
           is( "Dark" ) || is( "Deep" ) || is( "Sub" )
               ? d.ratio( 200.0f, 1200.0f )
               : ( is( "Bright" ) || is( "Glass" ) ? d.ratio( 1200.0f, 8000.0f ) : d.ratio( 220.0f, 6000.0f ) ) );
    d.set( "env_amount", d.chance( 0.3f ) ? d.between( -0.5f, 0.4f ) : d.between( 0.4f, 3.5f ) );
    d.set( "attack", d.ratio( 0.03f, 3.0f ) );
    d.set( "decay", d.ratio( 0.6f, 8.0f ) );
    d.set( "sustain", d.chance( 0.4f ) ? d.between( 0.3f, 0.75f ) : d.between( 0.75f, 1.0f ) );
    d.set( "release", d.ratio( 0.6f, 6.0f ) );
    if ( d.chance( 0.5f ) )
    {
        d.set( "filt_link", 0.0f );
        d.set( "filt_attack", d.ratio( 0.02f, 6.0f ) );
        d.set( "filt_decay", d.ratio( 0.3f, 8.0f ) );
        d.set( "filt_sustain", d.rng().uniform() );
    }
    widenBody( d, group, false );
}

/** @brief What a mono synth plays. */
enum class MonoKindE : int
{
    BASS = 0,   ///< a foundation
    SEQ,        ///< short notes in a row
    LEAD,       ///< a melody
    ACID        ///< the 303's lines
};

/**
 * @brief A sound of the mono synth.
 * @param[in,out] d     the preset
 * @param[in]     kind  what it plays
 */
inline void widenMono( PresetDraw &d, MonoKindE kind )
{
    const bool bass = kind == MonoKindE::BASS, acid = kind == MonoKindE::ACID, lead = kind == MonoKindE::LEAD;
    d.set( "wave", d.chance( 0.4f ) ? 0.0f : ( d.chance( 0.6f ) ? 1.0f : d.rng().uniform() ) );
    d.set( "pulse_width", d.between( 0.1f, 0.5f ) );
    drawWaves( d, acid ? 0.22f : 0.5f, acid ? 0.25f : 0.5f, bass ? 0.3f : 0.55f );
    if ( bass && d.get( "osc2_pitch" ) > 2.5f ) d.set( "osc2_pitch", 2.0f );
    if ( !bass && d.chance( 0.5f ) ) d.set( "sub_osc", 0.0f );
    if ( d.chance( bass ? 0.55f : 0.3f ) ) d.set( "sub_osc", d.between( 0.2f, 0.9f ) );
    d.set( "sub_mode", static_cast<float>( bass ? 0 : d.below( 3 ) ) );
    if ( !bass ) d.set( "noise", d.chance( 0.14f ) ? d.ratio( 0.02f, 0.25f ) : 0.0f );
    if ( d.chance( acid ? 0.3f : 0.5f ) ) d.set( "filter", static_cast<float>( d.below( FilterModels - 1 ) ) );
    d.set( "filter_mode", bass || d.chance( 0.6f ) ? 0.0f : d.rng().uniform() );
    d.scale( "cutoff", 0.45f, 2.0f );
    d.set( "resonance", d.get( "resonance" ) + d.between( acid ? -0.15f : -0.25f, 0.25f ) );
    d.scale( "env_amount", 0.5f, 1.7f );
    d.scale( "decay", 0.4f, 2.5f );
    d.scale( "amp_decay", 0.6f, 1.7f );
    d.set( "drive", d.get( "drive" ) + d.between( -0.2f, 0.35f ) );
    d.set( "lfo_rate", d.ratio( 0.1f, lead ? 6.0f : 1.5f ) );
    d.set( "lfo_pwm", d.chance( 0.45f ) ? d.between( 0.2f, 1.0f ) : 0.0f );
    d.set( "lfo_filter", d.chance( 0.3f ) ? d.ratio( 0.1f, 1.2f ) : 0.0f );
    if ( lead && d.chance( 0.6f ) )
    {
        d.set( "lfo_rate", d.between( 4.2f, 6.2f ) );
        d.set( "lfo_pitch", d.between( 3.0f, 14.0f ) );   // a vibrato round the note
        d.set( "lfo_filter", 0.0f );
    }
    if ( lead ) d.scale( "amp_attack", 0.4f, 2.5f );
}

}   // namespace tot
