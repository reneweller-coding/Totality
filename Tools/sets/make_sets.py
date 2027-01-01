"""Totality's factory sets (17.10.2026): 512 DJ sets to begin a night with -> Core/src/FactorySetsData.inc.

The first half: each of the four styles goes through the seven arcs (set.dramaturgy), nine sets an arc, and every style has one night of
twelve hours more: 4 x 7 x 9 + 4 = 256. A set is what a player would save after an evening of curating -- a seed and the
set's knobs, the rest at its defaults (the composer picks every track's sounds as always):

- its length, from the lengths the arc is played at (a warm-up an hour or two, a Sunday three or four, a marathon
  a night);
- the styles: two sets in three follow the set's energy along the ladder Dub, Hypnotic, Ostgut, Raw Peak
  (set.journey), the third keeps its style; a Flat set always keeps it (its energy hardly moves);
- a track's time, the blend (16 or 32 bars), the live loops, the FX breaks, the DJ's hand -- drawn within what fits the
  arc (a peak blends short and changes often, a Sunday lets a track run);
- now and then the pull towards Dub or Hypnotic (compose.dub_share, compose.hypnotic_share).

Every set a name of its own (two words of the night and the machine), drawn without repeats. The draws are seeded, so
the bank is the same every time the script runs.

**The second half** (01.01.2027). The first one's sets differ by their arc and their seed, within what fits it. These 256 go
to the edges: ten characters in each of the four styles -- records that run for six minutes on three decks or change every
two, nothing but tools, but chords, but the 303, but toms, a style of its own on the Style page (custom.*) that is bare or
never rests, a night between two styles or through all four -- and the long nights. CANDIDATES of each are drawn, composed
and described, and spread.py takes those that lie farthest from the first 256 and from each other (chosen.json keeps
which):

    python Tools/sets/make_sets.py --choose bin/msvc/tot_render.exe

Only needed when the characters change or the composer plays something else altogether; then the lengths again, as below.

How long each plays is measured by composing it: the render tool describes every one (spread.py keeps the answers, so after
--choose it is there already), and the table gets the lengths, 2 s for the rooms included, as the render app renders them:

    python Tools/sets/make_sets.py --lengths bin/msvc/tot_render.exe

Without it the lengths are 0, and the app measures them itself, which takes its time. After a change to the composer the
table is measured again the same way.
"""
import json
import math
import sys
import pathlib
import random
import re

import spread

ROOT = pathlib.Path(__file__).resolve().parents[2]
OUT = ROOT / "Core" / "src" / "FactorySetsData.inc"
CHOSEN = pathlib.Path(__file__).resolve().parent / "chosen.json"
DESCRIBED = ROOT / "work" / "sets_described.txt"
TAIL = 2.0   # s the render app goes on after the end, for the rooms (Tools/renderapp/Source.cpp)

STYLES = ["Hypnotic", "Ostgut", "Dub", "Raw Peak"]
# The arcs (DramaturgyNames) with the lengths they are played at, minutes, and their knobs' ranges: a track's time,
# the share of 32-bar blends, the DJ's hand.
ARCS = {
    "Warm-up": dict(lengths=[60, 90, 120], track=(3.5, 5.0), long_blend=0.7, hand=(0.2, 0.5)),
    "Peak": dict(lengths=[60, 90, 120], track=(2.8, 3.8), long_blend=0.3, hand=(0.5, 0.9)),
    "Closing": dict(lengths=[60, 90, 120], track=(3.2, 4.5), long_blend=0.6, hand=(0.4, 0.7)),
    "Sunday": dict(lengths=[120, 180, 240], track=(3.8, 5.5), long_blend=0.8, hand=(0.3, 0.6)),
    "Flat": dict(lengths=[60, 90, 120], track=(3.0, 4.5), long_blend=0.5, hand=(0.3, 0.6)),
    "Cruise": dict(lengths=[90, 120, 180], track=(3.5, 5.0), long_blend=0.6, hand=(0.3, 0.6)),
    "Marathon": dict(lengths=[360, 480, 600], track=(3.0, 4.5), long_blend=0.5, hand=(0.4, 0.8)),
}
PER_ARC = 9

FIRST = ["Concrete", "Iron", "Sodium", "Basement", "Hollow", "Static", "Velvet", "Midnight", "Furnace", "Tunnel",
         "Steel", "Chrome", "Shadow", "Grey", "Signal", "Ritual", "Pressure", "Low", "Smoke", "Ashen", "Cobalt", "Neon",
         "Rust", "Graphite", "Turbine", "Vault", "Bunker", "Warehouse", "Black", "Silent", "Endless", "Deep", "Raw",
         "Cold", "Electric", "Mercury", "Carbon", "Tungsten", "Cellar", "Strobe", "Fog", "Ozone", "Granite", "Copper",
         "Fluorescent", "Sublevel", "Night", "Distant"]
