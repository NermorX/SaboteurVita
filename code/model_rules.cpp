// Author: Nermor - excerpt from the port: how far models of The Saboteur are drawn.
// For reading only, it needs the port's runtime. rc::ld32 and rc::st32 read and write the game's memory, sub_<address>
// is a function of the game. See docs/findings.md for what the fields mean.

// 0x006394d0, __thiscall of a model that was just loaded: how far it is drawn, from ModelInfo.txt or by its radius. The
// view is five slices deep (10, 30, 80, 100, 500 m in the usual set). Model + 0x9c holds a bit for each: 0-4 shadows, 5-9
// depth pass, 10-14 drawn. + 0xa4 is where the simple mesh takes over, + 0xa8 and + 0xac end small models and shadows.
// After the game's own rules these make it cheaper: setting model_detail (off, low, lowest), and model_lod, the metres
// after which models that have a simple mesh use it (0: the game's own).
bool native_modelRules(x86::CPU& cpu)
{
    static const char* const Names[] = { "low", "lowest", "off" };
    static const int detail = pf::Config::getChoice("model_detail", Names, 3, 0);
    static const int lod = std::max(0, pf::Config::getInt("model_lod", 25));
    static std::atomic<x86::CPU*> s_inside[16];
    static std::atomic<uint32_t> s_models{0}, s_trimmed{0}, s_simple{0};
    if (detail == 2 && lod == 0)
        return false;
    std::atomic<x86::CPU*>* mine = nullptr;
    for (std::atomic<x86::CPU*>& slot : s_inside)
        if (slot.load() == &cpu)
            return false;       // the call below
    for (std::atomic<x86::CPU*>& slot : s_inside)
    {
        x86::CPU* none = nullptr;
        if (slot.compare_exchange_strong(none, &cpu))
        {
            mine = &slot;
            break;
        }
    }
    if (!mine)
        return false;
    const x86::reg32 model = cpu.ecx;
    sub_6394d0(g_app, cpu);
    if (cpu.terminate)
    {
        mine->store(nullptr);
        return true;
    }
    const auto number = [](x86::reg32 at) { const x86::reg32 bits = rc::ld32(at); float v; memcpy(&v, &bits, 4); return v; };
    const auto put = [](x86::reg32 at, float v) { x86::reg32 bits; memcpy(&bits, &v, 4); rc::st32(at, bits); };
    const float radius = number(model + 0x58);
    if (detail != 2 && radius > 0.0f)
    {
        const bool lowest = detail == 1;
        const x86::reg32 rules = rc::ld32(model + 0x9c);
        const x86::reg32 drawn = (rules >> 10) & 31;
        // What the game gives a model of this size that ModelInfo.txt does not name. One that is drawn farther is meant to be.
        const x86::reg32 usual = radius < 0.3f ? 3 : radius < 0.6f ? 7 : radius < 4.0f ? 15 : 31;
        x86::reg32 draw = radius < 0.6f ? 3 : radius < 1.5f ? 7 : radius < 4.0f && lowest ? 7 : 31;
        if (drawn & ~usual)
            draw = 31;
        const x86::reg32 shadow = radius < 0.6f ? 0 : radius < 1.5f ? 1 : radius < 4.0f ? (lowest ? 1 : 3) : (lowest ? 3 : 7);
        const x86::reg32 now = rules & (0xffff8000u | draw << 10 | 31u << 5 | shadow);
        rc::st32(model + 0x9c, now);
        if (now != rules)
            s_trimmed.fetch_add(1);
        if (radius < 1.5f && draw != 31)
            put(model + 0xa8, number(model + 0xa8) * (lowest ? 0.5f : 0.7f));
        if (radius < 5.0f)
            put(model + 0xac, number(model + 0xac) * (lowest ? 0.4f : 0.6f));
    }
    if (lod > 0 && number(model + 0xa4) > float(lod))
    {
        const x86::reg32 eax = cpu.eax, ecx = cpu.ecx, edx = cpu.edx, esp = cpu.esp;
        cpu.esp = esp - 4;
        cpu.ecx = model + 0x88;
        sub_4604a0(g_app, cpu);
        const x86::reg32 mesh = cpu.eax;
        cpu.eax = eax;
        cpu.ecx = ecx;
        cpu.edx = edx;
        cpu.esp = esp;
        if (!cpu.terminate && mesh && rc::ld16(mesh + 0x1a) > 0)
        {
            put(model + 0xa4, float(lod));
            s_simple.fetch_add(1);
        }
    }
    mine->store(nullptr);
    const uint32_t models = s_models.fetch_add(1) + 1;
    if (models == 1 || models % 500 == 0)
        pf::logInfo("model rules: %u models, %u drawn or shadowed less far, %u with a simple mesh after %d m",
                    unsigned(models), unsigned(s_trimmed.load()), unsigned(s_simple.load()), lod);
    return true;
}
