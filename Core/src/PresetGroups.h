/**
 * @file PresetGroups.h
 * @brief What a group of factory presets is made of, and the groups beyond an engine's first sixteen (PresetsMore.cpp).
 *
 * Taken out of Presets.cpp on 25.12.2026, when the banks grew past sixteen groups: both sources describe their groups with
 * these. The further groups stand behind the old ones, so the same index stays the same sound.
 * @author Rene Weller
 */
#pragma once
#include "tot/Params.h"
#include <cstdint>
#include <vector>

namespace tot::bank
{

/** @brief A knob's range in a group and the axis that moves it: 'A' the adjective's, 'B' the noun's, 'R' a draw. */
struct Axis
{
    int   m_k;      ///< the knob (its index in the module)
    float m_lo;     ///< the low end of its range in the group
    float m_hi;     ///< the high end
    char  m_axis;   ///< what moves it: 'A' the adjective, 'B' the noun, 'R' a draw
};

/** @brief A group: its name, which of the engine's four adjective rows it uses, its nouns, its knobs, its styles. */
struct Group
{
    const char       *m_name;         ///< the group's name
    int               m_adjectives;   ///< which of the engine's four adjective rows it uses
    const char       *m_nouns[8];     ///< its eight nouns
    std::vector<Axis> m_axes;         ///< its knobs
    float             m_styles[4];    ///< Hypnotic, Ostgut, Dub, Raw
    uint32_t          m_roles = 0;    ///< a kit lane's roles (bit PercRole), 0: any
};

/**
 * @brief The bit of role @p r in Group::roles.
 * @param[in] r  the role
 * @return its bit
 */
constexpr uint32_t bit( PercRoleE r )
{
    return 1u << static_cast<int>( r );
}

/**
 * @brief An engine's groups beyond its first sixteen.
 * @param[in] m  the engine
 * @return the groups, behind the first sixteen in the bank (empty for a module without presets)
 */
const std::vector<Group> &moreGroups( ModuleE m );

}   // namespace tot::bank
