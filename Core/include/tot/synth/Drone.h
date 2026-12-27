/**
 * @file Drone.h
 * @brief The drone (PLAN 5.7) and the texture (Dok. 8.4): what lies under the loop in the hypnotic records.
 *
 * **Drone.** Two saws Detune cents apart, one to each side, on the tonic or the fifth above 150 Hz (the band under it is
 * the kick's and the rumble's, PLAN 5.2), through a resonant low pass whose cutoff a sine moves by +-Sweep octaves over
 * Sweep Bars -- the filter ride over 32 to 64 bars of Dok. 8.5 -- with minutes-long envelopes. The sine's phase is the
 * absolute beat, set by the engine on its absolute raster (at()), so a bar alone sounds as the bar in sequence and the
 * span splits of a host's blocks change no bit (a beat carried across a span by beat + i * rate would round differently).
 * Since 25.12.2026 the saws are one of five tones (DroneWaveE): pulses whose width breathes, eight drawbars with a
 * formant that Colour moves up, a pair of FM sines, noise ringing on the note; Octave Mix adds the octave above, and
 * the barber pole (BarberPole.h) lets a comb climb or fall over it without end. Since 27.12.2026 a drone takes any wavetable and
 * a second oscillator (WaveSource.h), one of the circuit filters, and the second body and the motion of PadLayer.h.
 *
 * **Texture.** Three sounds of the room the record was made in, at -20 to -30 dB (Dok. 8.4):
 *  - vinyl crackle: clicks at random times (a Poisson process of some ten a second at Crackle 1), each a short decaying
 *    burst of noise through a band pass at 2.5 kHz, their sizes heavy-tailed (a few loud pops among many ticks), and a
 *    faint surface hiss under them;
 *  - mains hum near Hum Freq with its second, third and fifth harmonic (a transformer's), a whisper of its level
 *    wandering. Since 03.12.2026 (the harmony check) on a note of the key: the octave of its root -- or of its fifth
 *    where no octave of the root lies in 41 .. 62 Hz, the kick's rule (Kick::tuneToKey) -- nearest to Hum Freq. At
 *    the mains' 49 to 51 Hz the hum and its harmonics stood on G whatever the key, at 50 Hz a third of a semitone
 *    sharp (G1 +35 cents, D3 +37, B3 +21), in the register of the kick and the bass;
 *  - eroded noise: noise band-passed at 900 Hz whose level a slow random walk moves, the "Rausch-Erosion".
 * and since 25.12.2026 four more, each at 0 unless a preset or a hand asks for it:
 *  - wind: two bands of noise whose pitch and level the same slow gusts move;
 *  - rain: drops, some hundreds a second, each a tick through one of four resonances, over a thin hiss;
 *  - the locked groove: a record caught in its last turn -- the same clicks at the same places of every bar;
 *  - whispers: noise through two formants that change with every syllable, in phrases with pauses between them.
 * Left and right from their own random streams, blended towards mono by Width. It fades in and out with its notes (the
 * score marks where it plays) over two seconds.
 * @author Rene Weller
 */
#pragma once
#include "tot/Dsp.h"
#include "tot/Params.h"
#include "tot/fx/BarberPole.h"
#include "tot/synth/Filters.h"
#include "tot/synth/Oscillator.h"
#include "tot/synth/PadLayer.h"
#include "tot/synth/WaveSource.h"
#include <cstdint>
#include <vector>

