/**
 * @file BarberPole.h
 * @brief The barber pole: a comb whose notches climb or fall without end (25.12.2026, for the drone).
 *
 * The signal and a copy of it 2 ms late whose spectrum is moved by a fraction of a hertz: the delay sets the notches 500 Hz
 * apart, the shift lets every one of them wander at the same pace in the same direction, so that one leaves at the top as
 * another comes in at the bottom -- the endless rise and fall of the hypnotic records, on a tone that stands still. The
 * copy is made by a single-sideband shifter (Phosphene's `PsyFx`, its 90-degree network of two all-pass chains), the loop
 * fed back so the notches are narrow. The right side is a little later than the left: the notches pass from side to side.
 * @author Rene Weller
 */
#pragma once
#include <vector>

namespace tot
{

/** @brief The 90-degree phase-difference network: two all-pass chains whose outputs are in quadrature. */
struct HilbertPair
{
    double m_xa[4][2] = {};   ///< chain a's second-order sections: inputs, two samples back
    double m_ya[4][2] = {};   ///< ... outputs
    double m_xb[4][2] = {};   ///< chain b's: inputs
    double m_yb[4][2] = {};   ///< ... outputs
    double m_delayA = 0.0;    ///< chain a's output one sample late (the 90 degrees against chain b)
    /**
     * @brief One sample in; @p i and @p q receive the in-phase and the quadrature output.
     * @param[in]  x  the input sample
     * @param[out] i  the in-phase output
     * @param[out] q  the quadrature output
     */
    void tick( double x, double &i, double &q );
    /** @brief Clears every state: silence in, silence out. */
    void reset() { *this = HilbertPair{}; }
};

/** @brief The endless comb, stereo, in place. */
class BarberPole
{
public:
    /**
     * @brief Allocates the two delays and clears them.
     * @param[in] sampleRate  the sample rate in Hz
     */
    void prepare( double sampleRate );
    /** @brief Silence in the delays and the networks. */
    void reset();
    /**
     * @brief Sets the comb.
     * @param[in] hz   how fast the notches wander, in notch distances a second; negative: downwards
     * @param[in] mix  0 (off) .. 1 (the notches as deep as they get)
     */
    void set( float hz, float mix );
    /**
     * @brief Processes @p n samples in place.
     * @param[in,out] L  the left channel
     * @param[in,out] R  the right channel
     * @param[in]     n  how many samples
     */
    void process( float *L, float *R, int n );

private:
    /** @brief One side: its delay and its network. */
    struct Side
    {
        std::vector<float> m_line;          ///< the delay line, a power of two long
        HilbertPair        m_net;           ///< the 90-degree network
        int                m_late = 96;     ///< the delay in samples
        float              m_back = 0.0f;   ///< the shifted copy's last sample, fed back
    };
    double m_sr = 48000.0;     ///< the sample rate, Hz
    Side   m_s[2];             ///< left, right
    int    m_pos = 0;          ///< the lines' write position
    double m_phase = 0.0;      ///< the carrier's phase, cycles
    float  m_hz = 0.1f;        ///< the shift, Hz
    float  m_mix = 0.0f;       ///< the mix
    bool   m_resting = true;   ///< off: the lines are clear and wait
};

}   // namespace tot
