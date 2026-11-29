## Protected-mode DOS programming notes

### Memory

* Specifics of memory model depend on DOS extender used; here I'm using DOS32A (replacement for DOS/4GW)
which utilizes a flat memory model where first 1 MB of virtual memory is mapped to low physical memory,
and all selectors reference it (no need to ever change segment registers).
* This means for example that video memory can be accessed directly under address A0000 cast from an int, etc.
* Other extenders use different models, for example CWSDPMI (used by DJGPP) does not map virtual
address zero so trying to dereference NULL throws an exception (under DOS/4GW it's legal, although DOS32A
does have an option to protect first 16 bytes); so level of "protection" can vary; search for "fat DS hack"
for some fun reading where this leads.
* Sometimes it's necessary to allocate DOS memory (for DMA or some DOS calls) and this can be done
via DPMI interrupt call, returning segment and offset we can just convert to linear and access that way.
* C library memory functions work just like on modern OSes so there's no need to track near or far
pointers or anything like that, can fread directly into any memory etc. (boooring!)
* ...or so I thought until I started looking into efficient memory usage: turns out on a DOS machine
with 2 MB of RAM, 384k upper memory is usually lost (unless the motherboard supports remapping
and shadowing is disabled, i.e. properly tweaked BIOS), and if user is running EMM386 (DOSBox default!)
that eats up ~250k of extended memory... so you end up with only ~1.3 MB usable, with
~750k of that being extended (allocated using malloc()) and ~550k of low DOS memory
(allocated using DPMI call); so one needs to mix these to utilize available memory well.
* And then there's malloc()... it's supposed to allocate extended memory only but
it appears to sometimes (but not reliably) allocate DOS memory as well (?). Watcom must use
some internal heap, workings of which are beyond me, so I wrote my own allocator that
allocates extended memory first, then DOS memory, using DPMI calls. Game's memory
footprint is constant after all assets are loaded anyway, and DPMI server frees all memory
on exit. DOS32A's allocator also doesn't force page boundary for allocations, and leaks very
little for headers. 

### Interrupts

* Interrupt vectors are stored separately for real mode and protected mode so an interrupt handler needs
to be installed in both to make sure it can get triggered from both real and protected mode.
* When using Watcom's built-in interrupt handler functions, it will automatically register a real-mode
interrupt proxy which will call our protected mode implementation (as long as it's in the "pass up"
range).
* DOS extender will also automatically proxy calls to common interrupts so there's no need to
manually switch to real mode to call DOS.
* Avoiding switching between real mode and protected mode is a major performance consideration.

### EGA/VGA

* In protected mode EGA hardware functions exactly the same as in real mode - we still need to access
video memory directly, perform OUTs to manage registers etc. But it all works just the same.
* Here I'm using 640x350 16-color mode, providing two pages for double-buffering. On each
frame the background behind drawn sprites is restored, before they are drawn again in their new
positions and display page flipped. Sadly there is not much video memory left for background storage
so I had to use system memory.
* This mode runs at 70 Hz which requires a 486 and a decent graphics card to achieve; I separated
display timing from game logic so on slower machines visible FPS will be lower, but logic
will always run at 70.
* Pixels in 640x350 are heavily elongated (4:3 visible aspect ratio) and the game could technically
run in 640x400 VGA mode with square pixels, but that aspect ratio is part of the charm.
* System memory can be accessed 32 bits at the time (when aligned properly), but access width to
video memory depends on the video card: 8-bit ISA, 16-bit ISA, 32-bit VLB or PCI... I decided
not to worry about this too much and almost all drawing works on bytes. In planar mode
one byte is already 8 pixels wide, so wider access would require aligning everything drawn to 16 or
32 pixel grid...
* Transparency is achieved in software by OR'ing and AND'ing existing video memory with sprite
mask and data, no EGA/VGA hardware used (I'd think OUTs would eat up all time savings).
* Main difficulty when drawing sprites in planar mode is that one needs to shift bits when drawing
a sprite outside of 8 pixel grid; to circumvent that I pregenerate all sprite frames shifted
1-7 bits and draw whichever is required rather than shift on the fly.

### AdLib/OPL

* We're using IMF file format for music and sound effects, relying on the fact that when
running on an OPL3 card (SoundBlaster Pro 2+) we effectively have two OPL2 chips: one for music,
one for sound effects. If we only have OPL2 available, sound effects fall back to single-
channel instruments.

### Assembly

* Watcom's assembly support is a little underwhelming. Using in-line assembly has quirks like
breaking compiler's line numbering (errors in the file get reported with wrong line numbers) and to
utilize it fully one needs to use #pragma aux to give compiler instructions for register allocation,
which looks very much out of place.
* In the end I decided to move out all assembly into a standalone .asm file. That also has its quirks
like no support for procedure-local labels (!!!), but it does have a lot of convenience features
for macros, declaring locals or parameters.
* Watcom has its own special watcall calling convention, where first four parameters to a procedure
are passed in registers, and only additional ones pushed onto stack. This can result in performance
improvement on machines without cache (top of stack is usually always in cache) but real-world results
vary as calling code often needs to push onto stack to preserve registers used.
* 386 assembly is a welcome upgrade from 286, no more single bit shifts (yay!). And no need to touch
segment registers in flat protected mode.
* AFAIK Watcom does not compile through assembly but directly from C; inspecting generated code
using IDA has been eye-opening and revealed many statements that could be simplified; the optimizer
doesn't go far enough to replace x%4 with x&3 for example.

### Performance

* One self-imposed goal for the game was to have separate minimum and recommended system
requirements, and for the difference to meaningfully show:
* Video: standard palette on EGA, tailored palette on VGA
* CPU: dynamic framerate, up to full 70 fps on a decent 486 setup, but constant game speed
* Memory: run on 2 MB RAM but cache all files to avoid load/decompression delays on 4 MB
* Audio: basic sound effects on AdLib (OPL2), multi-channel effects on SB Pro 2 (OPL3)

### Development setup

* I used VSCode for code editing and Open Watcom V2 for compilation on Windows. I used Watcom IDE
to manage the project and compilation switches; makefile generation through ide2make.
* For testing, I had a task that launches DOSBox with binary folder mounted.
* This means I wasn't able to interactively debug at all; had to use DOSBox's debugger a few times.
* Luckily restarting DOSBox after a crash takes just a few seconds :) And print statements are your friends.

### Resources used

* [Open Watcom V2 Docs](https://open-watcom.github.io/open-watcom-v2-wikidocs/cpguide.html)
* [DOS32A Docs](http://146.190.13.172/pub/dos32a/htm/main.htm)
* [Michael Abrash's Graphics Programming Black Book](https://www.jagregory.com/abrash-black-book/)
* [OPL on ModdingWiki](https://moddingwiki.shikadi.net/wiki/OPL_chip)
* [Tech Help Manual](http://www.techhelpmanual.com/3-tech_topics.html)
