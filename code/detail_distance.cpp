// Author: Nermor - excerpt from the port: from where on the game uses the simple version of its city.
// For reading only, it needs the port's runtime. rc::ld32 and rc::st32 read and write the game's memory.

// The city is made of blocks: detailed ones of 60 m, loaded while they are within 120 m of the player, and everything
// farther away in blocks of 500 m whose buildings are merged and simple. 0x00fc445c holds the distance of each kind.
// Setting detail_distance (metres, 30 to 120, 120 is the game's own): from where on the simple ones do.
void limitDetailDistance()
{
    static const x86::reg32 Distances = 0xfc445c, Detailed = Distances + 4;
    const int metres = std::min(120, std::max(30, pf::Config::getInt("detail_distance", 60)));
    const x86::reg32 bits = rc::ld32(Detailed);
    float own;
    memcpy(&own, &bits, 4);
    if (own != 120.0f)
    {
        pf::logError("detail distance: %.1f where 120 was expected, left alone", double(own));
        return;
    }
    const float wanted = float(metres);
    x86::reg32 to;
    memcpy(&to, &wanted, 4);
    rc::st32(Detailed, to);
    pf::logInfo("detail distance: city blocks in full detail within %d m (the game's own: 120)", metres);
}