SECOND = ["Hours", "Hall", "Liturgy", "Machine", "Vigil", "Floor", "Current", "Corridor", "Shift", "Sermon", "Circuit",
          "Procession", "Drift", "Rite", "Session", "Chamber", "Sequence", "Heartbeat", "Dawn", "Descent",
          "Transmission", "Loop", "Mass", "Spiral", "System", "Motion", "Gravity", "Frequency", "Orbit", "Momentum",
          "Undertow", "Assembly", "Pulse", "Tide", "Cathedral", "Doctrine", "Discipline", "Patrol", "Hymn",
          "Mechanism", "Horizon", "Labyrinth", "Engine", "Furnace", "Signal", "Pressure", "Static", "Ritual"]


def length_text(minutes):
    """A set's length as people say it."""
    if minutes < 60:
        return f"{minutes} min"
    if minutes % 60:
        return f"{minutes} min"
    h = minutes // 60
    return "1 hour" if h == 1 else f"{h} hours"


def names(rng, count, first=None, second=None, seen=()):
    """Two words each, never the same word twice in a name, never a name twice."""
    out, seen = [], set(seen)
    while len(out) < count:
        a, b = rng.choice(first or FIRST), rng.choice(second or SECOND)
        if a == b or a + " " + b in seen:
            continue
        seen.add(a + " " + b)
        out.append(a + " " + b)
    return out


def first_half():
    """The first 256 sets: (name, style, arc, note, text)."""
    rng = random.Random(17102026)
    plan = []
    for style in STYLES:
        for arc, a in ARCS.items():
            for k in range(PER_ARC):
                plan.append((style, arc, a["lengths"][k % 3], k % 3 != 2 and arc != "Flat"))
        plan.append((style, "Marathon", 720, True))   # a night of twelve hours
    out = []
    for (style, arc, minutes, wander), name in zip(plan, names(rng, len(plan))):
        a = ARCS[arc]
        knobs = [
            ("compose.style", style),
            ("set.dramaturgy", arc),
            ("set.journey", "Wander" if wander else "Stay"),
            ("set.minutes", f"{minutes}"),
            ("set.track_minutes", f"{rng.uniform(*a['track']):.2f}"),
            ("set.blend", "32 bars" if rng.random() < a["long_blend"] else "16 bars"),
            ("set.loops", f"{rng.uniform(0.25, 0.8):.2f}"),
            ("set.fx_breaks", f"{rng.uniform(0.1, 0.55):.2f}"),
            ("set.dj_hand", f"{rng.uniform(*a['hand']):.2f}"),
        ]
        if rng.random() < 0.3 and style != "Dub":
            knobs.append(("compose.dub_share", f"{rng.uniform(0.1, 0.45):.2f}"))
        if rng.random() < 0.3 and style != "Hypnotic":
            knobs.append(("compose.hypnotic_share", f"{rng.uniform(0.1, 0.45):.2f}"))
        seed = rng.randrange(1, 2 ** 31)
        text = ["# Totality set", f"seed={seed}", "minutes=0", f"set={minutes}"]
        text += [f"param {k}={v}" for k, v in knobs]
        note = length_text(minutes) + (", the styles following the energy" if wander else f", {style} all night")
        out.append((name, style, arc, note, "\n".join(text) + "\n"))
    return out


# ---------------------------------------------------------------- the second half (01.01.2027)

FIRST_2 = ["Brutal", "Hydraulic", "Magnetic", "Radial", "Oblique", "Vertical", "Lateral", "Tidal", "Molten", "Frozen",
           "Sunken", "Buried", "Burnt", "Blind", "Mute", "Second", "Third", "Seventh", "Winter", "August", "Northern",
           "Eastern", "Outer", "Inner", "Lower", "Upper", "Plain", "Narrow", "Wide", "Heavy", "Weightless", "Lucid",
           "Opaque", "Porous", "Rigid", "Elastic", "Woven", "Forged", "Welded", "Cast", "Hammered", "Polished", "Crude",
           "Diesel", "Ether", "Salt", "Chalk", "Asphalt"]
