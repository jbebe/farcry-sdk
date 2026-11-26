using JackAll.Cli.Commands;
using JackAll.Cli.Commands.Ai;
using JackAll.Cli.Commands.Archive;
using JackAll.Cli.Commands.DepLoad;
using JackAll.Cli.Commands.Domino;
using JackAll.Cli.Commands.Fc2Model;
using JackAll.Cli.Commands.Fcb;
using JackAll.Cli.Commands.Fixtures;
using JackAll.Cli.Commands.Hkx;
using JackAll.Cli.Commands.Legacy;
using JackAll.Cli.Commands.Mab;
using JackAll.Cli.Commands.Mft;
using JackAll.Cli.Commands.Mgb;
using JackAll.Cli.Commands.Mod;
using JackAll.Cli.Commands.Move;
using JackAll.Cli.Commands.NavMesh;
using JackAll.Cli.Commands.Rml;
using JackAll.Cli.Commands.Sav;
using JackAll.Cli.Commands.Sbao;
using JackAll.Cli.Commands.Spk;
using JackAll.Cli.Commands.Shader;
using JackAll.Cli.Commands.Skeleton;
using JackAll.Cli.Commands.World;
using JackAll.Cli.Commands.Xbg;
using JackAll.Cli.Commands.Xbm;
using JackAll.Cli.Commands.Xbt;
using JackAll.Cli.Commands.Xref;
using Spectre.Console.Cli;

