<p align="center">
  <a href="README.md"><img src="../assets/lang-english-on.png" width="150" alt="English"></a>
  <a href="README.es.md"><img src="../assets/lang-espanol-off.png" width="150" alt="Español"></a>
</p>

# The code

This is the full code of version 1.0, written in C with libctru, citro2d and citro3d.

> [!NOTE]
> © 2026 Xacobe01. Licence: [GPL 3.0](../LICENSE). You can use this code, change it and share it. If you share your own version, share its code under the same licence. It covers the drawings and the music too. The Fredoka typeface keeps its [SIL Open Font License](fonts/OFL.txt), and libctru, citro2d and citro3d keep their own licences.

| Folder | What's in it |
| --- | --- |
| `source` | The app itself, in C |
| `art` | Scripts that make the drawings and the music |
| `gfx` | The finished drawings |
| `fonts` | The typeface and its licence |
| `catalogo` | The exercise catalogue and its guides |
| `textos` | Every text, in English and Spanish |
| `preguntas` | The questions for the minigames |
| `romfs` | What travels inside the app: music, letters and images |
| `web` | The page the phone opens to get the cards |
| `tests` | Tests that run on a computer |

Folder names, comments and most file names are in Spanish, because that is how the app was written.

## How to build it

With [Docker](https://www.docker.com), run this inside the `code` folder. It leaves `bigtrain.3dsx` there:

```
./compilar.sh
```

With [devkitPro](https://devkitpro.org) installed (package `3ds-dev`), `make` does the same. Most of the files in `tests` say on their first line how to run them; `bash tests/juegos.sh` runs the minigame ones.

## How to help

- **Without programming:** use the [suggestion box](../../../issues/new?template=suggestion.yml).
- **With code:** post your idea first, so that two people don't do the same work. Then send your change as a pull request that does one thing.

The app has to run smoothly on the original 2011 console, every text needs its English and its Spanish, and nobody may ever lose their training data.

[Back to the front page](../README.md)