SECOND_2 = ["Method", "Ordinance", "Lattice", "Girder", "Rotor", "Piston", "Valve", "Boiler", "Silo", "Hangar", "Depot",
            "Platform", "Underpass", "Staircase", "Courtyard", "Threshold", "Aperture", "Membrane", "Filament", "Alloy",
            "Residue", "Sediment", "Erosion", "Friction", "Torque", "Inertia", "Entropy", "Resonance", "Oscillation",
            "Interval", "Repetition", "Variation", "Reduction", "Extension", "Passage", "Crossing", "Exit", "Return",
            "Afterhours", "Daybreak", "Blackout", "Curfew", "Vespers", "Compline", "Matins", "Litany", "Antiphon", "Canon"]
PER_CHARACTER = 6
NIGHTS_PER_STYLE = 4
CANDIDATES = 14
CUSTOM = {"bpm_low": "m_bpmLow", "bpm_high": "m_bpmHigh", "arc": "m_arcWeight", "peak": "m_peakWeight",
          "endless": "m_endlessWeight", "sub_chance": "m_subChance", "blocks_low": "m_blocksLow",
          "blocks_high": "m_blocksHigh", "mutation": "m_mutation", "reroll": "m_reroll", "polymeter": "m_polymeterChance",
          "fill": "m_fillChance", "edge": "m_edgeChance", "max_reduction": "m_maxReduction", "swing_low": "m_swingLow",
          "swing_high": "m_swingHigh", "event_rate": "m_eventRate", "throw_share": "m_throwShare",
          "density_cap": "m_densityCap", "similarity": "m_simTarget", "peak_lufs": "m_peakLufs"}
CHARACTERS = {
    "Three decks": "records of six minutes, two or three always running",
    "Quick changes": "a new record every three minutes, the hand on the mixer",
    "Tools": "nothing but tools and rollers",
    "Chords": "stabs and dub chords all night",
    "303": "the acid line all night",
    "Tribal": "toms, rims and a deep swing",
    "Bare": "a few voices, and they stay",
    "Restless": "every layer there is, and none stays",
    "Between two styles": "",
    "All four styles": "from Dub to Raw Peak along the energy",
}
NIGHT = "Long night"
KNOB = re.compile(r"param ([^=]+)=(.*)")


def profiles():
    """Each style's numbers as the Style page has them (custom.*), read from Core/src/compose/Style.cpp."""
    text = (ROOT / "Core" / "src" / "compose" / "Style.cpp").read_text(encoding="utf-8")
    out = {}
    for style in STYLES:
        block = text[text.index(f'.m_name = "{style}"'):]
        out[style] = {k: float(re.search(r"\." + f + r"\s*=\s*(?://[^\n]*\n\s*)?(-?[0-9.]+)f?", block).group(1))
                      for k, f in CUSTOM.items()}
        out[style]["bpm_high"] = min(140.0, out[style]["bpm_high"])   # (as far as the knob goes)
    return out


