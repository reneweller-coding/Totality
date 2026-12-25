/**
 * @file BarberPole.cpp
 * @brief The barber pole (BarberPole.h).
 * @author Rene Weller
 */
#include "tot/fx/BarberPole.h"
#include "tot/Dsp.h"
#include <algorithm>
#include <cmath>

namespace tot
{

namespace
{
/** The two all-pass chains of the 90-degree network, four second-order sections each (Phosphene's PsyFx.cpp, where the
 *  self test measures the angle between them from 50 Hz to 20 kHz). */
constexpr double HilbertA[4] = { 0.6923878, 0.9360654322959, 0.9882295226860, 0.9987488452737 };
constexpr double HilbertB[4] = { 0.4021921162426, 0.8561710882420, 0.9722909545651,
                                 0.9952884791278 };   ///< the second chain's coefficients
constexpr float  Feedback = 0.45f;                    ///< the loop's gain: the notches' depth and width
constexpr double TwoPiD = 6.283185307179586;          ///< 2 pi
}   // namespace

void HilbertPair::tick( double x, double &i, double &q )
{
    double a = x, b = x;
    for ( int k = 0; k < 4; ++k )
    {
        const double ya = HilbertA[k] * HilbertA[k] * ( a + m_ya[k][1] ) - m_xa[k][1];
        m_xa[k][1] = m_xa[k][0];
        m_xa[k][0] = a;
        m_ya[k][1] = m_ya[k][0];
        m_ya[k][0] = ya;
        a = ya;
        const double yb = HilbertB[k] * HilbertB[k] * ( b + m_yb[k][1] ) - m_xb[k][1];
        m_xb[k][1] = m_xb[k][0];
        m_xb[k][0] = b;
        m_yb[k][1] = m_yb[k][0];
        m_yb[k][0] = yb;
        b = yb;
    }
    q = m_delayA;
    m_delayA = a;
    i = b;
}

void BarberPole::prepare( double sampleRate )
{
    m_sr = sampleRate;
    int size = 64;
    while ( size < static_cast<int>( 0.004 * sampleRate ) ) size *= 2;
    for ( int c = 0; c < 2; ++c )
    {
        m_s[c].m_line.assign( static_cast<size_t>( size ), 0.0f );
        m_s[c].m_late = static_cast<int>( ( c == 0 ? 0.0020 : 0.0023 ) * sampleRate );
    }
    m_resting = false;
    reset();
}

void BarberPole::reset()
{
    m_phase = 0.0;
    m_pos = 0;
    for ( Side &s : m_s )
    {
        std::fill( s.m_line.begin(), s.m_line.end(), 0.0f );
        s.m_net.reset();
        s.m_back = 0.0f;
    }
    m_resting = true;
}

void BarberPole::set( float hz, float mix )
{
    m_hz = hz;
    m_mix = clampv( mix, 0.0f, 1.0f );
}

void BarberPole::process( float *L, float *R, int n )
{
    if ( m_mix <= 0.0f )
    {
        if ( !m_resting ) reset();
        return;
    }
    m_resting = false;
    const int   mask = static_cast<int>( m_s[0].m_line.size() ) - 1;
    const float norm = 1.0f / ( 1.0f + 0.5f * m_mix );
    float      *ch[2] = { L, R };
    for ( int i = 0; i < n; ++i )
    {
        m_phase += m_hz / m_sr;
        m_phase -= std::floor( m_phase );
        const double c = std::cos( TwoPiD * m_phase ), s = std::sin( TwoPiD * m_phase );
        for ( int k = 0; k < 2; ++k )
        {
            Side       &d = m_s[k];
            const float x = ch[k][i];
            d.m_line[static_cast<size_t>( m_pos )] = x + Feedback * d.m_back;
            const double late = static_cast<double>( d.m_line[static_cast<size_t>( ( m_pos - d.m_late ) & mask )] );
            double       re, im;
            d.m_net.tick( late, re, im );
            d.m_back = static_cast<float>( re * c - im * s );
            ch[k][i] = ( x + m_mix * d.m_back ) * norm;
        }
        m_pos = ( m_pos + 1 ) & mask;
    }
}

}   // namespace tot
