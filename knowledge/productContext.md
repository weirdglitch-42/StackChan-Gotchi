# Product Context - StackChan-Gotchi

## Why This Project Exists
Network security research tools are traditionally Command-Line based and impersonal. StackChan-Gotchi transforms WiFi/BLE reconnaissance into an interactive pet-like experience—making security research more engaging, accessible, and fun through the StackChan robot's expressive capabilities (face display, head movement, neon lights).

## Problems It Solves
1. **Monotony of Scanning**: Traditional wardriving and packet capture are boring; gamification makes every network discovered feel rewarding
2. **Lack of Visual Feedback**: Most tools provide only text output; StackChan's face, lights, and head movement give immediate visual status
3. **Passive Learning**: XP/level systems encourage users to explore different modes and learn about network security concepts
4. **Hardware Uniqueness**: Unlike M5PORKCHOP/M5Gotchi (keyboard-based), StackChan-Gotchi leverages robot capabilities unique to CoreS3

## How It Works

### User Experience Flow
1. Power on → boots into SCOUT mode (passive scanning)
2. Touch left/right to cycle through 9 operational modes
3. StackChan robot visually responds: avatar emotions, head movement speed, neon colors change per mode
4. Long-press top of screen → enters CONFIG mode (WiFi AP for web management)
5. XP earned passively (uptime, networks discovered, handshakes captured)
6. Level up through 42 robot-themed titles, unlock secret levels at prestige 1+ and 2+

### Game Loop
- **Passive Scanning**: Discover networks → +1 XP/min
- **Active Hunting**: Capture handshakes → +25 XP each
- **BLE Scanning**: Discover devices → +2 XP each
- **Channel Surfing**: Visit channels → +5 XP per unique channel
- **Uptime**: Just being alive → +1 XP/min
- **Mode Multipliers**: WARDIVE (1.5x), SPECTRUM (1.2x), SCOUT (0.8x)
- **Prestige Bonus**: Reset to level 1, keep prestige count, +10% XP per prestige

### Target Users
- Network security enthusiasts wanting a fun hardware tool
- Security researchers who enjoy gamification
- M5Stack CoreS3 owners looking for interesting firmware
- People learning about WiFi/BLE reconnaissance

### Unique Selling Points
- **Only gotchi with a face**: StackChan's avatar displays emotions per mode
- **Animated head**: Physical servo movement responds to activity
- **Neon light indicators**: Quick visual mode identification
- **Touch interaction**: Intuitive mode cycling vs keyboard-based alternatives
- **42-level XP system**: More depth than M5PORKCHOP (50 levels) with secret levels and prestige