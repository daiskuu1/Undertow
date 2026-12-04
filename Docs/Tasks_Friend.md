# Apartment map to-do

Follow the [setup in the README](../README.md) first. Lock shared files with `git lfs lock <path>` before editing, then unlock them after your push.

## Get the route working

Use `/Game/Maps/L_Apartment` if you're starting a new level. The staging map is already playable and can stay around for tests.

1. Block out the entrance and van, the stairs, 3B and its corridor, and the 4B door upstairs. The other floors can just be landings for now.
2. Put the Player Start in the lobby facing the stairs. Keep the route to 4B and back outside clear. Leave at least 105 cm between the door frames.
3. Leave space for a wardrobe in 3B and another near 4B, with room in front to get back out.
4. Label the table in 3B, the 4B door and light, the back of the van and one spot for a figure in the hall. Use the [staging tags](Staging_Route.md) if you can.

Ask someone else to walk lobby → 3B → 4B → lobby in PIE. Leave the map name and anything they got stuck on in your handoff.

## Lights and sound

1. Let a few cold lights lead you down the hall. Leave a dark patch for the Tenant and keep the stairs readable with the flashlight off. Mark the lights the game can change. 4B has its own light for the last night.
2. Try one rainy window and a bit of fog first. Walk through it in-game to see if you can still find the doors.
3. The [sound list](../Audio/Raw/SOURCES.md) covers the recordings we already have. If you add anything, put the source and license next to it in that file.
4. The lift is locked. The sound of it moving can do most of the work.