def second_half_candidates():
    """The cells of the second half: [(style, group, how many are taken, [(note, text, knobs), ...]), ...]."""
    rng = random.Random(1012029)
    base = profiles()
    cells = []
    u = rng.uniform

    def member(style, name, lengths, arcs):
        arc, minutes = rng.choice(arcs), rng.choice(lengths)
        knobs = {"compose.style": style, "set.dramaturgy": arc, "set.journey": rng.choice(["Wander", "Stay"]),
                 "set.minutes": f"{minutes}", "set.track_minutes": u(2.4, 5.2), "set.blend": rng.choice(["16 bars", "32 bars"]),
                 "set.loops": u(0.0, 1.0), "set.fx_breaks": u(0.0, 0.8), "set.dj_hand": u(0.0, 1.0)}
        what = CHARACTERS.get(name, "the whole night")
        p = None
        if name == "Three decks":
            knobs.update({"set.track_minutes": u(5.2, 6.0), "set.blend": "32 bars", "set.loops": u(0.85, 1.0),
                          "set.fx_breaks": u(0.0, 0.2), "set.dj_hand": u(0.05, 0.4)})
        elif name == "Quick changes":
            knobs.update({"set.track_minutes": u(2.0, 2.4), "set.blend": "16 bars", "set.loops": u(0.0, 0.4),
                          "set.fx_breaks": u(0.5, 1.0), "set.dj_hand": u(0.75, 1.0)})
        elif name in ("Tools", "Chords", "303", "Tribal"):
            knobs["compose.archetype"] = {"Tools": rng.choice(["Tool", "Roller"]), "Chords": rng.choice(["Stab", "Dub Chord"]),
                                          "303": "Acid", "Tribal": "Tribal"}[name]
            if name == "Tribal":
                p = dict(base[style], swing_low=u(55.0, 57.5), swing_high=u(58.0, 61.0), polymeter=1.0, fill=u(0.3, 0.7),
                         mutation=u(0.2, 0.5))
        elif name == "Bare":   # (at five voices half the night had nothing pitched beside the kick and the hats)
            p = dict(base[style], density_cap=rng.choice([8, 8, 8] if style in ("Hypnotic", "Raw Peak") else [6, 7, 7]),
                     mutation=u(0.0, 0.1), reroll=u(0.0, 0.06), fill=0.0,
                     event_rate=u(0.05, 0.2), similarity=u(0.95, 0.98), arc=1.0, peak=0.0, endless=0.0, polymeter=u(0.2, 0.8))
        elif name == "Restless":
            p = dict(base[style], density_cap=rng.choice([11, 12]), mutation=u(0.55, 0.9), reroll=u(0.4, 0.8), fill=u(0.3, 0.6),
                     event_rate=u(0.7, 1.0), similarity=u(0.74, 0.82), polymeter=1.0)
        elif name == "Between two styles":
            other = rng.choice([s for s in STYLES if s != style])
            knobs.update({"set.journey": "Stay", "compose.morph_to": other, "compose.morph": u(0.4, 0.6)})
            what = f"half way between {style} and {other}"
        elif name == "All four styles":
            knobs["set.journey"] = "All"
        if p is not None:
            knobs.update({"set.journey": "Stay", "custom.use": "1"})
            knobs.update({f"custom.{k}": p[k] for k in CUSTOM})
        knobs = {k: v if isinstance(v, str) else f"{v:.2f}" for k, v in knobs.items()}
        seed = rng.randrange(1, 2 ** 31)
        text = ["# Totality set", f"seed={seed}", "minutes=0", f"set={minutes}"] + [f"param {k}={v}" for k, v in knobs.items()]
        return f"{length_text(minutes)}, {arc}: {what}", "\n".join(text) + "\n", knobs

    for style in STYLES:
        for name in CHARACTERS:
            lengths = [30, 45, 60, 75] if name == "Quick changes" else [45, 75, 90, 120, 150, 210]
            cells.append((style, name, PER_CHARACTER,
                          [member(style, name, lengths, list(ARCS)) for _ in range(CANDIDATES)]))
        cells.append((style, NIGHT, NIGHTS_PER_STYLE,
                      [member(style, NIGHT, [300, 420, 540, 660], ["Marathon", "Sunday", "Cruise", "Closing"])
                       for _ in range(10)]))
    return cells


# What a character shows itself by: only the half of its candidates that has the most of it is taken from.
SHOWS = {
    "Three decks": lambda d: d["ways"][0] + 0.2 * d["loops"] / d["pieces"],
    "Quick changes": lambda d: d["pieces"] / d["secs"],
    "Tools": lambda d: d["kinds"][0] + d["kinds"][1],
    "Chords": lambda d: d["cov"][CHORD],
    "303": lambda d: d["cov"][ACID],
    "Tribal": lambda d: sum(d["cov"][p] * d["rate"][p] for p in PERC),
    "Bare": lambda d: -sum(d["cov"][p] * d["rate"][p] for p in PERC),
    "Restless": lambda d: sum(d["cov"][p] * d["rate"][p] for p in PERC),
}
PERC, PING, BASS, ACID, CHORD, DRONE, TEXTURE = range(2, 14), 14, 15, 16, 17, 18, 19   # PartE (Score.h)
SHOWN = ((1, "BPM"), (4, "tracks an hour"), (5, "hits of the kit a bar"), (9, "303"), (8, "chord"), (22, "cuts"))


def features(d, knobs):
    """A set's numbers for spread.py: what is heard of it (Describe.h), and what of the knobs no note shows."""
    cov, rate = d["cov"], d["rate"]
    f = [1.5 * math.log(d["secs"]), d["bpm"][0], d["bpm"][0], d["bpm"][2] - d["bpm"][1],
         60.0 * d["pieces"] / (d["secs"] / 60.0), sum(cov[p] * rate[p] for p in PERC), sum(cov[p] for p in PERC),
         cov[BASS], cov[CHORD], cov[ACID], cov[PING], cov[DRONE], cov[TEXTURE], cov[CHORD] * rate[CHORD],
         cov[BASS] * rate[BASS], d["sub"], d["loops"] / d["pieces"], d["moves"] / d["pieces"]]
    f += d["ways"] + d["kinds"] + d["forms"] + d["arc"]
    swing = 0.5 * (float(knobs.get("custom.swing_low", 53.0)) + float(knobs.get("custom.swing_high", 57.0)))
    return f + [swing, float(knobs["set.fx_breaks"]), 1.0 if knobs["set.blend"] == "32 bars" else 0.0]


