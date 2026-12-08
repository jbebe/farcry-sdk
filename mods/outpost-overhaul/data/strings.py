"""Write the layer's string fragments: the line the game shows when a post is taken, "3/57 Guard Posts on
your side", ready-made for every count from 1 to 57 in each of the game's languages. The game's call for the
message fills in no number, so each count is a string of its own, `OutpostHeld_<count>` in the string
table's `PGPs` section, beside the game's own "Guard Posts scouted".

    python data\\strings.py
"""
import os
from xml.sax.saxutils import quoteattr

HERE = os.path.dirname(os.path.abspath(__file__))
LANGUAGES = os.path.join(HERE, "..", "layer", "mods", "languages")
# Every guard post of both worlds, as the game's own line counts them.
POSTS = 57
# Each language's line, worded after its own "Guard Posts scouted" and addressing the player as its popups do.
LINES = {
    "chinese": "{count}/{posts} 个哨卡站在你这边",
    "czech": "Hlídková stanoviště na tvé straně: {count}/{posts}",
    "english": "{count}/{posts} Guard Posts on your side",
    "french": "{count}/{posts} postes de garde de votre côté",
    "german": "{count}/{posts} Wachposten auf Ihrer Seite",
    "hungarian": "{count}/{posts} őrposzt áll az oldaladon",
    "italian": "{count}/{posts} posti di guardia dalla tua parte",
    "japanese": "{count}/{posts} 味方の警備員詰所",
    "polish": "{count}/{posts} Posterunków po twojej stronie",
    "russian": "{count}/{posts} Охранных пунктов на вашей стороне",
    "spanish": "{count}/{posts} puestos de guardia de tu lado",
}


def main():
    for language, line in LINES.items():
        rows = [f'    <string enum="OutpostHeld_{count}" value={quoteattr(line.format(count=count, posts=POSTS))} />'
                for count in range(1, POSTS + 1)]
        text = "\r\n".join(["<oasisstrings>", '  <section name="PGPs">', *rows, "  </section>", "</oasisstrings>", ""])
        folder = os.path.join(LANGUAGES, language)
        os.makedirs(folder, exist_ok=True)
        with open(os.path.join(folder, "oasisstrings.fragment.xml"), "w", encoding="utf-8", newline="") as file:
            file.write(text)
    print(f"{len(LINES)} languages, {POSTS} lines each")


if __name__ == "__main__":
    main()
