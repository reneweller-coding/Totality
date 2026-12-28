/**
 * @file Chord.h
 * @brief The dub chord (PLAN 5.6): a minor triad or seventh from two detuned saws per tone, then the Basic Channel colour
 *        on its bus -- a band pass that breathes, a few bits, a phaser, the hole at 600 Hz.
 *
 * Dok. 8.4's recipe, in the order the signal takes it:
 * @code
 *   per tone: two PolyBLEP saws +-Detune cents, one left and one right (Width), a low pass at Brightness that the
 *             note's own envelope opens by Env Amount octaves, the amp envelope (A 10 ms / D 300 ms / S 15 %)
 *   bus:      band pass (or high pass) at Band, moved +-Sweep octaves by a sine of Sweep Rate
 *             -> Bits at Crush Mix (Redux 6-8 bit at about 20 %) -> four-stage phaser at Phaser Rate
 *             -> the dip at 600 Hz (-7 dB, wide)
 * @endcode
 * The echo, the springs and the plate follow on the sends (Dub.h). Every modulation's phase comes from the absolute
 * sample the engine passes, and the bus's coefficients change on an absolute raster of 16 samples: a bar alone sounds as
 * the bar in sequence.
 *
 * **Beyond the recipe** (27.12.2026; two saws in a band around 380 Hz made two thousand presets one chord): a pulse whose width
 * breathes, any wavetable and a second oscillator (WaveSource.h), a sub, noise, the circuit filters with an envelope of their
 * own, the bus without its band (Open), and behind it the second body and the motion of PadLayer.h: stabs, organs, string
 * machines and the long pads of the deep records.
 * @author Rene Weller
 */
#pragma once
#include "tot/Dsp.h"
#include "tot/synth/Filters.h"
#include "tot/synth/Oscillator.h"
#include "tot/synth/PadLayer.h"
#include "tot/synth/WaveSource.h"
#include <cstdint>

namespace tot
{

/** @brief The chord voices and their bus. */
class ChordSynth
{
public:
    static constexpr int Voices = 8;   ///< two chords of four tones overlapping

