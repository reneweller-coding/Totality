/**
 * @file Harmony.cpp
 * @brief The chord's kinds, the cycles and their voicing (Harmony.h).
 * @author Rene Weller
 */
#include "tot/pattern/Harmony.h"
#include "tot/Dsp.h"
#include <algorithm>
#include <cstdlib>
#include <vector>

namespace tot
{

namespace
{

constexpr int LowestInner = 52;   ///< E3: under it a chord has its root and its fifth, nothing closer
constexpr int MaxTones = 5;       ///< the chord's voices

/** @brief A pitch class above the root, whatever octave @p semis is in.
 *  @param[in] semis  semitones from the root
 *  @return 0 to 11 */
int pcOf( int semis )
{
    return ( ( semis % 12 ) + 12 ) % 12;
}

/** @brief Whether two pitch classes lie a semitone apart.
 *  @param[in] a  the one
 *  @param[in] b  the other
 *  @return true where they do */
bool rubs( int a, int b )
{
    const int d = pcOf( a - b );
    return d == 1 || d == 11;
}

/** @brief An index drawn by weight.
 *  @param[in] w  the weights
 *  @param[in] u  the draw, 0 to 1
 *  @return the index, -1 where every weight is nothing */
int pickOf( const std::vector<float> &w, float u )
{
    float sum = 0.0f;
    for ( float x : w ) sum += x;
    if ( sum <= 0.0f ) return -1;
    u *= sum;
    int last = -1;
    for ( size_t i = 0; i < w.size(); ++i )
    {
        if ( w[i] <= 0.0f ) continue;
        last = static_cast<int>( i );
        if ( u < w[i] ) break;
        u -= w[i];
    }
    return last;
}

/** @brief The styles' weights mixed as the track mixes its styles.
 *  @param[in] mix  the track's share of each style
 *  @param[in] w    the styles' weights
 *  @return the mixed weight */
float mixed( const float *mix, const float *w )
{
    float v = 0.0f;
    for ( int s = 0; s < 4; ++s ) v += mix[s] * w[s];
    return v;
}

/** @brief Lifts a tone @p iv over @p root by an octave where it would stand too low: a third over a root under E3, a seventh
 *         whose fifth lies under E3, any other tone under E3 itself.
 *  @param[in] root  the chord's root, a MIDI note
 *  @param[in] iv    the tone, semitones above it
 *  @return the tone, an octave higher where it has to be */
int placed( int root, int iv )
{
    if ( iv == 0 || iv == 7 || iv >= 12 ) return iv;
    const int under = iv == 3 || iv == 4 ? root : iv == 10 ? root + 7 : root + iv;
    return under < LowestInner ? iv + 12 : iv;
}

/** @brief A kind of chord: its tones and the styles' weights. */
struct Kind
{
    const char *m_name;              ///< for the reader
    int         m_n;                 ///< how many tones
    int         m_tones[MaxTones];   ///< semitones above the root, before the voicing
    float       m_w[4];              ///< Hypnotic, Ostgut, Dub, Raw
};

// (No ninth over a minor third: the two lie a major seventh apart, and a chord held for a whole track rubs with it for the
// whole track. The ninth comes with the open chord.)
/** @brief The kinds of chord a track may hold. */
const Kind Kinds[] = {
    { "minor", 3, { 0, 3, 7 }, { 0.28f, 0.28f, 0.26f, 0.33f } },
    { "minor seventh", 4, { 0, 3, 7, 10 }, { 0.22f, 0.30f, 0.38f, 0.14f } },
    { "seventh and ninth without a third", 4, { 0, 7, 10, 14 }, { 0.07f, 0.14f, 0.20f, 0.00f } },
    { "stacked fifths", 3, { 0, 7, 14 }, { 0.15f, 0.08f, 0.03f, 0.25f } },
    { "suspended fourth", 3, { 0, 5, 7 }, { 0.10f, 0.05f, 0.04f, 0.08f } },
    { "cluster with the eleventh", 4, { 0, 3, 5, 7 }, { 0.14f, 0.10f, 0.05f, 0.16f } },
    { "fourth in the bass", 4, { -7, 0, 3, 7 }, { 0.04f, 0.05f, 0.04f, 0.04f } },
};

/** @brief A cycle of chords. */
struct Cycle
{
    const char *m_text;             ///< its chords in words
    bool        m_planing;          ///< the shape moves as a block and everything tonal with it
    int         m_n;                ///< chords in the cycle
    int         m_root[MoveSlots];  ///< their roots, semitones from the first
    bool        m_major[MoveSlots]; ///< the pedal's chords: major or minor
    float       m_w[4];             ///< Hypnotic, Ostgut, Dub, Raw
};

/** @brief The cycles a track's chord may go through. */
const Cycle Cycles[] = {
    { "i - VII", true, 2, { 0, -2 }, {}, { 0.15f, 0.20f, 0.25f, 0.15f } },
    { "i - VII - VI - VII", true, 4, { 0, -2, -4, -2 }, {}, { 0.05f, 0.20f, 0.14f, 0.05f } },
    { "i - i - i - VII", true, 4, { 0, 0, 0, -2 }, {}, { 0.12f, 0.10f, 0.10f, 0.12f } },
    { "i - iv", true, 2, { 0, 5 }, {}, { 0.10f, 0.15f, 0.15f, 0.15f } },
    { "i - v", true, 2, { 0, -5 }, {}, { 0.10f, 0.15f, 0.15f, 0.10f } },
    { "i - III", true, 2, { 0, 3 }, {}, { 0.04f, 0.05f, 0.05f, 0.05f } },
    { "i - bII", true, 2, { 0, 1 }, {}, { 0.15f, 0.10f, 0.00f, 0.25f } },
    { "i - VI", false, 2, { 0, 8 }, { false, true }, { 0.22f, 0.16f, 0.20f, 0.06f } },
    { "i - iv", false, 2, { 0, 5 }, { false, false }, { 0.16f, 0.15f, 0.15f, 0.06f } },
    { "i - VII", false, 2, { 0, 10 }, { false, true }, { 0.10f, 0.10f, 0.10f, 0.05f } },
    { "i - VI - iv - iv", false, 4, { 0, 8, 5, 5 }, { false, true, false, false }, { 0.06f, 0.10f, 0.10f, 0.00f } },
    { "i - IV", false, 2, { 0, 5 }, { false, true }, { 0.10f, 0.10f, 0.06f, 0.00f } },
};

/** @brief How often a track with a chord moves it at all. */
const float MoveChance[4] = { 0.22f, 0.38f, 0.55f, 0.20f };
/** @brief How often a chord figure of one chord plays parallel stabs instead. */
const float StabChance[4] = { 0.10f, 0.24f, 0.05f, 0.28f };

/**
 * @brief Leads the chord @p from to the pitch classes @p target: each voice goes to the nearest one, all are there, the
 *        spacing keeps the rules (under E3 no third, under D3 only fifths and octaves).
 * @param[in] root    the first chord's root, a MIDI note
 * @param[in] from    the tones it leads from, semitones above it
 * @param[in] target  the pitch classes it leads to, semitones above the root
 * @return the tones, empty where no such voicing lies within a fourth of every voice
 */
std::vector<int> led( int root, const std::vector<int> &from, const std::vector<int> &target )
{
    std::vector<std::vector<int>> may( from.size() );
    for ( size_t v = 0; v < from.size(); ++v )
        for ( int iv = from[v] - 5; iv <= from[v] + 5; ++iv )
            for ( int pc : target )
                if ( pcOf( iv ) == pc ) may[v].push_back( iv );
    std::vector<int>    best, now( from.size() );
    int                 least = 1 << 30;
    std::vector<size_t> at( from.size(), 0 );
    for ( const auto &m : may )
        if ( m.empty() ) return {};
    for ( ;; )
    {
        int move = 0;
        for ( size_t v = 0; v < from.size(); ++v )
        {
            now[v] = may[v][at[v]];
            move += std::abs( now[v] - from[v] );
        }
        if ( move < least )
        {
            bool ok = true;
            for ( int pc : target )
                ok = ok && std::any_of( now.begin(), now.end(), [&]( int iv ) { return pcOf( iv ) == pc; } );
            for ( size_t a = 0; ok && a < now.size(); ++a )
                for ( size_t b = 0; ok && b < now.size(); ++b )
                {
                    const int iv = now[b] - now[a];
                    if ( a != b && iv == 0 ) ok = false;
                    if ( ( iv == 3 || iv == 4 ) && root + now[a] < LowestInner ) ok = false;
                    if ( iv > 0 && root + now[b] <= 50 && iv != 7 && iv != 12 ) ok = false;
                }
            if ( ok )
            {
                least = move;
                best = now;
            }
        }
        size_t v = 0;
        while ( v < at.size() && ++at[v] == may[v].size() ) at[v++] = 0;
        if ( v == at.size() ) break;
    }
    std::sort( best.begin(), best.end() );
    return best;
}

/** @brief The pitch classes of the motif of a figure that is a line of its own (the 303, the ping, the bass).
 *  @param[in] plan  the track's plan
 *  @return the pitch classes, semitones above the chord's root */
std::vector<int> figureTones( const RackPlan &plan )
{
    std::vector<int> t = { 0 };
    if ( plan.m_figure == LayerIdE::PING )
        for ( int k = 0; k < std::max( 1, plan.m_period[static_cast<int>( LayerIdE::PING )] ); ++k )
            t.push_back( pcOf( plan.m_pingNote[k] - plan.m_pingRoot ) );
    else if ( plan.m_figure == LayerIdE::ACID || plan.m_figure == LayerIdE::BASS )
        for ( int pos = 0; pos < 32; ++pos )
            if ( ( plan.m_figOn >> pos ) & 1u )
            {
                const int pc = pcOf( plan.m_figPitch[pos] );
                if ( plan.m_figure == LayerIdE::BASS ||
                     ( inScale( plan.m_scale, pc ) && ( plan.m_acidMask & ( 1u << pc ) ) ) )
                    t.push_back( pc );
            }
    return t;
}

/** @brief Whether a voice may lie under every chord of a cycle.
 *  @param[in] pc      its pitch class
 *  @param[in] chords  the chords
 *  @return true where it rubs with none */
bool staysClear( int pc, const std::vector<std::vector<int>> &chords )
{
    for ( const std::vector<int> &c : chords )
    {
        const bool inside = std::any_of( c.begin(), c.end(), [&]( int t ) { return pcOf( t ) == pc; } );
        if ( !inside && std::any_of( c.begin(), c.end(), [&]( int t ) { return rubs( t, pc ); } ) ) return false;
    }
    return true;
}

}   // namespace

void drawChord( RackPlan &plan, const HarmonyAsk &ask, uint64_t seed )
{
    Rng r;
    r.seed( mixSeed( seed, 0x43484F5244ull ) );   // "CHORD"
    const float        u = r.uniform();
    std::vector<float> w;
    for ( const Kind &k : Kinds )
    {
        bool in = true;
        for ( int t = 0; t < k.m_n; ++t ) in = in && inScale( plan.m_scale, pcOf( k.m_tones[t] ) );
        w.push_back( in ? mixed( ask.m_mix, k.m_w ) : 0.0f );
    }
    const Kind &k = Kinds[std::max( 0, pickOf( w, u ) )];
    plan.m_nChordTones = k.m_n;
    const bool lowThird = plan.m_chordRoot < LowestInner;
    for ( int t = 0; t < k.m_n; ++t )
    {
        int iv = k.m_tones[t];
        // (The eleventh stays between the third and the fifth: where the third moves up an octave, so do they.)
        if ( lowThird && k.m_tones[2] == 5 && iv >= 5 ) iv += 12;
        plan.m_chordTones[t] = iv == -7 ? iv : placed( plan.m_chordRoot, iv );
    }
}

bool drawMotion( RackPlan &plan, const HarmonyAsk &ask, uint64_t seed )
{
    plan.m_moveN = 1;
    plan.m_moveAll = false;
    Rng r;
    r.seed( mixSeed( seed, 0x4D4F54494F4Eull ) );   // "MOTION"
    const float u = r.uniform(), uCycle = r.uniform(), uBars = r.uniform(), uStab = r.uniform();
    if ( ask.m_still ) return false;
    const bool       stabs = plan.m_figure == LayerIdE::CHORD;
    const bool       lead = plan.m_figure == LayerIdE::ACID || plan.m_figure == LayerIdE::PING;
    std::vector<int> home;
    for ( int t = 0; t < plan.m_nChordTones; ++t )
        if ( plan.m_chordTones[t] >= 0 ) home.push_back( plan.m_chordTones[t] );   // (no fourth under a root that moves)
    // A root a cycle goes to, in the octave where the chord stays near its place (F2 to A3 for its lowest tone).
    const auto rootOf = [&]( const Cycle &c, int s )
    {
        const int at = plan.m_chordRoot + c.m_root[s];
        return c.m_root[s] + ( at > 57 ? -12 : at < 41 ? 12 : 0 );
    };

    // The chords of a cycle, each as its tones above the root; empty where the cycle is no candidate.
    const auto chordsOf = [&]( const Cycle &c ) -> std::vector<std::vector<int>>
    {
        std::vector<std::vector<int>> out = { home };
        if ( c.m_planing )
        {
            if ( lead ) return {};   // what the track is remembered by keeps its pitch
            if ( c.m_root[1] == 1 && !inScale( plan.m_scale, 1 ) ) return {};
            int lowest = 0;
            for ( int s = 0; s < c.m_n; ++s ) lowest = std::min( lowest, rootOf( c, s ) );
            std::vector<int> shape = home;
            for ( int &iv : shape ) iv = placed( plan.m_chordRoot + lowest, iv );
            out[0] = shape;
            for ( int s = 1; s < c.m_n; ++s )
            {
                out.push_back( shape );
                for ( int &iv : out.back() ) iv += rootOf( c, s );
            }
            // (Without a bass to go with it the kick's and the rumble's root stay under it.)
            if ( !ask.m_bass && !staysClear( 0, out ) ) return {};
            return out;
        }
        for ( int s = 1; s < c.m_n; ++s )
        {
            const int              third = c.m_major[s] ? 4 : 3;
            const std::vector<int> target = { pcOf( c.m_root[s] ), pcOf( c.m_root[s] + third ),
                                              pcOf( c.m_root[s] + 7 ) };
            for ( int pc : target )
                if ( !inScale( plan.m_scale, pc ) ) return {};
            const std::vector<int> v = led( plan.m_chordRoot, out.back(), target );
            if ( v.empty() ) return {};
            out.push_back( v );
        }
        for ( int pc : figureTones( plan ) )
            if ( !staysClear( pc, out ) ) return {};
        return out;
    };

    if ( u < mixed( ask.m_mix, MoveChance ) )
    {
        std::vector<float>                         w;
        std::vector<std::vector<std::vector<int>>> chords;
        for ( const Cycle &c : Cycles )
        {
            chords.push_back( chordsOf( c ) );
            // A stab is planed more often, a pad led over its pedal.
            const float bias = c.m_planing == stabs ? 1.0f : 0.45f;
            w.push_back( chords.back().empty() ? 0.0f : bias * mixed( ask.m_mix, c.m_w ) );
        }
        const int k = pickOf( w, uCycle );
        if ( k >= 0 )
        {
            const Cycle &c = Cycles[k];
            plan.m_moveN = c.m_n;
            plan.m_moveAll = c.m_planing;
            plan.m_moveText = c.m_text;
            const float two = stabs && !ask.m_drone ? 0.5f * ask.m_mix[2] + 0.1f : 0.0f;
            plan.m_moveBars = uBars < two ? 2 : ( c.m_n > 2 || uBars < two + 0.55f * ( 1.0f - two ) ) ? 4 : 8;
            for ( int s = 0; s < c.m_n; ++s )
            {
                const std::vector<int> &tones = chords[static_cast<size_t>( k )][static_cast<size_t>( s )];
                plan.m_moveRoot[s] = rootOf( c, s );
                plan.m_moveCount[s] = static_cast<int>( std::min<size_t>( tones.size(), MaxTones ) );
                for ( int t = 0; t < plan.m_moveCount[s]; ++t )
                    plan.m_moveTones[s][t] = tones[static_cast<size_t>( t )];
            }
            // (The planed shape is the chord's from the first bar: the block moves, its voicing does not.)
            plan.m_nChordTones = plan.m_moveCount[0];
            for ( int t = 0; t < plan.m_nChordTones; ++t ) plan.m_chordTones[t] = plan.m_moveTones[0][t];
            if ( !c.m_planing )
            {
                // Over the pedal the voices that stay keep clear of every chord, or stay on the root.
                const std::vector<std::vector<int>> &all = chords[static_cast<size_t>( k )];
                if ( plan.m_figure != LayerIdE::BASS && plan.m_bassSize > 1 && !staysClear( pcOf( plan.m_bassSet[1] ), all ) )
                    plan.m_bassSize = 1;
                if ( plan.m_figure != LayerIdE::PING )
                    for ( int &note : plan.m_pingNote )
                        if ( !staysClear( pcOf( note - plan.m_pingRoot ), all ) ) note = plan.m_pingRoot;
                if ( !staysClear( pcOf( plan.m_droneNote - plan.m_chordRoot ), all ) )
                    plan.m_droneNote = plan.m_chordRoot + 12;
                if ( plan.m_figure != LayerIdE::ACID )
                    for ( int pc = 1; pc < 12; ++pc )
                        if ( !staysClear( pc, all ) ) plan.m_acidMask &= static_cast<uint16_t>( ~( 1u << pc ) );
            }
            return true;
        }
    }
    if ( stabs && uStab < mixed( ask.m_mix, StabChance ) )
    {
        // Five or six sixteenths in two bars, none on a downbeat, the minor shape on i, iv and v.
        static const uint32_t Hits[] = {
            ( 1u << 3 ) | ( 1u << 6 ) | ( 1u << 11 ) | ( 1u << 19 ) | ( 1u << 22 ),
            ( 1u << 2 ) | ( 1u << 7 ) | ( 1u << 10 ) | ( 1u << 18 ) | ( 1u << 23 ) | ( 1u << 27 ),
            ( 1u << 3 ) | ( 1u << 6 ) | ( 1u << 14 ) | ( 1u << 22 ) | ( 1u << 27 ),
            ( 1u << 2 ) | ( 1u << 5 ) | ( 1u << 11 ) | ( 1u << 18 ) | ( 1u << 21 ) | ( 1u << 26 ),
        };
        const std::vector<int> shape = { 0, placed( plan.m_chordRoot - 5, 3 ), 7 };
        std::vector<int>       still = { 0 };
        if ( ask.m_bass && plan.m_bassSize > 1 ) still.push_back( pcOf( plan.m_bassSet[1] ) );
        if ( ask.m_ping )
            for ( int k = 0; k < 64; ++k ) still.push_back( pcOf( plan.m_pingNote[k] - plan.m_pingRoot ) );
        if ( ask.m_drone ) still.push_back( pcOf( plan.m_droneNote - plan.m_chordRoot ) );
        if ( ask.m_acid )
            for ( int pc = 0; pc < 12; ++pc )
                if ( ( plan.m_acidMask & ( 1u << pc ) ) && inScale( plan.m_scale, pc ) ) still.push_back( pc );
        std::vector<int> away;
        for ( int shift : { 5, -5 } )
        {
            std::vector<int> c = shape;
            bool             in = true;
            for ( int &iv : c )
            {
                iv += shift;
                in = in && inScale( plan.m_scale, pcOf( iv ) );
            }
            if ( in && std::all_of( still.begin(), still.end(), [&]( int pc ) { return staysClear( pc, { c } ); } ) )
                away.push_back( shift );
        }
        if ( !away.empty() )
        {
            plan.m_nChordTones = 3;
            for ( int t = 0; t < 3; ++t ) plan.m_chordTones[t] = shape[static_cast<size_t>( t )];
            plan.m_figBars = 2;
            plan.m_figOn = Hits[r.below( 4 )];
            plan.m_figLength = 0.25;
            plan.m_figAccent = plan.m_figSlide = 0;
            int hit = 0, moved = 0;
            for ( int pos = 0; pos < 32; ++pos )
            {
                plan.m_figPitch[pos] = 0;
                if ( !( ( plan.m_figOn >> pos ) & 1u ) ) continue;
                // The first two hits say where home is; of the others one at least leaves it.
                const float v = r.uniform();
                const int   to = away[static_cast<size_t>( r.below( static_cast<int>( away.size() ) ) )];
                if ( hit >= 2 && ( v < 0.55f || ( hit == 4 && moved == 0 ) ) )
                {
                    plan.m_figPitch[pos] = static_cast<int8_t>( to );
                    ++moved;
                }
                if ( hit == 0 || hit == 3 ) plan.m_figAccent |= 1u << pos;
                ++hit;
            }
        }
    }
    return false;
}

std::string motionText( const RackPlan &plan )
{
    if ( plan.m_moveN < 2 ) return {};
    return std::string( plan.m_moveText ) + ", " + std::to_string( plan.m_moveBars ) + " bars each, " +
           ( plan.m_moveAll ? "everything moves with it" : "over the pedal" );
}

}   // namespace tot
