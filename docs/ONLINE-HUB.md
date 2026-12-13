# FLIP WARS • Online Hub
**Brick Pro multiplayer beta · 0.9.0-lines**

Choose **Story Mode** for the offline campaign. Select **Start New Game** to begin at home or **Continue** to load your career.

For the Online Hub, choose **Multiplayer** on the title screen. Pick your MPC Sample, SP-404MKII or EP-133 K.O. II with the left stick or D-pad and press **A**. The first time you connect, choose a public stage name. Start with a letter and use 3–10 letters or numbers. **A** types, **B** erases and **Start** registers the name. Pick another name if yours is taken. Your handheld remembers it.

The sampler screen previews the character from the last valid Story Mode save on this handheld. In Story Mode, use **Start → Producer → A** to change your look, equip it with **A**, then use **Start → Save**. Enter Multiplayer again to see the change. With no usable save, you start online with Twists. Changing your sampler or joining as Player 2 keeps your look.

With both players on 0.9.0-lines, you see each other's saved characters and outfits in the plaza, battles and city walks. A private character uses Twists with your outfit on other screens. You can still play with 0.8.3-style. Older games and relays show a default character for other players.

Each online producer name plays a distinct signature on all four moves. Both players use the same battle rules. Personal music gives no stat advantage.

Your patterns are private by default. At the apartment desk in Story Mode, save a beat and choose **Battle Cut → Share in Matches**. Only the selected pattern and tempo go to the relay when you connect. The relay holds them in memory for that session and sends them to a compatible opponent when a battle starts. No song file, other slots or career data are sent. A listener could still record what they hear. Editing that pattern or choosing **Story Only** or **Use Stock Track** turns sharing off for future sessions. City and plaza jams use your name’s signature. Expanded town loops are available in Story Mode.

Both players need matching game data and internet access. You can use different Wi-Fi networks. The relay is already configured. If it has been idle, allow about a minute for the first connection.

## Find someone

| Choose | What to do |
|---|---|
| **Find a Battle** | Enter the ranked queue. The game pairs you with the next available producer. B cancels the search. |
| **Producers** | Select an online name. Invite them to battle, invite them to walk or send a friend request. The other player presses A to accept or B to decline. The invitation expires after 30 seconds. |
| **Friends** | See up to 40 accepted friends, including offline friends. Select someone who is online to invite them. Removing someone ends the friendship on both devices. |
| **Public Lobbies** | Host a battle or a city walk, or select an open lobby to join. The first person to join starts the session. B cancels hosting. |
| **Online Plaza** | Meet up to five other producers in Crossroads. Walk near someone and press A to meet them. Hold B and tap Y to play a beat for the plaza, Y lists online producers, and Start returns to the hub. |
| **Leaderboard** | See the top 25 producers by ranked wins. The list starts empty. Ties sort by name. |

**Left** on the hub menu switches incoming invites between everyone and friends for this session. Your presence stays visible in both modes. **Y** lets you change samplers by reconnecting. **B** on the hub menu goes offline. You do not need to give anyone a room code.

## Battle and explore

Each producer starts at level 10 with 73 stamina. Choose a track and press A to lock it in. Your opponent sees the move after both of you choose. Press A to advance the animation. Knock out your opponent or finish turn 16 with more stamina. Equal stamina on turn 16 is a draw.

Only a completed first battle from **Find a Battle** can earn a ranked win. Direct challenges, public lobbies and rematches are casual. Draws and abandoned sets award no win. Both devices must agree on each turn. This is a casual leaderboard. The server does not independently simulate the game.

After a set, both players can vote **A** for a rematch or **Y** for a city walk. Press the same button again to cancel your vote. During a walk use the left stick or D-pad to explore, hold B to run and press Y while holding B to share a beat. Player 1 uses Y to take both players through Crossroads and the eight cities. Face your partner nearby and press A to offer a battle. A also answers an invitation. Press Start and confirm with A to return to the hub.

## Profile and saves

The game service stores your producer name, a one-way check of your device key, accepted friendships and ranked wins. Your name, online status, sampler and wins are visible to other players. Use a stage name without personal details. Invitations, positions and the numbers for your equipped built-in look last only for the session. Only players in your plaza or match receive your appearance. Your Story progress, wardrobe inventory, badges, audio, images and save files stay on the handheld.

Keep a private backup of the `producer-*.key` file in the FLIP WARS save folder. This file gives access to the online profile. Keep it out of shared ZIP files. Losing it means you cannot reclaim that name in-game. There is one online profile per save folder and relay. Changing samplers and starting a new career both keep your online identity.

If a connection drops, reopen Online Hub. The current set ends. A certificate error can mean the handheld clock is wrong. If friends cannot see each other, compare the installed versions and any custom relay settings. Older Friend Rooms clients can play with each other on their original menu. Update both copies to meet in the hub.

## Get a friend set up on another Brick Pro

Share **FLIP-WARS-0.9.0-lines.zip**. Your friend uses their own save folder and chooses their own producer name. Keep personal profiles and saves off the shared copy.

1. Quit FLIP WARS. With the handheld powered down, mount the Knulli userdata volume on a Mac or Linux computer with Python 3.10 or later. The volume should already have a `roms/ports` directory.
2. Extract the game ZIP and keep the original ZIP. From the extracted folder, run the command below with the actual paths to the mounted userdata volume and ZIP.

```sh
python3 install.py /path/to/userdata --package /path/to/FLIP-WARS-0.9.0-lines.zip
```

3. Eject the card safely, put it back into the handheld, and turn it on. Refresh the game list if needed. Open the FLIP WARS sampler icon, then choose **Multiplayer**. Both of you should see each other under **Producers**.

To switch back to the previous installed version, close the game and run this command against the same mounted volume. The older Friend Rooms release uses a separate multiplayer menu.

```sh
python3 install.py /path/to/userdata --rollback
```
