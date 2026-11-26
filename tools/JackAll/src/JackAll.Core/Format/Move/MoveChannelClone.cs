using JackAll.Core.Format.Move.Rules;

namespace JackAll.Core.Format.Move;

/// <summary>What a channel clone copied, and the clips in the copies no map entry named.</summary>
public sealed record MoveChannelCloneResult(int Branches, int ClipsRemapped, IReadOnlyList<uint> Unmapped);

/// <summary>
/// Gives a new value of an enum channel a copy of every branch a donor value is pinned to, with the
/// copies' clips remapped - the animal species' counterpart to cloning a weapon.
/// </summary>
/// <remarks>
/// A branch is an object whose own criterion is <c>CMoveCriteriaEnumEqual</c> on the channel and the
/// donor value, with no such branch above it. Each copy goes right after its donor: values of one enum
/// exclude each other, so the order among them decides nothing.
/// </remarks>
public static class MoveChannelClone
{
    public static MoveChannelCloneResult Clone(
        MoveFile file, int channel, int donor, int target, IReadOnlyDictionary<uint, uint> clips)
    {
        MoveStateIndex index = MoveStateIndex.Build(file);
        if (file.Objects.Any(obj => PinnedTo(obj, channel, target)))
        {
            throw new MoveFormatException($"Channel {channel} already has branches for value {target}.");
        }

        List<MoveObject> branches = [.. file.Objects.Where(obj => PinnedTo(obj, channel, donor) && !UnderBranch(obj))];
        if (branches.Any(MoveEdits.HoldsState))
        {
            throw new MoveFormatException("A branch holds a nested state, whose name a copy would duplicate.");
        }

        int remapped = 0;
        HashSet<uint> unmapped = [];
        foreach (MoveObject branch in branches)
        {
            MoveObject copy = MoveEdits.DeepCopy(branch);
            MoveEdits.Repin(copy, donor, target, (uint)channel);
            foreach (MoveObject node in copy.Subtree())
            {
                for (int i = 0; i < node.Ops.Count; i++)
                {
                    if (node.Ops[i].Name != MoveWeapons.ClipField)
                    {
                        continue;
                    }
                    if (clips.TryGetValue(node.Ops[i].Number, out uint clip))
                    {
                        node.Ops[i] = node.Ops[i].WithNumber(clip);
                        remapped++;
                    }
                    else
                    {
                        unmapped.Add(node.Ops[i].Number);
                    }
                }
            }

            MoveObject owner = index.OwnerOf(branch)!;
            int at = owner.Ops.FindIndex(op => op.Kind == MoveOpKind.PointerNew && op.Target == branch);
            owner.Ops.Insert(at + 1, owner.Ops[at].WithTarget(copy));
        }

        file.Reindex();
        return new MoveChannelCloneResult(branches.Count, remapped, [.. unmapped.Order()]);

        bool UnderBranch(MoveObject obj)
        {
            for (MoveObject? owner = index.OwnerOf(obj); owner is not null; owner = index.OwnerOf(owner))
            {
                if (PinnedTo(owner, channel, donor))
                {
                    return true;
                }
            }
            return false;
        }
    }

    private static bool PinnedTo(MoveObject obj, int channel, int value)
        => obj.Ops.Any(op => op is { Name: "CMoveCriteria", Kind: MoveOpKind.PointerNew, Target.ClassName: "CMoveCriteriaEnumEqual" }
            && op.Target!.Field("m_eValueID") == (uint)channel && op.Target.Field("m_Value") == unchecked((uint)value));
}
