# Changes since 1.0.5

## Features

- **For other modders:** Slim's Endgame offers the service `rac2-slims-endgame/api` (header `include/slims_endgame_api.h`). Another mod can find it, read its state, take over any feature, change its numbers and hear what it does. `docs/MODDING.md` describes every feature and how it works.
- **Maktar Arena:** three new challenges: The Blitz!, the 90-second Timed Tag Team and Smackdown, each with its own rules.
  - The Timed Tag Team shows each boss's health bar, and its time left on the ROUND panel.
  - Rewards: The Annual Tournament 25,000 bolts, the Timed Tag Team 10,000, The Blitz! 5,000.
- **Raritanium counter:** a counter for Raritanium mined in the Mining Vehicle on Tabora and Grelbin, drawn in the game's own HUD style and font.
- **Endgame on the Specials page** (pause menu):
  - Death Tracker: deaths for this game and each save on the card, with each save's mode (Casual or Hardcore).
  - Platinum Weapons and Gold Weapons: what every Platinum and Gold weapon does, on scrolling pages.
- **Texture packs:** the tier borders are drawn by the game itself round whatever icon it draws (1.0.24), so a texture pack's weapon icons, HD or not, get them as soon as a weapon is tiered, with no setting and no restart.
- **No Blitz Cannon Screen Flash** and **No Zodiac Screen Flash** settings (on by default): the white flash over the whole screen when they fire is removed.
- **No HK22 Gun Screen Flash** setting (on by default): the white flash over the whole screen when its missiles explode is removed.
- **Light Sensitivity** section at the top of the settings: the Blitz Cannon, Zodiac and HK22 Gun flash options, plus **No Vaporizer Screen Flash**, **No Mini-Nuke Screen Flash** and **No Nanotech Upgrade Screen Flash** (all on by default).
- **Cutscenes:** the Heavy Lancer Ratchet fires in the Siberius and Snivelak cutscenes wears the Lancer's Platinum or Carbonox look when the player owns it.
- Tier borders are thinner (1.5 pixels, was 2).
- The tiered Clank Shocker's icon uses the Clank Zapper's white.
- **Walloper:** its punch now does the damage of its version (V1 3, Mega 30, the tiers their own); the game always did 3.
- Other mods can tell when a save's run is held at the game's own difficulty ("Hold the difficulty until the next run"), so Model Swap Framework's Carbonox scaling can stand down for it.
- **Grelbin and Yeedil:** enemies' health rises 10% faster each Challenge Mode than on the other planets (bosses unchanged).
- **Wrench:** hits on enemies and bosses scale with Challenge Mode's enemy health from Challenge Mode 3 on.
- Kills finished by the mod's own hits give XP to the weapon that made them; run-kill XP keeps rising with the catch-up bonus.
- The Mini-Nuke's lingering field reaches 6 units, as the blast does.
- Damage in the Clank sections is no longer scaled.
- Oozla's Gold Bolt drops 1 unit off the crates.
- The difficulty prompt waits for 150 frames of actual play (scenes, menus and dialogs don't count).

## Fixes

- Gold Bolts' glow is gold; it still showed the Platinum Bolt's.
- No Nanotech Upgrade Screen Flash works; the white flash still showed.
- No HK22 Gun Screen Flash and No Vaporizer Screen Flash work; their white flashes still showed.
- **Overhealth** (health 81 to 400):
  - It now appears and disappears with the rest of the Nanotech HUD (pausing, scenes, level loads, respawns).
  - Hits it takes now fail no-hit challenges: The Blitz!, Dodge Chainblade and Wrench Expert.
  - The XP bar sits in the meter's own place.
- Crash entering the Mining Vehicle on Tabora (with Model Swap Framework also on): the Platinum Weapons Vendor overran another object's data.
- Stray "A" letters drawn on screen.
- The Raritanium count not showing in the Mining Vehicle.
- The Timed Tag Team's time on the ROUND panel not showing.
- "&" drew as the Cross button; the weapon descriptions page didn't scroll and its text didn't fit.
- The Gold Bolt light is removed.
- The difficulty's enemy damage (and the crystal-fed enemies' extra damage) never applied: every enemy hit Ratchet for the game's own damage. It now applies as the tables say.
- Slim's Endgame loads after Model Swap Framework (so Carbonox's protection sees hits after the difficulty raises them), and says so on screen if the order is the other way.
- The Platinum Meteor Gun fired only two ways on the Jamming Array's gravity; it now fires level along Ratchet's facing on any gravity.
- Snivelak's mech took the difficulty's enemy health (its class data marks it a creature, so it was treated as an ordinary enemy: Casual CM3 took 1/6 of each hit). It is now as the game has it on every difficulty.
- The Raritanium counter's draw could stop the game drawing the HUD and menus for a frame (pausing in the Mining Vehicle).
