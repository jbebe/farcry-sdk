using System.Globalization;

namespace JackAll.Core.Format.Move;

/// <summary>
/// One overridable piece of a state: either the state with its branches elided, or all of one
/// value's branches within it.
/// </summary>
/// <remarks>
/// <see cref="Value"/> is null for the remainder. The triple is three engine-assigned values with no
/// positional component - the state's <c>m_stateNameHash</c>, the MOVE channel index, and the enum
/// value a criterion compares against: a weapon archetype's <c>iAnimationValue</c>, or an animal's
/// <c>selAnimalSpecies</c>.
/// </remarks>
public readonly record struct MoveUnit(uint StateHash, int Channel, int? Value)
{
    public bool IsRemainder => Value is null;

    /// <summary>
    /// The name this unit hashes from, and the one a hand-written fragment id may spell out.
    /// </summary>
    public string Key => Value is { } value
        ? $"movestate:{StateHash:x8}:ch{Channel}:v{value}"
        : $"movestate:{StateHash:x8}";

    /// <summary>A short, readable label for a fragment filename; the number after it is what binds.</summary>
    public string Label => LabelFor(null);

    /// <summary>
    /// The label, using the state's real name when one is known.
    /// </summary>
    /// <remarks>
    /// The channel and value stay on the end whatever the stem is, because two units of one state
    /// differ only by them - drop them and every branch of a state would file under one name.
    /// </remarks>
    public string LabelFor(string? stateName)
    {
        string stem = string.IsNullOrWhiteSpace(stateName) ? $"state_{StateHash:x8}" : stateName;
        return Value is { } value ? $"{stem}_ch{Channel}_v{value}" : stem;
    }

    public uint Id => Value is null ? StateHash : NameHash.Compute(Key);

    public override string ToString() => Key;
}

/// <summary>
/// Splits one state into the pieces a mod overrides independently.
/// </summary>
/// <remarks>
/// A state on its own is the wrong unit for the job. The graph's big top-level states are shared
/// containers holding one branch per weapon, so retargeting a single weapon's clips rewrites a few
/// values inside a subtree of thousands - the VSS Vintorez changes 81 clip hashes, 324 bytes, and
/// shipping the states that hold them costs 11.2 MB of XML, worse than the 1.8 MB binary it replaces.
///
/// Splitting a state again at the branches pinned to a weapon or an animal species takes that to 287
/// objects, and every one of them belongs to the weapon being modded - so two mods retargeting
/// different weapons never touch the same file. Only 48 of <c>movemgr.bin</c>'s 1,687 states have such
/// branches, so the other 1,639 are unaffected.
///
/// See docs/docs/file-formats/move.md.
/// </remarks>
public static class MoveUnits
{
    public const int AnimalSpeciesChannel = 27;

    /// <summary>
    /// The asset set this object's own criteria pin it to, as a channel and value.
    /// </summary>
    /// <remarks>
    /// Both weapon channels count: a draw or holster branch is gated on <c>DesiredWeapon</c>, the
    /// weapon being switched to, and three of the five sites playing the Dart Rifle's draw clip are
    /// pinned that way. <c>AnimalSpecies</c> picks an animal's set the same way.
    /// </remarks>
    public static (int Channel, int Value)? PinOf(MoveObject obj)
        => PinCriterionOf(obj) is { } criterion
            ? ((int)criterion.Field("m_eValueID")!.Value, unchecked((int)criterion.Field("m_Value")!.Value))
            : null;

    /// <summary>The criterion <see cref="PinOf"/> reads the pin from.</summary>
    public static MoveObject? PinCriterionOf(MoveObject obj)
    {
        foreach (MoveOp op in obj.Ops)
        {
            if (op.Name == "CMoveCriteria" && op.Target is { ClassName: "CMoveCriteriaEnumEqual" } criterion
                && criterion.Field("m_eValueID") is { } channel
                && (MoveWeapons.IsWeaponChannel((int)channel) || channel == AnimalSpeciesChannel)
                && criterion.Field("m_Value") is not null)
            {
                return criterion;
            }
        }

        return null;
    }

    /// <summary>One elided branch: the subtree, its unit, and the field it hung off.</summary>
    public readonly record struct Site(MoveObject Branch, MoveUnit Unit, string Name);

    /// <summary>
    /// Finds every outermost pinned branch in a state: pinned itself, with no pinned ancestor inside
    /// the state. Descending no further is what keeps a value's whole branch in one piece.
    /// </summary>
    /// <remarks>Pre-order, which is the order a fragment's sites are matched back up in.</remarks>
    public static IReadOnlyList<Site> BranchesOf(MoveObject state, uint stateHash)
    {
        List<Site> found = [];
        Walk(state, string.Empty, root: true);
        return found;

        void Walk(MoveObject node, string name, bool root)
        {
            if (!root && PinOf(node) is { } pin)
            {
                found.Add(new Site(node, new MoveUnit(stateHash, pin.Channel, pin.Value), name));
                return;
            }

            foreach (MoveOp op in node.Ops)
            {
                if (op.Kind == MoveOpKind.PointerNew)
                {
                    Walk(op.Target!, op.Name, root: false);
                }
            }
        }
    }