def good(d, knobs):
    """Whether a set may be taken: it is about as long as it says, and never long without a pitched voice."""
    if not 0.88 < d["secs"] / 60.0 / float(knobs["set.minutes"]) < 1.25:
        return False
    return sum(d["cov"][v] for v in (PING, BASS, ACID, CHORD, DRONE)) > 0.9 and max(d["cov"][v] for v in (BASS, ACID, CHORD)) > 0.32


def knobs_of(text):
    """The knobs a set's text names."""
    return dict(KNOB.match(line).groups() for line in text.splitlines() if KNOB.match(line))


def choose(tool):
    """Composes and describes every candidate, takes the farthest of each cell, and writes chosen.json."""
    old, cells = first_half(), second_half_candidates()
    texts = [row[4] for row in old] + [m[1] for cell in cells for m in cell[3]]
    described = spread.describe(tool, texts, 8, str(DESCRIBED))
    values = [features(d, knobs_of(t)) for d, t in zip(described, texts)]
    points = spread.points(values)
    first = points[:len(old)]
    groups, at = [], len(old)
    for _, name, count, members in cells:
        may = [i for i in range(len(members)) if good(described[at + i], members[i][2])]
        if name in SHOWS:
            may.sort(key=lambda i: -SHOWS[name](described[at + i]))
            may = sorted(may[:max(count + 2, len(may) // 2)])
        groups.append((count, [(i, points[at + i]) for i in may]))
        at += len(members)
    taken = spread.choose(first, groups)
    with open(CHOSEN, "w", encoding="utf-8", newline="\n") as f:
        json.dump([sorted(i for i, _ in t) for t in taken], f)
        f.write("\n")
    new, at = [], len(old)
    for t, (_, _, _, members) in zip(taken, cells):
        new += [at + i for i, _ in t]
        at += len(members)
    near = spread.nearest(first + [points[i] for i in new])
    print(f"nearest neighbour, median: the first 256 among themselves {spread.median(spread.nearest(first)):.2f}, the new ones "
          f"among all {spread.median(near[len(first):]):.2f}, the least of these {min(near[len(first):]):.2f}")
    for k, what in SHOWN:
        a, b = [v[k] for v in values[:len(old)]], [values[i][k] for i in new]
        print(f"  {what}: {min(a):.2f} to {max(a):.2f} before, {min(b):.2f} to {max(b):.2f} in the new ones")


def second_half(seen):
    """The second 256 sets, as chosen.json has them: (name, style, group, note, text)."""
    rng = random.Random(1012031)
    rows = []
    for (style, group, _, members), picks in zip(second_half_candidates(), json.load(open(CHOSEN, encoding="utf-8"))):
        rows += [(style, group, members[i][0], members[i][1]) for i in picks]
    return [(name, *row) for name, row in zip(names(rng, len(rows), FIRST_2, SECOND_2, seen), rows)]


def sets():
    """The 512 sets, a style's together: (name, style, group, note, text)."""
    rows = first_half()
    rows += second_half({row[0] for row in rows})
    return sorted(rows, key=lambda row: STYLES.index(row[1]))


def c_string(s):
    """A C string literal, a line of the set to a line of the source."""
    lines = s.split("\n")
    parts = [line.replace("\\", "\\\\").replace('"', '\\"') + "\\n" for line in lines[:-1]]
    return "\n".join(f'      "{p}"' for p in parts)


def main():
    if "--choose" in sys.argv:
        choose(sys.argv[sys.argv.index("--choose") + 1])
        return
    rows = sets()
    lengths = {}
    if "--lengths" in sys.argv:
        described = spread.describe(sys.argv[sys.argv.index("--lengths") + 1], [row[4] for row in rows], 8, str(DESCRIBED))
        lengths = {row[0]: d["secs"] + TAIL for row, d in zip(rows, described)}
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("// The factory's DJ sets (FactorySets.h), written by Tools/sets/make_sets.py -- not by hand.\n")
        for name, style, arc, note, text in rows:
            f.write(f'    {{ "{name}", "{style}", "{arc}", "{note}",\n{c_string(text)},\n'
                    f'      {lengths.get(name, 0.0):.1f} }},\n')
    measured = sum(1 for row in rows if row[0] in lengths)
    print(f"{len(rows)} sets, {measured} with their lengths -> {OUT}")


if __name__ == "__main__":
    main()