var app = new CommandApp();
app.Configure(config =>
{
    config.SetApplicationName("jackall-cli");
    // A mistyped flag stops the command instead of falling back to its default, such as writing beside the source.
    config.UseStrictParsing();

    // --- Maintenance -----------------------------------------------------
    config.AddBranch("system", system =>
    {
        system.AddBranch("hash", hash =>
        {
            hash.AddCommand<HashArchiveItemsCommand>("archiveitems")
                .WithDescription(
                    "Rehashes every line of assets/fc2.hashlist in place to HHHHHHHH<TAB>name. Append " +
                    "new entries as a bare name on their own line, then run this to fill in the hash.");
        });
    });

    // --- Test fixtures ----------------------------------------------------
    config.AddBranch("fixtures", fixtures =>
    {
        fixtures.AddCommand<FixturesRestoreCommand>("restore")
            .WithDescription("Restore JackAll's test fixtures from a Steam install and the Nexus downloads manifest.tsv names.")
            .WithExample("fixtures", "restore", @"src\JackAll.Tests\Fixtures", "--game",
                @"C:\Program Files (x86)\Steam\steamapps\common\Far Cry 2", "--mods", @"C:\Downloads\fc2");
        fixtures.AddCommand<FixturesRecordCommand>("record")
            .WithDescription("Write manifest.tsv's line for each new or changed fixture file, finding it in a Steam install.")
            .WithExample("fixtures", "record", @"src\JackAll.Tests\Fixtures", "--game",
                @"C:\Program Files (x86)\Steam\steamapps\common\Far Cry 2");
    });

    // --- Mods -------------------------------------------------------------
    // The headless half of JackAll.App's Mods tab, and the whole surface a mod manager driving
    // JackAll needs. Every one of these takes --json: exactly one object on stdout, progress on
    // stderr, so a caller never has to scrape human-readable text.
    config.AddBranch("mod", mod =>
    {
        mod.AddCommand<ModStatusCommand>("status")
            .WithDescription("Report whether a folder is a Far Cry 2 install and what state its patch archive is in.")
            .WithExample("mod", "status", "--game", @"C:\Games\Far Cry 2", "--json");
        mod.AddCommand<ModInspectCommand>("inspect")
            .WithDescription("Say whether a folder/zip is a mod layer or a legacy full-patch mod, and where its tree starts.")
            .WithExample("mod", "inspect", "coolmod.zip", "--game", @"C:\Games\Far Cry 2");
        mod.AddCommand<ModImportLegacyCommand>("import-legacy")
            .WithDescription("Convert a legacy replacement patch.dat/patch.fat mod into an ordinary layer folder.")
            .WithExample("mod", "import-legacy", "--game", @"C:\Games\Far Cry 2", "--from", "oldmod.zip", "--out", "oldmod");
        mod.AddCommand<ModLintCommand>("lint")
            .WithDescription("Report archetype edits a later entity library overrides, so they change nothing in game.")
            .WithExample("mod", "lint", "--game", @"C:\Games\Far Cry 2", "--layer", "mods\\a");
        mod.AddCommand<ModBuildCommand>("build")
            .WithDescription("Compile the vanilla patch plus the given layers into the game's patch.dat/patch.fat.")
            .WithExample("mod", "build", "--game", @"C:\Games\Far Cry 2", "--layer", "mods\\a", "--layer", "mods\\b");
        mod.AddCommand<ModRestoreCommand>("restore")
            .WithDescription("Put the pristine patch.dat/patch.fat back, undoing every build.")
            .WithExample("mod", "restore", "--game", @"C:\Games\Far Cry 2");
    });

    // --- Legacy mods -----------------------------------------------------
    // Takes a community mod apart into its changes, so features can be documented in legacy/<mod>/
    // and picked into new layers. See .claude/skills/legacy-mod/SKILL.md for the procedure.
    config.AddBranch("legacy", legacy =>
    {
        legacy.AddCommand<LegacyAnalyzeCommand>("analyze")
            .WithDescription("List every change a legacy mod makes to the base game into a work folder.")
            .WithExample("legacy", "analyze", "--game", @"C:\Games\Far Cry 2", "--from", "oldmod.zip", "--work", @"tmp\legacy\oldmod");
        legacy.AddCommand<LegacyChangesCommand>("changes")
            .WithDescription("Query an analysis's changes by address, by feature, or the ones no feature claims.")
            .WithExample("legacy", "changes", "--work", @"tmp\legacy\oldmod", "--group");
        legacy.AddCommand<LegacyCheckCommand>("check")
            .WithDescription("Check that a mod's feature pages claim every change and cover every published claim.")
            .WithExample("legacy", "check", "--mod", @"legacy\oldmod", "--work", @"tmp\legacy\oldmod");
        legacy.AddCommand<LegacyPickCommand>("pick")
            .WithDescription("Build a layer holding only the picked features of an analyzed legacy mod.")
            .WithExample("legacy", "pick", "--game", @"C:\Games\Far Cry 2", "--mod", @"legacy\oldmod", "--work", @"tmp\legacy\oldmod",
                "--feature", "swim-speed", "--out", @"tmp\picked");
    });

    // --- Archives (.fat/.dat) -------------------------------------------
    config.AddBranch("archive", archive =>
    {
        archive.AddCommand<ArchiveExtractCommand>("extract")
            .WithDescription("Extract and decompress a .fat/.dat archive's entries to a folder.")
            .WithExample("archive", "extract", "worlds.fat", "--names");
    });

    // --- .xbt textures ---------------------------------------------------
    config.AddBranch("xbt", xbt =>
    {
        xbt.AddCommand<XbtExtractCommand>("extract")
            .WithDescription("Split an .xbt into its .dds payload and .xml header.")
            .WithExample("xbt", "extract", "texture.xbt");
        xbt.AddCommand<XbtBuildCommand>("build")
            .WithDescription("Reassemble an .xbt from a .dds and its .xml header.")
            .WithExample("xbt", "build", "texture.dds", "texture.xml");
    });

    // --- .mab animation banks ---------------------------------------------
    config.AddBranch("mab", mab =>
    {
        mab.AddCommand<MabFromFc3Command>("from-fc3")
            .WithDescription("Rewrite a Far Cry 3 animation bank's first clip as a Far Cry 2 bank at 30 fps.")
            .WithExample("mab", "from-fc3", "leopard_fulb_sneakcycle_+000fw_nowep.mab", "-o", "sneak.mab");
    });

    // --- .skeleton rigs -----------------------------------------------------
    config.AddBranch("skeleton", skeleton =>
    {
        skeleton.AddCommand<SkeletonFromFc3Command>("from-fc3")
            .WithDescription("Rewrite a Far Cry 3 rig as a Far Cry 2 one, bone for bone.")
            .WithExample("skeleton", "from-fc3", "pelvis_ref.skeleton", "-o", "leopard_ref.skeleton");
    });

    // --- .mft fonts -----------------------------------------------------
    config.AddBranch("mft", mft =>
    {
        mft.AddCommand<MftDecodeCommand>("decode")
            .WithDescription("Decode a Magma font to editable XML.")
            .WithExample("mft", "decode", "farcry2_25.mft");
        mft.AddCommand<MftEncodeCommand>("encode")
            .WithDescription("Build a Magma font back from its XML.")
            .WithExample("mft", "encode", "farcry2_25.xml");
        mft.AddCommand<MftFacesCommand>("faces")
            .WithDescription("List the fonts a TrueType, OpenType or collection file holds.")
            .WithExample("mft", "faces", "Caveat-VariableFont_wght.ttf");
        mft.AddCommand<MftBuildCommand>("build")
            .WithDescription(
                "Draw a font from a TrueType or OpenType file into a mod layer: the .mft and its pages, "
                + "and with --game its font and family in every fonts.mgb and its files in every UI "
                + "dependency list, as fragments.")
            .WithExample("mft", "build", "Caveat-VariableFont_wght.ttf", "--face", "SemiBold", "--size", "40",
                "--out", @"mods\inventory-overhaul\layer", "--game", @"C:\Games\Far Cry 2");
    });

    // --- .fc2model packs -------------------------------------------------
    config.AddBranch("fc2model", pack =>
    {
        pack.AddCommand<Fc2ModelExportCommand>("export")
            .WithDescription("Collect a model and everything it references into a decoded pack.")
            .WithExample("fc2model", "export", "-g", @"C:\Games\Far Cry 2",
                "graphics/weapons/primary/ak47/ak47.xbg");
        pack.AddCommand<Fc2ModelExtractCommand>("extract")
            .WithDescription("Write a pack's edits out as game files, laid out as a mod layer.")
            .WithExample("fc2model", "extract", "ak47.fc2model");
        pack.AddCommand<Fc2ModelInspectCommand>("inspect")
            .WithDescription("List what a pack holds and which of it has been changed.")
            .WithExample("fc2model", "inspect", "ak47.fc2model");
        pack.AddCommand<Fc2ModelAddMaterialCommand>("add-material")
            .WithDescription("Add a material the game does not have, for the mesh to draw with.")
            .WithExample("fc2model", "add-material", "ak47.fc2model", @"graphics\weapons\primary\ak47\ak47_body.xbm",
                "--from", @"GRAPHICS\_MATERIALS\JPCORMIER-M-2007100950589039.xbm", "--name", "AK47_BODY");
        pack.AddCommand<Fc2ModelAssignMaterialCommand>("assign-material")
            .WithDescription("Move the clusters drawing with one of the mesh's materials onto another.")
            .WithExample("fc2model", "assign-material", "ak47.fc2model", "--from", "6", "--to", "7", "--part", "FRAME");
    });

    // --- .xbm materials ---------------------------------------------------
    config.AddBranch("xbm", xbm =>
    {
        xbm.AddCommand<XbmShowCommand>("show")
            .WithDescription("Print a material's shader and properties.")
            .WithExample("xbm", "show", "material.xbm");
        xbm.AddCommand<XbmNewCommand>("new")
            .WithDescription("Write a new material: a copy of another, or an empty one of a shader.")
            .WithExample("xbm", "new", "body.xbm", "--name", "AK47_BODY", "--shader", "Weapon", "-g", @"C:\Games\Far Cry 2");
        xbm.AddCommand<XbmSetCommand>("set")
            .WithDescription("Set or remove a material's properties, checked against its shader.")
            .WithExample("xbm", "set", "body.xbm", "SpecularPower=30", "DiffuseColor1=0.64", "-g", @"C:\Games\Far Cry 2");
        xbm.AddCommand<XbmLintCommand>("lint")
            .WithDescription("Report what a material asks for that the game will not do.")
            .WithExample("xbm", "lint", "body.xbm", "-g", @"C:\Games\Far Cry 2", "--layer", "mylayer");
    });

    // --- compiled RML documents -------------------------------------------
    config.AddBranch("rml", rml =>
    {
        rml.AddCommand<RmlDecodeCommand>("decode")
            .WithDescription("Decode a compiled RML document, such as a <world>.game.xml, to XML.")
            .WithExample("rml", "decode", "world1.game.xml", "--element", "Environment");
        rml.AddCommand<RmlEncodeCommand>("encode")
            .WithDescription("Recompile decoded XML back into an RML document.")
            .WithExample("rml", "encode", "world1.decoded.xml");
        rml.AddCommand<RmlFragmentsCommand>("fragments")
            .WithDescription(
                "Write the strings an edited string table changes against --base as the "
                + "oasisstrings.fragment.xml a mod stages, instead of the whole 946 KB table.")
            .WithExample("rml", "fragments", "oasisstrings.rml", "--base", "vanilla.rml");
    });

    // --- compiled shaders ------------------------------------------------
    config.AddBranch("shader", shader =>
    {
        shader.AddCommand<ShaderExtractCommand>("extract")
            .WithDescription("Split a .pso/.vso into its Direct3D bytecode and .xml binding table.")
            .WithExample("shader", "extract", "shadernumber_3ffcc3dd.pso");
        shader.AddCommand<ShaderBuildCommand>("build")
            .WithDescription("Reassemble a shader object from bytecode and its .xml binding table.")
            .WithExample("shader", "build", "shadernumber_3ffcc3dd.bin");
        shader.AddCommand<ShaderIndexCommand>("index")
            .WithDescription("Resolve a shader permutation to the object files it loads.")
            .WithExample("shader", "index", "engine/shaders/obj", "--shader", "celestialbody");
        shader.AddCommand<ShaderLabelCommand>("label")
            .WithDescription("Label every D3D9 shader object by what it draws, its passes, and the quality presets that draw it.")
            .WithExample("shader", "label", "--game", @"C:\Games\Far Cry 2", "-o", "fc2.shaderlabels.tsv");
    });

    // --- .xbg meshes -----------------------------------------------------
    config.AddBranch("xbg", xbg =>
    {
        xbg.AddCommand<XbgExportCommand>("export")
            .WithDescription("Convert an .xbg's geometry to a Wavefront .obj.")
            .WithExample("xbg", "export", "mesh.xbg");
        xbg.AddCommand<XbgFromFc3Command>("from-fc3")
            .WithDescription("Rewrite a Far Cry 3 mesh as a Far Cry 2 one, its materials pointed at Far Cry 2 .xbm paths.")
            .WithExample("xbg", "from-fc3", "rdog_01.xbg", "-o", "hyena.xbg", "--material", @"graphics\_materials\hyena.xbm");
    });

    // --- .sbao audio -----------------------------------------------------
    config.AddBranch("sbao", sbao =>
    {
        sbao.AddCommand<SbaoExtractCommand>("extract")
            .WithDescription("Split an .sbao into its .ogg stream and .sbaoheader.")
            .WithExample("sbao", "extract", "music.sbao");
        sbao.AddCommand<SbaoBuildCommand>("build")
            .WithDescription("Reassemble an .sbao from a .ogg and its .sbaoheader.")
            .WithExample("sbao", "build", "music.ogg", "music.sbaoheader");
    });

    // --- .spk sound banks --------------------------------------------------
    config.AddBranch("spk", spk =>
    {
        spk.AddCommand<SpkListCommand>("list")
            .WithDescription("List an .spk bank's records - id, type, and a decoded summary.")
            .WithExample("spk", "list", "004e1c52.spk");
        spk.AddCommand<SpkExtractCommand>("extract")
            .WithDescription("Extract one record's audio (Ogg Vorbis or IMA-ADPCM, detected automatically) as .ogg/.wav.")
            .WithExample("spk", "extract", "004e1c52.spk", "0x004e1c50");
        spk.AddCommand<SpkImportCommand>("import")
            .WithDescription("Replace one record's audio with an already-encoded .ogg/.wav file.")
            .WithExample("spk", "import", "004e1c52.spk", "0x004e1c50", "replacement.wav");
        spk.AddCommand<SpkDecodeCommand>("decode")
            .WithDescription("Write a bank as editable XML, its audio beside it.")
            .WithExample("spk", "decode", "00448bd2.spk", "-o", "00448bd2");
        spk.AddCommand<SpkEncodeCommand>("encode")
            .WithDescription("Check and build an XML document back into an .spk bank.")
            .WithExample("spk", "encode", "00448bd2/00448bd2.xml", "-o", "00448bd2.spk");
        spk.AddCommand<SpkVerifyCommand>("verify")
            .WithDescription("Check that a bank survives decode and encode byte for byte.")
            .WithExample("spk", "verify", "00448bd2.spk");
        spk.AddCommand<SpkNewCommand>("new")
            .WithDescription("Scaffold a bank's XML: an event playing one clip, or a random pick of several.")
            .WithExample("spk", "new", "0x00fc0200", "shot_a.wav", "shot_b.wav", "--rolloff", "0x00442c37");
        spk.AddCommand<SpkFromFc3Command>("from-fc3")
            .WithDescription("Write a Far Cry 3 bank's samples, or one random container's, as .wav files.")
            .WithExample("spk", "from-fc3", "0016dcc3.spk", "--container", "0x001a42a1", "-o", "snarls");
        spk.AddCommand<SpkLabelCommand>("label")
            .WithDescription("Label every retail .spk by where its sounds are used: a category, a detail, and the files naming it.")
            .WithExample("spk", "label", "--game", @"C:\Games\Far Cry 2", "-o", "fc2.soundlabels.tsv");
    });

    // --- .hkx Havok physics ------------------------------------------------
    config.AddBranch("hkx", hkx =>
    {
        hkx.AddCommand<HkxVerifyCommand>("verify")
            .WithDescription("Check that .hkx files survive parse and write byte for byte.")
            .WithExample("hkx", "verify", "bigtruck.hkx");
        hkx.AddCommand<HkxDumpCommand>("dump")
            .WithDescription("Print an .hkx's objects and their members by name.")
            .WithExample("hkx", "dump", "bigtruck.hkx", "-o", "bigtruck.txt");
        hkx.AddCommand<HkxFromFc3Command>("from-fc3")
            .WithDescription("Rewrite a Far Cry 3 .hkx, such as an animal's ragdoll, as a Far Cry 2 one, filling what it lacks from a Far Cry 2 file of the same kind.")
            .WithExample("hkx", "from-fc3", "rdog_01_ragdoll.hkx", "--template", "goat_ragdoll.hkx", "-o", "hyena_ragdoll.hkx");
        hkx.AddCommand<HkxDecodeCommand>("decode")
            .WithDescription("Write an .hkx as editable XML: every object by number, every saved member by path.")
            .WithExample("hkx", "decode", "chairbar01.hkx", "-o", "chairbar01.xml");
        hkx.AddCommand<HkxEncodeCommand>("encode")
            .WithDescription("Build XML from hkx decode back into an .hkx, refreshing its caches against --original and checking it.")
            .WithExample("hkx", "encode", "chairbar01.xml", "--original", "chairbar01.hkx", "-o", "layer\\chairbar01.hkx");
        hkx.AddCommand<HkxTreeCommand>("tree")
            .WithDescription("Print an .hkx's bodies, shapes and constraints as a tree, numbered as the edit commands name them.")
            .WithExample("hkx", "tree", "chairbar01.hkx");
        hkx.AddCommand<HkxCheckCommand>("check")
            .WithDescription("Report what would break .hkx files in game: body order, stale caches, MOPPs that lost a shape.")
            .WithExample("hkx", "check", "chairbar01.hkx");
        hkx.AddCommand<HkxRefreshCommand>("refresh")
            .WithDescription("Bring an edited .hkx's MOPP code, cached bounds and radii in line with its shapes.")
            .WithExample("hkx", "refresh", "chairbar01.hkx", "--original", "retail\\chairbar01.hkx");
        hkx.AddCommand<HkxMoveCommand>("move")
            .WithDescription("Move a collision shape in the model, refreshing the caches the move leaves stale.")
            .WithExample("hkx", "move", "chairbar01.hkx", "#7", "--by", "0,0,0.2");
        hkx.AddCommand<HkxTurnCommand>("turn")
            .WithDescription("Turn a collision shape about a model axis through where it sits, refreshing the caches the turn leaves stale.")
            .WithExample("hkx", "turn", "chairbar01.hkx", "#7", "--degrees", "30");
        hkx.AddCommand<HkxResizeCommand>("resize")
            .WithDescription("Resize a collision box about its centre or by moving one face, refreshing the caches the change leaves stale.")
            .WithExample("hkx", "resize", "chairbar01.hkx", "#7", "--face", "+z", "--by", "0.1");
        hkx.AddCommand<HkxAddBoxCommand>("add-box")
            .WithDescription("Add a collision box to the list or extended mesh group holding <shape>, with that shape's material and collision filter.")
            .WithExample("hkx", "add-box", "chairbar01.hkx", "#7", "--size", "0.5,0.5,0.1", "--at", "0,0,1.2");
        hkx.AddCommand<HkxRemoveCommand>("remove")
            .WithDescription("Take a collision shape out of its list or extended mesh group, refreshing the caches that leaves stale.")
            .WithExample("hkx", "remove", "chairbar01.hkx", "#7");
    });

    // --- .ai.rml brain workspaces ----------------------------------------
    config.AddBranch("ai", ai =>
    {
        ai.AddCommand<AiUnpackCommand>("unpack")
            .WithDescription("Split a brain workspace into its BlackBox.AI source and a dump of the compiled repository.")
            .WithExample("ai", "unpack", "mercbrain.ai.rml");
        ai.AddCommand<AiPackCommand>("pack")
            .WithDescription("Compile a BlackBox.AI source into a brain workspace.")
            .WithExample("ai", "pack", "mercbrain.source.xml");
        ai.AddCommand<AiVerifyCommand>("verify")
            .WithDescription("Recompile brain workspaces from their source and compare with the shipped compiled half.")
            .WithExample("ai", "verify", "mercbrain.ai.rml");
        ai.AddCommand<AiLintCommand>("lint")
            .WithDescription("List the parameters a brain sets that their task class never reads.")
            .WithExample("ai", "lint", "mercbrain.ai.rml");
        ai.AddCommand<AiFragmentsCommand>("fragments")
            .WithDescription(
                "Write a brain, or the source it is compiled from, out as per-instance fragments a mod can "
                + "stage, keeping only those that differ from --base.")
            .WithExample("ai", "fragments", "mercbrain.source.xml", "--base", "vanilla\\mercbrain.ai.rml", "--out", "layer\\mercbrain.ai.rml");
    });

    // --- .fcb object trees ----------------------------------------------
    config.AddBranch("fcb", fcb =>
    {
        fcb.AddCommand<FcbDecodeCommand>("decode")
            .WithDescription("Decode an .fcb to XML.")
            .WithExample("fcb", "decode", "entitylibrary.fcb");
        fcb.AddCommand<FcbEncodeCommand>("encode")
            .WithDescription("Re-encode XML back into an .fcb.")
            .WithExample("fcb", "encode", "entitylibrary.xml");
    });

    // --- .sav savegames ---------------------------------------------------
    config.AddBranch("sav", sav =>
    {
        sav.AddCommand<SavListCommand>("list")
            .WithDescription("List the player's saves.")
            .WithExample("sav", "list");
        sav.AddCommand<SavCleanCommand>("clean")
            .WithDescription(
                "Copy a save with its persisted entities dropped, so entities respawn from the current " +
                "entity library and a mod installed after the save was made takes effect.")
            .WithExample("sav", "clean", "759340844606.sav");
    });

    // --- .mgb Magma UI packages -----------------------------------------
    config.AddBranch("mgb", mgb =>
    {
        mgb.AddCommand<MgbDecodeCommand>("decode")
            .WithDescription("Decode a binary .mgb (Magma UI package) to editable XML.")
            .WithExample("mgb", "decode", "options.mgb");
        mgb.AddCommand<MgbEncodeCommand>("encode")
            .WithDescription("Build an XML document back into a binary .mgb.")
            .WithExample("mgb", "encode", "options.xml");
        mgb.AddCommand<MgbVerifyCommand>("verify")
            .WithDescription("Check that a .mgb, or the XML it is built from, references only names it declares.")
            .WithExample("mgb", "verify", "fcse.mgb.xml", "--page", "FCSE_PAGE");
        mgb.AddCommand<MgbFragmentsCommand>("fragments")
            .WithDescription(
                "Write a .mgb, or the XML it is built from, out as per-area fragments a mod can stage, "
                + "keeping only those that differ from --base.")
            .WithExample("mgb", "fragments", "hud.xml", "--base", "vanilla\\hud.mgb", "--out", "layer\\hud.mgb");
    });

    // --- Domino mission scripts ------------------------------------------
    config.AddBranch("domino", domino =>
    {
        domino.AddCommand<DominoCheckCommand>("check")
            .WithDescription(
                "Check Domino user graphs for what would break in game: the reconstruction proved against "
                + "each graph's debug twin, the writer's round trip, and the lint rules.")
            .WithExample("domino", "check", @"extracted\domino\user", "--summary");
    });

    // --- AI navigation mesh ----------------------------------------------
    config.AddBranch("navmesh", navmesh =>
    {
        navmesh.AddCommand<NavMeshBuildCommand>("build")
            .WithDescription(
                "Generate a level's navmesh from its terrain and the colliding entities placed on it, and "
                + "mark its sectors HasNavMesh in the world's sectorsdep.fcb so the game loads it.")
            .WithExample("navmesh", "build", @"mods\DevTools\layer\mods", "--level", "testrange");
    });

    // --- New worlds ------------------------------------------------------
    config.AddBranch("world", world =>
    {
        world.AddCommand<WorldNewCommand>("new")
            .WithDescription(
                "Write a new world's files, made from tmpla, the editor's flat template, into a layer: "
                + "everything but what world pack builds from the content.")
            .WithExample("world", "new", "testrange", "--game", @"C:\Games\Far Cry 2", "--out", @"tmp\testrange");
        world.AddCommand<WorldPackCommand>("pack")
            .WithDescription(
                "Write a mod in the form it ships: each new world it creates built from its fragments into "
                + "worldsectors, an entity library, sector flags and a navmesh; everything else copied.")
            .WithExample("world", "pack", "workspace", "--game", @"C:\Games\Far Cry 2", "--out", @"tmp\packed");
    });

    // --- depload.dat dependency index ------------------------------------
    config.AddBranch("depload", depload =>
    {
        depload.AddCommand<DepLoadDecodeCommand>("decode")
            .WithDescription("Decode a depload.dat dependency index to editable XML.")
            .WithExample("depload", "decode", "world1_depload.dat");
        depload.AddCommand<DepLoadEncodeCommand>("encode")
            .WithDescription("Build an XML document back into a binary depload.dat.")
            .WithExample("depload", "encode", "world1_depload.xml");
        depload.AddCommand<DepLoadAddCommand>("add")
            .WithDescription(
                "Register a resource as a dependency of another - how a mod declares content at a "
                + "path the game never shipped, so the engine will load it. For an animation clip "
                + "the parent is the package the weapon's sPartName names.")
            .WithExample("depload", "add", "world1_depload.dat", "--parent", "dragunov",
                "--child", @"graphics\characters\_common\animations\weapons\special\x.mab");
        depload.AddCommand<DepLoadValidateCommand>("validate")
            .WithDescription("Check a depload.dat's sort order and index ceilings, and that it reads back to itself.")
            .WithExample("depload", "validate", "world1_depload.dat");
    });

    // --- MOVE animation graphs ------------------------------------------
    config.AddBranch("move", move =>
    {
        move.AddCommand<MoveDecodeCommand>("decode")
            .WithDescription("Decode a MOVE animation graph (movemgr.bin) to editable XML.")
            .WithExample("move", "decode", "movemgr.bin", "--names", "movemgrnamed.bin");
        move.AddCommand<MoveEncodeCommand>("encode")
            .WithDescription("Build an XML document back into a binary MOVE graph.")
            .WithExample("move", "encode", "movemgr.xml");
        move.AddCommand<MoveVerifyCommand>("verify")
            .WithDescription("Check that a MOVE graph, or the XML it is built from, reads back to itself.")
            .WithExample("move", "verify", "dlc1.bin");
        move.AddCommand<MoveClipsCommand>("clips")
            .WithDescription(
                "List the animation clips an EquippedWeapon index plays, flagging the ones another "
                + "weapon plays too. Omit --weapon for a census of every index.")
            .WithExample("move", "clips", "movemgr.bin", "--weapon", "39");
        move.AddCommand<MoveValidateCommand>("validate")
            .WithDescription("Report clip references that no known game path hashes to.")
            .WithExample("move", "validate", "movemgr.bin");
        move.AddCommand<MoveRepointCommand>("repoint")
            .WithDescription(
                "Retarget the clips one weapon plays, from a map of old to new game paths. Only "
                + "sites that weapon governs are rewritten; shared sites are reported, not touched.")
            .WithExample("move", "repoint", "movemgr.bin", "out.bin", "--weapon", "39", "--map", "vss.tsv");
        move.AddCommand<MoveCloneCommand>("clone")
            .WithDescription(
                "Give a new EquippedWeapon index a copy of every branch a donor index has. The copies "
                + "play the donor's clips until they are repointed.")
            .WithExample("move", "clone", "movemgr.bin", "out.bin", "--from", "9", "--to", "44");
        move.AddCommand<MoveCloneChannelCommand>("clone-channel")
            .WithDescription(
                "Give a new value of an enum channel, such as AnimalSpecies (27), a copy of every branch a donor "
                + "value has, playing the clips a map names.")
            .WithExample("move", "clone-channel", "movemgr.bin", "out.bin", "--channel", "27", "--from", "4", "--to", "7", "--map", "hyena.tsv");
        move.AddCommand<MoveFragmentsCommand>("fragments")
            .WithDescription(
                "Write a MOVE graph out as per-state fragments a mod can stage, keeping only the "
                + "states that differ from --base. Turns a 1.8 MB whole-file override into a diff.")
            .WithExample("move", "fragments", "movemgr.bin", "--base", "vanilla.bin", "--out", "layer");
        move.AddCommand<MoveAssembleCommand>("assemble")
            .WithDescription(
                "Splice a directory of per-state fragments back into a MOVE graph. Pass --expect to "
                + "check the result against the binary the fragments came from.")
            .WithExample("move", "assemble", "vanilla.bin", "layer", "--expect", "modded.bin");
        move.AddCommand<MoveNamesCommand>("names")
            .WithDescription(
                "Recover the names behind a graph's hashes from its *named.bin twin, by hashing the "
                + "twin's strings and keeping the ones the loadable graph keys on.")
            .WithExample("move", "names", "movemgrnamed.bin", "dlc1named.bin", "--out", "fc2.movenames.tsv");
        move.AddCommand<MoveHashCommand>("hash")
            .WithDescription("Print the CPathID a game path hashes to.")
            .WithExample("move", "hash", @"graphics\characters\clip.mab");
    });

    // --- Hash reference graph --------------------------------------------
    // The headless half of the app's Xrefs panel. `build` is also the only way to see what the
    // index actually costs - counts, timing, and how many file references resolve to a real entry.
    config.AddBranch("xref", xref =>
    {
        xref.AddCommand<XrefBuildCommand>("build")
            .WithDescription("Index every hash reference in the game's archives, beside the install.")
            .WithExample("xref", "build", "--game", @"C:\Games\Far Cry 2");
        xref.AddCommand<XrefToCommand>("to")
            .WithDescription("List everything that references a path or hash.")
            .WithExample("xref", "to", @"graphics\weapons\primary\ak47\ak47_state01_m.xbt", "--game", @"C:\Games\Far Cry 2");
        xref.AddCommand<XrefFromCommand>("from")
            .WithDescription("List everything a file references.")
            .WithExample("xref", "from", @"graphics\_materials\sdore2-m-2008050631030648.xbm", "--game", @"C:\Games\Far Cry 2");
        xref.AddCommand<XrefReachCommand>("reach")
            .WithDescription("Classify every file as used / used-sp-only / used-mp-only / unused / unknown by reachability from engine roots.")
            .WithExample("xref", "reach", "--game", @"C:\Games\Far Cry 2", "--build", "--out", "fc2.reach.tsv");
    });
});

return app.Run(args);