    /// <summary>Every unit a state splits into, remainder first.</summary>
    public static IReadOnlyList<MoveUnit> UnitsOf(MoveObject state, uint stateHash)
    {
        List<MoveUnit> units = [new MoveUnit(stateHash, 0, null)];
        foreach (Site site in BranchesOf(state, stateHash))
        {
            if (!units.Contains(site.Unit))
            {
                units.Add(site.Unit);
            }
        }

        return units;
    }

    /// <summary>Where a branch pinned to <paramref name="value"/> goes after the site at
    /// <paramref name="anchor"/>: past every site right behind it on the same channel with no greater value.</summary>
    public static int Place(IReadOnlyList<MoveOp> ops, int anchor, int channel, int value)
    {
        int at = anchor + 1;
        while (at < ops.Count && ops[at] is { Kind: MoveOpKind.PointerNew, Target: { } sibling }
               && PinOf(sibling) is { } pin && pin.Channel == channel && pin.Value <= value)
        {
            at++;
        }

        return at;
    }

    /// <summary>Puts <paramref name="copy"/> under <paramref name="owner"/> by <see cref="Place"/> after the
    /// site of <paramref name="anchor"/>, returning its op index.</summary>
    public static int InsertAfter(MoveObject owner, MoveObject anchor, MoveObject copy, int channel, int value)
    {
        int at = IndexOf(owner.Ops, anchor);
        int slot = Place(owner.Ops, at, channel, value);
        owner.Ops.Insert(slot, owner.Ops[at].WithTarget(copy));
        return slot;
    }

    /// <summary>
    /// The value whose sites <paramref name="unit"/>'s sites follow by <see cref="Place"/>, the highest
    /// that fits among the units <paramref name="anchors"/> accepts, or null when none does.
    /// </summary>
    public static int? AnchorOf(MoveStateIndex index, MoveObject state, uint stateHash, MoveUnit unit, Func<MoveUnit, bool> anchors)
    {
        IReadOnlyList<Site> sites = BranchesOf(state, stateHash);
        List<Site> own = [.. sites.Where(s => s.Unit == unit)];
        IEnumerable<MoveUnit> candidates = sites.Select(s => s.Unit).Distinct()
            .Where(u => u.Channel == unit.Channel && u != unit && anchors(u))
            .OrderByDescending(u => u.Value);
        foreach (MoveUnit candidate in candidates)
        {
            List<Site> anchorSites = [.. sites.Where(s => s.Unit == candidate)];
            if (anchorSites.Count == own.Count && Reproduces(anchorSites))
            {
                return candidate.Value;
            }
        }

        return null;

        // Takes the unit's sites out and puts them back by Place: true when they land where they are.
        bool Reproduces(List<Site> anchorSites)
        {
            HashSet<MoveObject> mine = [.. own.Select(s => s.Branch)];
            Dictionary<MoveObject, List<MoveOp>> lists = [];
            foreach (MoveObject owner in own.Select(s => index.OwnerOf(s.Branch)!).Distinct())
            {
                lists[owner] = [.. owner.Ops.Where(op => op.Kind != MoveOpKind.PointerNew || !mine.Contains(op.Target!))];
            }

            for (int k = 0; k < own.Count; k++)
            {
                MoveObject owner = index.OwnerOf(own[k].Branch)!;
                if (index.OwnerOf(anchorSites[k].Branch) != owner)
                {
                    return false;
                }

                List<MoveOp> ops = lists[owner];
                int at = Place(ops, IndexOf(ops, anchorSites[k].Branch), unit.Channel, unit.Value!.Value);
                ops.Insert(at, owner.Ops[IndexOf(owner.Ops, own[k].Branch)]);
            }

            return lists.All(list => list.Value.Select(op => op.Target).SequenceEqual(list.Key.Ops.Select(op => op.Target)));
        }
    }

    /// <summary>Where the op creating <paramref name="child"/> sits in <paramref name="ops"/>.</summary>
    private static int IndexOf(List<MoveOp> ops, MoveObject child)
        => ops.FindIndex(op => op.Kind == MoveOpKind.PointerNew && op.Target == child);

    /// <summary>The unit a fragment id names, when the id spells the key out rather than hashing it.</summary>
    public static MoveUnit? Parse(string key)
    {
        string[] parts = key.Split(':');
        if (parts.Length is not (2 or 4) || parts[0] != "movestate"
            || !uint.TryParse(parts[1], NumberStyles.HexNumber, CultureInfo.InvariantCulture, out uint hash))
        {
            return null;
        }

        if (parts.Length == 2)
        {
            return new MoveUnit(hash, 0, null);
        }

        if (!parts[2].StartsWith("ch", StringComparison.Ordinal)
            || !parts[3].StartsWith('v')
            || !int.TryParse(parts[2][2..], out int channel)
            || !int.TryParse(parts[3][1..], out int value))
        {
            return null;
        }

        return new MoveUnit(hash, channel, value);
    }
}