    /**
     * @brief Prepares for a sample rate.
     * @param[in] sampleRate  the sample rate in Hz
     */
    void prepare( double sampleRate );
    /** @brief Silence. */
    void reset();
    /**
     * @brief Reads the effective parameter values (indexed by chord::).
     * @param[in] v  the effective parameter values, indexed by chord::
     */
    void update( const float *v );
    /**
     * @brief Starts a tone.
     * @param[in] pitch     the MIDI note
     * @param[in] velocity  the velocity, 0..1
     * @param[in] late      samples since its ideal start
     */
    void noteOn( int pitch, float velocity, double late );
    /**
     * @brief Releases every voice playing @p pitch.
     * @param[in] pitch  the MIDI note
     */
    void noteOff( int pitch );
    /**
     * @brief Renders @p n samples of the bus into @p L and @p R (replaced).
     * @param[out] L       receives the left channel (replaced)
     * @param[out] R       receives the right channel (replaced)
     * @param[in]  n       how many samples
     * @param[in]  sample  the absolute sample of the first one (the modulations' phase)
     */
    void process( float *L, float *R, int n, int64_t sample );

private:
    /** @brief One tone: two saws, their low passes, its envelopes. */
    struct Voice
    {
        bool         m_active = false;   ///< it sounds
        int          m_pitch = -1;       ///< MIDI note, -1 none
        VaOscillator m_a;                ///< the saw on the left
        VaOscillator m_b;                ///< the saw on the right
        Envelope     m_amp;              ///< the amp envelope
        double       m_fenv = 0.0;       ///< the filter envelope, 1 .. 0
        float        m_vel = 1.0f;       ///< the note's velocity
        Svf          m_lpA;              ///< saw a's low pass
        Svf          m_lpB;              ///< saw b's low pass
        WaveSource   m_wave[2];          ///< the wavetables per side
        FilterLane   m_lane[2];          ///< a circuit filter's nodes per side
        Envelope     m_filt;             ///< the filter's own envelope (Filter Link off)
        double       m_subPhase = 0.0;   ///< the sub's phase, cycles
        double       m_subStep = 0.0;    ///< its step
        double       m_hz = 110.0;       ///< its frequency
        float        m_g = 0.1f;         ///< the circuit filter's coefficient
        uint32_t     m_age = 0;          ///< when it started, in notes (the oldest is taken)
        uint32_t     m_n = 0;            ///< samples since it started
        Rng          m_rng;              ///< its noise
    };
    /**
     * @brief Sets the bus's band pass and the dip for the absolute sample @p sample (the sweep's phase).
     * @param[in] sample  the absolute sample
     */
    void setBus( int64_t sample );
    double   m_sr = 48000.0;   ///< the sample rate, Hz
    Voice    m_v[Voices];      ///< the voices
    uint32_t m_clock = 0;      ///< counts the notes started (a voice's age)
    // Settings.
    float  m_detune = 10.0f;      ///< the saws' distance, cents
    float  m_width = 0.6f;        ///< how far the two saws stand apart, 0..1
    float  m_attack = 0.01f;      ///< the amp envelope's attack, seconds
    float  m_decay = 0.3f;        ///< its decay, seconds
    float  m_sustain = 0.15f;     ///< its sustain, 0..1
    float  m_release = 0.4f;      ///< its release, seconds
    float  m_bright = 2500.0f;    ///< the voices' low pass, Hz (Brightness)
    float  m_envAmt = 1.5f;       ///< how far the note's envelope opens it, octaves
    float  m_bandHz = 380.0f;     ///< the bus's band pass, Hz (Band)
    float  m_bandK = 1.4f;        ///< its damping, 1 / Q
    float  m_sweep = 0.5f;        ///< the band's sweep, octaves either way
    float  m_bits = 8.0f;         ///< the crusher's bits
    float  m_crushMix = 0.2f;     ///< the crusher's share
    float  m_phaser = 0.5f;       ///< the phaser's share
    float  m_dipGain = 0.45f;     ///< the dip at 600 Hz, linear
    double m_sweepRate = 0.2;     ///< the band's sweep rate, Hz
    double m_phaserRate = 0.5;    ///< the phaser's rate, Hz
    double m_fenvDecay = 0.999;   ///< the filter envelope's decay per sample
    int    m_octave = 0;          ///< octaves the notes are moved by
    int          m_band = 0;            ///< the bus: 0 a band pass, 1 a high pass, 2 open
    float        m_wave = 0.0f;         ///< 0 saw .. 1 pulse
    float        m_pw = 0.5f;           ///< the pulse's width
    float        m_pwm = 0.0f;          ///< how far it breathes
    double       m_pwmRate = 0.4;       ///< how fast, Hz
    float        m_sub = 0.0f;          ///< the sub's level
    float        m_noise = 0.0f;        ///< the noise's level
    int          m_filter = 0;          ///< 0 the two-pole low pass, else a circuit model + 1
    float        m_filterMode = 0.0f;   ///< its mode
    float        m_res = 0.0f;          ///< its resonance
    bool         m_filtLink = true;     ///< the filter follows the amp's decay
    float        m_filtA = 0.2f;        ///< its own envelope: the attack, seconds
    float        m_filtD = 0.8f;        ///< its decay, seconds
    float        m_filtS = 0.3f;        ///< its sustain, 0..1
    WaveSettings m_waves;                                          ///< the wavetables
    PadLayer     m_body;                                           ///< the second body and the motion
    Svf    m_bandL;               ///< the bus's band pass, left
    Svf    m_bandR;               ///< the bus's band pass, right
    Svf    m_dipL;                ///< the dip at 600 Hz, left
    Svf    m_dipR;                ///< the dip at 600 Hz, right
    float  m_apL[4] = {};         ///< the phaser's all-passes, left
    float  m_apR[4] = {};         ///< the phaser's all-passes, right
    float  m_apCoef = 0.0f;       ///< the phaser's all-pass coefficient
};

}   // namespace tot
