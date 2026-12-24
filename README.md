<p align="center"><img src="docs/lineup.png" alt="The raccoon working on a laptop, camping, fishing, dancing, sleeping, floating under an umbrella and hiding in a box" width="100%"></p>

# Tomcoonery

A raccoon moves onto your desktop. He walks along the tops of your windows, naps on them, rides them when you drag them around, and falls off when you minimize the one he is standing on. He also takes things. He keeps them in his burrow.

[Español](README.es.md)

**[Download for Windows or Mac](https://github.com/dani-uiu/tomcoonery/releases/latest)** · a small download, no installer. Windows 10 and 11, macOS 11 or later.

## What he gets up to

- Walks, climbs and floats up to other windows on a balloon. If you move the window he is on, he rides it. If you move it too fast, he gets thrown.
- Naps, stretches, sneezes, sweeps, works on a tiny laptop, camps out with marshmallows, fishes off the edge of a window.
- Knocks on the top of a window to see if anyone is home. Sometimes somebody knocks back.
- Chases his own tail, then needs a minute.
- Brings back things he found and shows them to you before stashing them. Sometimes it is a sock. Sometimes it is a hat, and it goes straight into his closet.
- Watches your cursor. Hold it still near him for a while and he suddenly finds something to sweep. Leave it near him and he may pounce on it. Boop him too many times and he will try to steal it.
- Knits, reads, paints, plays the guitar, and looks at the stars through a telescope at night.
- A few things only happen once in a long while. Not saying which.

He steps out of the way when a game, a video or a slideshow goes full screen.

## Winter

From December 20 to March 20 it snows on your desktop now and then. The snow piles up on the tops of your windows and on the taskbar, and melts after a while. He catches flakes, builds snowmen that stay put until the snow melts, skates, goes sledding down a window, drinks cocoa under a blanket, and throws the odd snowball at your cursor. He also finds winter hats and things he only finds in winter.

If you'd rather not have snow on your screen, turn off **Seasons** in the burrow. He keeps walking around as usual.

## Playing with him

| | |
|---|---|
| **Click** | Boop. |
| **Drag** | Pick him up by the scruff. Let go mid-swing to throw him. |
| **Rub** | Move the cursor back and forth over him to pet him. |
| **Right-click** | His menu: visit the burrow, toss him a snack, play with him, send him home, sound. |
| **Tray icon** (menu bar on a Mac) | Opens the burrow. |

<img src="docs/menu.png" alt="The right-click menu: a paper card with the raccoon peeking over the top" align="right" width="200">

About snacks: strawberries and donuts go down fine. Raccoons wash their food before eating it. Cotton candy is mostly sugar and air. He learns, eventually.

Three games, under **Play with him**:

- **Yarn on a string:** a ball of yarn hangs from your cursor and he goes after it. Hold it low and he jumps for it. Choose it again to put the yarn away.
- **Which box?:** he hides in one of three boxes and they get shuffled. Click the one you think he's in. If you take too long, his tail gives you a hint. Click him afterwards for another round, a little faster each time you win.
- **Peekaboo holes:** he digs four holes and pops up out of one at a time. Click him before he ducks back down. Sometimes a sock comes up instead: leave that one alone. Five stars and he comes out to celebrate.

<br clear="right">

## The burrow

<p align="center"><img src="docs/burrow.png" alt="A cutaway of the burrow: a closet of hats, a living room with the raccoon, a stash of found things, and settings" width="100%"></p>

His home, and where you change things. Click anything to try it on him.

- **Closet**: 19 hats and 8 things for his neck. You start with a few; the rest he finds while out rummaging.
- **Living room**: he brings home furniture too. Click a wall, a shelf, a corner, the floor or the ceiling to swap what is there.
- **Stash**: 28 things he can find on your desktop, and how many times he found each.
- **Fur and yarn**: 8 coats and 8 colours for the scarf, bandana and friends.
- **Settings**: size, sound, how much mischief he gets up to, whether he comes out by himself when you turn on your computer, seasons, and English or Spanish.
- Click the sign at the top left to rename him.

## Opening him the first time

**Windows**: the download is not signed, so SmartScreen may warn about it the first time. Choose **More info**, then **Run anyway**.

**Mac**: the app is not signed by Apple either, so the first time takes a few extra steps.

1. Unzip it and drag **Tomcoonery** to your Applications folder.
2. Open it. macOS says it can't check it. Choose **Done**.
3. Open **System Settings > Privacy & Security**, scroll down and choose **Open Anyway** next to Tomcoonery.
4. Confirm with your password. After that it opens like any other app.

## Notes

- His memory lives in `%APPDATA%\Tomcoonery\raccoon.ini` on Windows and `~/Library/Application Support/Tomcoonery/raccoon.ini` on a Mac.
- To remove him: turn off **At startup** in the burrow, say **Goodbye** from his menu, then delete the app and that folder.
- He is light: you won't notice him in Task Manager or Activity Monitor.

## Building

Plain C, no libraries. The pixel art, the font and every sound are made by the program itself, so there are no asset files.

On Windows you need [MinGW-w64](https://winlibs.com) gcc on your PATH:

```
build.bat
```

That gives you `Tomcoonery.exe`. On a Mac you need the Xcode command line tools (`xcode-select --install`):

```
./build-mac.sh
```

That gives you `build/Tomcoonery.app` and a zip of it.

| | |
|---|---|
| `src/win/`, `src/mac/` | Each system's side: finds the window tops, draws him in see-through windows, mouse, tray or menu bar. |
| `src/pet.c`, `src/acts.c` | The raccoon: physics, and every scene he can play. |
| `src/sky.c` | Snow, and the snowmen and ice he leaves on your windows. |
| `src/rig.c`, `src/art.c` | His puppet and the hand-drawn sprites. |
| `src/den.c`, `src/menu.c` | The burrow and the right-click menu. |
| `src/synth.c` | The sounds, synthesized when he needs them. |
| `src/words.c` | Every line of text, in English and Spanish. |

## License

Source-available, not open source: you can read the code, build it and change it for yourself, but not share or sell copies. Videos and streams are welcome. The full terms are in [LICENSE](LICENSE). Versions up to 1.1.1 were published under MIT and keep it.
