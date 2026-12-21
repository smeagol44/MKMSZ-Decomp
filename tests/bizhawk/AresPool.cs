// Optional cold-boot smoke test against the BizHawk 2.11.1 Ares64 core.
// This is a headless adapter, not the EmuHawk GUI. See omega11-bizhawk.md.
using System;
using System.IO;
using System.Security.Cryptography;
using BizHawk.Client.Common;
using BizHawk.Emulation.Common;
using BizHawk.Emulation.Cores;
using BizHawk.Emulation.Cores.Consoles.Nintendo.Ares64;

class Cartridge : IRomAsset
{
    public byte[] RomData { get; set; }
    public byte[] FileData { get { return RomData; } }
    public GameInfo Game { get; set; }
    public string Extension { get { return ".z64"; } }
    public string RomPath { get; set; }
}

class AresPool
{
    static MemoryDomain ram;
    static int frame, resumes, inventories, combo, released, both, gaps;
    static int lastMode, lastScheduler, lastDepth;
    static bool sawInventory, sawRejoin;

    public static int Read16(int p) { return ram.PeekUshort(p, true); }
    public static long Read32(int p) { return ram.PeekUint(p, true); }
    public static int Counter() { return frame; }
    public static void Log(string line)
    {
        Console.WriteLine(line);
        if (line.Contains("INVENTORY") && line.Contains("A1 F17 D47 S47")) sawInventory = true;
        if (sawInventory && line.Contains("LINKED") && line.Contains("A47 F18 D0 S0")) sawRejoin = true;
    }

    static void Observe()
    {
        int mode = Read16(0x2ECE18), sched = Read16(0x2ECE2C);
        int depth = (int)(Read32(0xC11D4) - 0x800C1310) / 2;
        if (mode == 2 && sched == 1)
        {
            if (lastMode != 2 || lastScheduler != 1) resumes++;
            if (lastDepth == 0 && depth == 1 && Read16(0xC1310) == 40) combo++;
            if (lastDepth == 0 && depth == 1 && Read16(0xC1310) == 11) released++;
            if (lastDepth == 0 && depth == 2 && Read16(0xC1310) == 40 && Read16(0xC1312) == 11) both++;
        }
        if (mode == 0x16 && lastMode != 0x16) inventories++;
        if ((mode == 2 || mode == 0x1B) && Read32(0x111FC0) != 0) gaps++;
        lastMode = mode;
        lastScheduler = sched;
        lastDepth = depth;
    }

    static void Main(string[] args)
    {
        var p = new CoreLoadParameters<Ares64.Ares64Settings, Ares64.Ares64SyncSettings> {
            Game = new GameInfo(), Comm = new CoreComm(null, null, null, 0, null)
        };
        byte[] rom = File.ReadAllBytes(args[0]);
        string hash;
        using (var sha = SHA1.Create()) hash = BitConverter.ToString(sha.ComputeHash(rom)).Replace("-", "");
        if (hash != "EF3DF4E1496260D44C44AB7DD145751141F11C60") throw new Exception("Wrong game");
        p.Roms.Add(new Cartridge { RomData = rom, RomPath = args[0], Game = p.Game });
        using (var core = new Ares64(p))
        using (var lua = new NLua.Lua())
        {
            ram = core.ServiceProvider.GetService<IMemoryDomains>().MainMemory;
            var input = new SimpleController(core.ControllerDefinition);
            foreach (string fn in new[] { "Read16", "Read32", "Counter", "Log" })
                lua.RegisterFunction(fn, null, typeof(AresPool).GetMethod(fn));
            lua["hash"] = hash;
            lua["domain"] = ram.Name;
            lua["script"] = Path.GetFullPath(args[1]);
            lua.DoString(@"
                gameinfo = {getromhash=function() return hash end}
                gui = {text=function(x,y,text) assert(type(text)=='string') end}
                mainmemory = {getname=function() return domain end, read_u16_be=Read16, read_u32_be=Read32}
                console = {log=Log}
                event = {onloadstate=function(f) loadstate=f end}
                emu = {framecount=Counter,frameadvance=coroutine.yield}
                watch = coroutine.wrap(assert(loadfile(script)))");
            Action<int, string> run = (count, buttons) => {
                input.Clear();
                foreach (string button in buttons.Split('+'))
                    if (button.Length > 0) input["P1 " + button] = true;
                for (int k = 0; k < count; k++)
                {
                    core.FrameAdvance(input, false, false);
                    frame++;
                    lua.DoString("watch()");
                    if (frame > 2068) Observe();
                }
            };
            // ZVRKDM, cold boot with default settings. Durations in FrameAdvance calls.
            run(1000, ""); run(6, "DPad D"); run(10, ""); run(6, "A"); run(50, "");
            Action<string> tap = b => { run(4, b); run(4, ""); };
            for (int i = 0; i < 3; i++) tap("DPad D");
            run(4, "A"); run(16, "");
            foreach (int n in new[] { -1, -6, -10, 4, -2, 4 })
            {
                if (n != -1) tap("DPad R");
                for (int j = 0; j < Math.Abs(n); j++) tap(n < 0 ? "C Left" : "C Right");
            }
            tap("DPad D");
            for (int i = 0; i < 7; i++) { run(4, "A"); run(i < 2 ? 40 : 116, ""); }
            if (frame != 2068 || Read32(0x9A910) != 2 || Read16(0x2ECE18) != 2)
                throw new Exception("Cold Water route diverged");
            if (args.Length == 2)
            {
                run(110, ""); run(8, "Z"); run(24, ""); run(8, "Z"); run(40, "");
                if (!sawInventory || !sawRejoin) throw new Exception("Missing split or rejoin");
                Console.WriteLine("PASS: Water roster and rejoin");
                return;
            }
            if (args[2] != "--sweep") throw new Exception("Expected --sweep");
            for (int gap = 9; gap <= 12; gap++)
            for (int hold = 10; hold <= 15; hold++)
            for (int overlap = 1; overlap <= 4; overlap++)
            {
                run(gap, ""); run(6, "Start"); run(25, ""); run(hold, "Start");
                run(overlap, "Start+Z"); run(16, "Z"); run(14, "");
            }
            Console.WriteLine("frames={0} resumes={1} inventories={2} Z={3} release={4} both={5} savedDuringPlayOrPause={6}",
                frame, resumes, inventories, combo, released, both, gaps);
        }
    }
}
