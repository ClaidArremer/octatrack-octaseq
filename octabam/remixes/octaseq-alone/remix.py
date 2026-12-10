"""octaseq-alone: OCTASEQ on the stock Octatrack: TRACK + SRC opens it; FUNC + AMP the arp and keyboard; PROB on AMP's F; TEMP SAVE."""

from remix.schema import Evidence, Level, Remix
from remix import stock

REMIX = Remix(
    name="octaseq-alone",
    family="mods", evidence=(Evidence(Level.EMULATOR),),
    doc="OCTASEQ on the stock Octatrack: TRACK + SRC opens it; FUNC + AMP the arp and keyboard; PROB on AMP's F; TEMP SAVE.",
    modules=("OCTASEQ", "SCALES", "STORE", "FRAME GUARD",
             *stock.EFFECTS),
    fallback="NONE",
)
