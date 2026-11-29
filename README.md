# By a Whisker!

A stealth mini-game for [MS-TRES DOS Game Jam 2026](https://itch.io/jam/ms-tres)

[Click to play in browser](https://mausimus.itch.io/by-a-whisker)

![Gameplay](MISC/IMAGE.PNG)

### CREDITS
 * mausimus: coding
 * joker: art, music

### CONTROLS
 * Arrow Keys - move
 * Ctrl - action (pick up/drop)
 * Space/P - pause
 * Esc/F10 - quit

### HOW TO PLAY
 * snatch and bring 9 fish to your bowl to finish a level (3 levels)
 * avoid being spotted by vendors when picking up or carrying fish
 * if a vendor is after you, try dropping the fish in their way
 * if a vendor sees you caught a mouse, they might let you off the hook
 * if you rub vendor's legs long enough, they might relax and fall asleep

### REQUIREMENTS
 * DOS
 * Minimum: 386, EGA, 2MB RAM, AdLib
 * Recommended: 486, VGA, 4MB RAM, SBPro2
 * Emulation: any DOSBox variant or 86Box
   * Game is intended to be played in 4:3 aspect ratio!
   * DOSBox Staging recommended
   * DOSBox-X: Video -> 'Fit to aspect ratio'
   * 86Box: View -> 'Force 4:3 display ratio'
   * Use included dosbox.conf file for best settings

 ### HOW TO BUILD

 1. Install Open Watcom V2.0
 2. Initialize build environment (owsetenv)
 3. MAKE.BAT / make.sh
 4. Run WHISKER.EXE under DOSBox
 
 I've also written down some [notes on programming in protected-mode DOS](NOTES.md) in
 case I wanted to revisit this landscape in the future. :crossed_fingers:

### NOTICES
 * Pixel Fonts by https://not-jam.itch.io/not-jam-font-pack
 * DOS/32A Extender by Narech Koumar https://github.com/amindlost/dos32a