namespace tot
{

/** @brief The drone voice. */
class Drone
{
public:
    /**
     * @brief Sets the sample rate and falls silent.
     * @param[in] sampleRate  the sample rate in Hz
     */
    void prepare( double sampleRate );
    /** @brief Silence: the envelope closed, the filters cleared. */
    void reset();
    /**
     * @brief Reads the effective parameter values (indexed by drone::) and the tempo (the sweep's period is in bars).
     * @param[in] v  the effective parameter values, indexed by drone::
     */
    void update( const float *v );
    /**
     * @brief Starts @p pitch (MIDI, moved by Octave) at @p velocity 0..1, or glides there while a note sounds.
     * @param[in] pitch     the MIDI note
     * @param[in] velocity  the velocity, 0..1
     */
    void noteOn( int pitch, float velocity );
    /** @brief Lets the note go: the release begins. */
    void noteOff();
    /**
     * @brief Sets the sweep for the absolute beat @p beat (the engine's raster cell).
     * @param[in] beat  the absolute beat
     */
    void at( double beat );
    /**
     * @brief Renders @p n samples into @p L and @p R (replaced).
     * @param[out] L  receives the left channel (replaced)
     * @param[out] R  receives the right channel (replaced)
     * @param[in]  n  how many samples
     */
    void process( float *L, float *R, int n );
    /**
     * @brief Whether it sounds (the envelope is open).
     * @return true while the envelope is open
     */
    bool active() const { return m_amp.isActive(); }

private:
    /** @brief Sets the oscillators and resonances for the note, the detuning and the wave. */
    void tune();
    /**
     * @brief The next sample of one side before the filter.
     * @param[in] c  0 the left side, 1 the right
     * @return the sample
     */
    float tone( int c );
    static constexpr int Bars = 8;    ///< the organ's drawbars
    static constexpr int Rings = 3;   ///< the breath's resonances: the note, its octave, the twelfth's place above
    double       m_sr = 48000.0;         ///< the sample rate, Hz
    VaOscillator         m_osc[2];               ///< the saw or pulse on the left and, Detune cents above, on the right
    VaOscillator         m_up[2];                ///< the same an octave up (Octave Mix)
    double               m_phase[2] = {};        ///< the organ's and the FM's phase per side, cycles of the note
    double               m_step[2] = {};         ///< its step per sample
    float                m_bar[Bars] = {};       ///< the drawbars' levels
    float                m_index = 0.0f;         ///< the FM's index, radians
    float                m_indexMotion = 0.0f;   ///< the index's slow movement, 0..1 (at())
    Svf                  m_ring[2][Rings];       ///< the breath's resonances per side
    float                m_ringGain = 0.0f;      ///< their gain: a narrower band lets less noise through
    Rng                  m_rng[2];               ///< the breath's noise per side
    BarberPole           m_barber;               ///< the endless comb
    DroneWaveE           m_wave = DroneWaveE::SAWS;   ///< drone.wave
    float                m_colour = 0.5f;             ///< drone.colour
    float                m_octaveMix = 0.0f;          ///< drone.octave_mix
    float                m_breathe[2] = {};           ///< the pulse widths' slow movement per side (at())
    Envelope     m_amp;                  ///< the envelope, minutes long
    Svf          m_lpL;                  ///< the low pass, left
    Svf          m_lpR;                  ///< the low pass, right
    double       m_hz = 220.0;           ///< the note's frequency, Hz
    float        m_vel = 1.0f;           ///< the note's velocity
    float        m_level = 0.1f;         ///< drone.level, linear
    float        m_detune = 8.0f;        ///< the saws' distance, cents
    float        m_cutoff = 700.0f;      ///< the low pass's cutoff at the sweep's centre, Hz
    float        m_res = 0.25f;          ///< the low pass's resonance
    float        m_sweep = 1.5f;         ///< the sweep's depth, octaves either way
    float        m_attack = 4.0f;        ///< the envelope's attack, seconds
    float        m_release = 6.0f;       ///< the envelope's release, seconds
    double       m_sweepBeats = 128.0;   ///< the sweep's period, beats
    int          m_octave = 0;           ///< octaves the note is moved by
    WaveSettings         m_waves;                ///< the wavetables, the second oscillator
    WaveSource           m_source[2];            ///< ... as they run, per side
    float                m_sub = 0.0f;           ///< drone.sub: the oscillator an octave under the note
    double               m_subPhase = 0.0;       ///< its phase, cycles
    int                  m_filter = 0;           ///< 0 the two-pole low pass, else a circuit model + 1
    float                m_filterMode = 0.0f;    ///< its mode
    float                m_g = 0.1f;             ///< its coefficient (at())
    FilterLane           m_lane[2];              ///< its nodes per side
    PadLayer             m_body;                 ///< the second body and the motion
    int                  m_note = 0;             ///< the note's number, for the body
    int                  m_tick = 0;             ///< samples to the wavetables' next control step
};

/** @brief The texture. */
class Texture
{
public:
    /**
     * @brief Sets the sample rate and falls silent.
     * @param[in] sampleRate  the sample rate in Hz
     */
    void prepare( double sampleRate );
    /** @brief Silence: the streams and filters started again, the gate closed. */
    void reset();
    /**
     * @brief Reads the effective parameter values (indexed by texture::) and the key the hum is tuned to.
     * @param[in] v        the effective parameter values, indexed by texture::
     * @param[in] keyRoot  pitch class of the key (0 = C): the hum sits on its root or fifth nearest to Hum Freq
     * @author Rene Weller
     */
    void update( const float *v, int keyRoot );
    /**
     * @brief Fades in (@p on) or out over two seconds.
     * @param[in] on  true to fade in, false to fade out
     */
    void gate( bool on ) { m_on = on; }
    /**
     * @brief Where in the beat the next samples lie (the locked groove's turn), at every absolute raster cell.
     * @param[in] beat  the absolute beat of the next sample
     * @param[in] bpm   the tempo there
     */
    void at( double beat, double bpm );
    /**
     * @brief Renders @p n samples into @p L and @p R (replaced).
     * @param[out] L  receives the left channel (replaced)
     * @param[out] R  receives the right channel (replaced)
     * @param[in]  n  how many samples
     */
    void process( float *L, float *R, int n );

private:
    /** @brief One side's noise: its random stream, its crackle, its filters. */
    struct Side
    {
        Rng   m_rng;                  ///< the side's random stream
        float m_burst = 0.0f;         ///< the crackle's burst as it decays
        float m_burstDecay = 0.99f;   ///< the burst's decay per sample (1.5 ms)
        Svf   m_crackleBand;          ///< the band pass at 2.5 kHz the bursts go through
        Svf   m_erosionBand;          ///< the band pass at 900 Hz of the eroded noise
        Svf   m_hissLp;               ///< the surface hiss's low pass at 6 kHz
        float m_walk = 0.0f;          ///< the random walk of the erosion's level
        // 25.12.2026, from streams of their own: what was there before sounds as it did.
        Rng                m_more;              ///< the random stream of wind, rain and whispers
        Svf                m_gust[2];           ///< the wind's two bands
        Svf                m_drop[4];           ///< the drops' four resonances
        Svf                m_hush;              ///< the rain's hiss, high-passed
        Svf                m_formant[2];        ///< the whispers' two formants
        float              m_dropHit[4] = {};   ///< an impulse waiting for each resonance
        float              m_turn = 0.0f;       ///< the locked groove's burst as it decays
        std::vector<float> m_groove;            ///< the locked groove: a click's size at each of its ticks (0: none)
    };
    /** @brief One step of the slow things every ControlStep samples: the gusts, the whispers' syllables. */
    void control();
    static constexpr int ControlStep = 64;    ///< samples between two steps of the slow things
    static constexpr int GrooveTicks = 960;   ///< the locked groove's places in a bar
    double m_sr = 48000.0;      ///< the sample rate, Hz
    Side   m_s[2];              ///< left, right
    double m_humPhase = 0.0;    ///< the hum's phase, cycles
    float  m_gain = 0.0f;       ///< the fade, 0..1
    float  m_gainStep = 0.0f;   ///< the fade's step per sample (two seconds)
    bool   m_on = false;        ///< the gate: fading in (true) or out
    float  m_level = 0.05f;     ///< texture.level, linear
    float  m_crackle = 0.5f;    ///< the crackle's amount
    float  m_hum = 0.2f;        ///< the hum's amount
    float  m_erosion = 0.4f;    ///< the eroded noise's amount
    float  m_width = 0.8f;      ///< the width: 0 mono, 1 the sides apart
    double m_humHz = 50.0;      ///< the hum's frequency (Hum Freq tuned to the key), Hz
    float                m_wind = 0.0f;       ///< the wind's amount
    float                m_rain = 0.0f;       ///< the rain's amount
    float                m_locked = 0.0f;     ///< the locked groove's amount
    float                m_whisper = 0.0f;    ///< the whispers' amount
    Rng                  m_slow;              ///< the slow things' random stream, one for both sides
    int                  m_count = 0;         ///< samples to the next control step
    double               m_beat = 0.0;        ///< the beat of the raster cell
    double               m_beatStep = 0.0;    ///< beats a sample
    int                  m_since = 0;         ///< samples since the cell began
    int                  m_tick = -1;         ///< the locked groove's last tick
    float                m_gustSlow = 0.0f;   ///< the gusts' slow process (some 9 s)
    float                m_gustFast = 0.0f;   ///< ... and the faster one (1.5 s)
    float                m_gustGain = 0.0f;   ///< the wind's level from both
    float                m_syllable = 0.0f;   ///< the whispers' envelope
    float                m_sylTarget = 0.0f;   ///< where it goes
    int                  m_sylLeft = 0;        ///< control steps left of the syllable or the pause
    int                  m_phrase = 0;         ///< syllables left of the phrase
};

}   // namespace tot
