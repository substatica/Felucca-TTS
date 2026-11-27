#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Felucca-TTS: the language data of firmware/tts (English letter-to-sound rules, letter names, number words) ->
# firmware/tts/tts_rules.h, one character per phoneme. A maintenance tool: the header is committed, tts.c needs no
# build step. The rules are the NRL rules (Elovitz, Johnson, McHugh, Shore: "Automatic Translation of English Text to
# Phonetics by Means of Letter-to-Sound Rules", US Naval Research Laboratory report 7948, 1976: public domain), as
# they circulate in the public-domain english.c, without the rules for apostrophes and punctuation.
#   tools/gen_tts_rules.py  [out]   (default firmware/tts/tts_rules.h)
import sys
from pathlib import Path

# ARPAbet -> one character (tts.c TS_PH names these; keep the two in step)
PH = {"IY": "i", "IH": "I", "EY": "e", "EH": "E", "AE": "a", "AA": "A", "AO": "O", "OW": "o", "UH": "U", "UW": "u",
      "ER": "R", "AX": "@", "AH": "^", "AY": "Y", "AW": "W", "OY": "y",
      "P": "p", "B": "b", "T": "t", "D": "d", "K": "k", "G": "g", "F": "f", "V": "v", "TH": "T", "DH": "D",
      "S": "s", "Z": "z", "SH": "S", "ZH": "Z", "HH": "h", "M": "m", "N": "n", "NX": "N", "L": "l", "W": "w",
      "WH": "w", "Y": "j", "R": "r", "CH": "C", "JH": "J", "J": "J"}


def ph(s):
    """'AXLIY' -> '@li' (longest code first)"""
    out, i = "", 0
    while i < len(s):
        for n in (2, 1):
            if s[i:i + n] in PH:
                out += PH[s[i:i + n]]
                i += n
                break
        else:
            raise SystemExit(f"gen_tts_rules: no phoneme at {s[i:]!r} in {s!r}")
    return out


_ = ""          # anything
N = " "         # nothing: the word's edge
# (left, match, right, phonemes): left and right context symbols, as tts.c matches them:
#   ' ' the word's edge   # one or more vowels   . a voiced consonant (B D V G J L M N R W Z)
#   ^ one consonant   + E I Y   : zero or more consonants   % a suffix (E ER ES ED ING ELY, right only)
#   & a sibilant (S C G Z X J CH SH)   @ T S R D L Z N J TH CH SH
RULES = [
    # A
    (_, "A", N, "AX"), (N, "ARE", N, "AAR"), (N, "AR", "O", "AXR"), (_, "AR", "#", "EHR"), ("^", "AS", "#", "EYS"),
    (_, "A", "WA", "AX"), (_, "AW", _, "AO"), (" :", "ANY", _, "EHNIY"), (_, "A", "^+#", "EY"),
    ("#:", "ALLY", _, "AXLIY"), (N, "AL", "#", "AXL"), (_, "AGAIN", _, "AXGEHN"), ("#:", "AG", "E", "IHJ"),
    (_, "A", "^+:#", "AE"), (" :", "A", "^+ ", "EY"), (_, "A", "^%", "EY"), (N, "ARR", _, "AXR"),
    (_, "ARR", _, "AER"), (" :", "AR", N, "AAR"), (_, "AR", N, "ER"), (_, "AR", _, "AAR"), (_, "AIR", _, "EHR"),
    (_, "AI", _, "EY"), (_, "AY", _, "EY"), (_, "AU", _, "AO"), ("#:", "AL", N, "AXL"), ("#:", "ALS", N, "AXLZ"),
    (_, "ALK", _, "AOK"), (_, "AL", "^", "AOL"), (" :", "ABLE", _, "EYBAXL"), (_, "ABLE", _, "AXBAXL"),
    (_, "ANG", "+", "EYNJ"), (_, "A", _, "AE"),
    # B
    (N, "BE", "^#", "BIH"), (_, "BEING", _, "BIYIHNX"), (N, "BOTH", N, "BOWTH"), (N, "BUS", "#", "BIHZ"),
    (_, "BUIL", _, "BIHL"), (_, "B", _, "B"),
    # C
    (N, "CH", "^", "K"), ("^E", "CH", _, "K"), (_, "CH", _, "CH"), (" S", "CI", "#", "SAY"), (_, "CI", "A", "SH"),
    (_, "CI", "O", "SH"), (_, "CI", "EN", "SH"), (_, "C", "+", "S"), (_, "CK", _, "K"), (_, "COM", "%", "KAHM"),
    (_, "C", _, "K"),
    # D
    ("#:", "DED", N, "DIHD"), (".E", "D", N, "D"), ("#:^E", "D", N, "T"), (N, "DE", "^#", "DIH"),
    (N, "DO", N, "DUW"), (N, "DOES", _, "DAHZ"), (N, "DOING", _, "DUWIHNX"), (N, "DOW", _, "DAW"),
    (_, "DU", "A", "JUW"), (_, "D", _, "D"),
    # E
    ("#:", "E", N, ""), (" :", "E", N, "IY"), ("#", "ED", N, "D"), ("#:", "E", "D ", ""), (_, "EV", "ER", "EHV"),
    (_, "E", "^%", "IY"), (_, "ERI", "#", "IYRIY"), (_, "ERI", _, "EHRIH"), ("#:", "ER", "#", "ER"),
    (_, "ER", "#", "EHR"), (_, "ER", _, "ER"), (N, "EVEN", _, "IYVEHN"), ("#:", "E", "W", ""), ("@", "EW", _, "UW"),
    (_, "EW", _, "YUW"), (_, "E", "O", "IY"), ("#:&", "ES", N, "IHZ"), ("#:", "E", "S ", ""), ("#:", "ELY", N, "LIY"),
    ("#:", "EMENT", _, "MEHNT"), (_, "EFUL", _, "FUHL"), (_, "EE", _, "IY"), (_, "EARN", _, "ERN"),
    (N, "EAR", "^", "ER"), (_, "EAD", _, "EHD"), ("#:", "EA", N, "IYAX"), (_, "EA", "SU", "EH"), (_, "EA", _, "IY"),
    (_, "EIGH", _, "EY"), (_, "EI", _, "IY"), (N, "EYE", _, "AY"), (_, "EY", _, "IY"), (_, "EU", _, "YUW"),
    (_, "E", _, "EH"),
    # F
    (_, "FUL", _, "FUHL"), (_, "F", _, "F"),
    # G
    (_, "GIV", _, "GIHV"), (N, "G", "I^", "G"), (_, "GE", "T", "GEH"), ("SU", "GGES", _, "GJEHS"), (_, "GG", _, "G"),
    (" B#", "G", _, "G"), (_, "G", "+", "J"), (_, "GREAT", _, "GREYT"), ("#", "GH", _, ""), (_, "G", _, "G"),
    # H
    (N, "HAV", _, "HHAEV"), (N, "HERE", _, "HHIYR"), (N, "HOUR", _, "AWER"), (_, "HOW", _, "HHAW"),
    (_, "H", "#", "HH"), (_, "H", _, ""),
    # I
    (N, "IN", _, "IHN"), (N, "I", N, "AY"), (_, "IN", "D", "AYN"), (_, "IER", _, "IYER"), ("#:R", "IED", _, "IYD"),
    (_, "IED", N, "AYD"), (_, "IEN", _, "IYEHN"), (_, "IE", "T", "AYEH"), (" :", "I", "%", "AY"),
    (_, "I", "%", "IY"), (_, "IE", _, "IY"), (_, "I", "^+:#", "IH"), (_, "IR", "#", "AYR"), (_, "IZ", "%", "AYZ"),
    (_, "IS", "%", "AYZ"), (_, "I", "D%", "AY"), ("+^", "I", "^+", "IH"), (_, "I", "T%", "AY"),
    ("#:^", "I", "^+", "IH"), (_, "I", "^+", "AY"), (_, "IR", _, "ER"), (_, "IGH", _, "AY"), (_, "ILD", _, "AYLD"),
    (_, "IGN", N, "AYN"), (_, "IGN", "^", "AYN"), (_, "IGN", "%", "AYN"), (_, "IQUE", _, "IYK"), (_, "I", _, "IH"),
    # J K
    (_, "J", _, "JH"), (N, "K", "N", ""), (_, "K", _, "K"),
    # L
    (_, "LO", "C#", "LOW"), ("L", "L", _, ""), ("#:^", "L", "%", "AXL"), (_, "LEAD", _, "LIYD"), (_, "L", _, "L"),
    # M
    (_, "MOV", _, "MUWV"), (_, "M", _, "M"),
    # N
    ("E", "NG", "+", "NJ"), (_, "NG", "R", "NXG"), (_, "NG", "#", "NXG"), (_, "NGL", "%", "NXGAXL"),
    (_, "NG", _, "NX"), (_, "NK", _, "NXK"), (N, "NOW", N, "NAW"), (_, "N", _, "N"),
    # O
    (_, "OF", N, "AXV"), (_, "OROUGH", _, "EROW"), ("#:", "OR", N, "ER"), ("#:", "ORS", N, "ERZ"),
    (_, "OR", _, "AOR"), (N, "ONE", _, "WAHN"), (_, "OW", _, "OW"), (N, "OVER", _, "OWVER"), (_, "OV", _, "AHV"),
    (_, "O", "^%", "OW"), (_, "O", "^EN", "OW"), (_, "O", "^I#", "OW"), (_, "OL", "D", "OWL"),
    (_, "OUGHT", _, "AOT"), (_, "OUGH", _, "AHF"), (N, "OU", _, "AW"), ("H", "OU", "S#", "AW"),
    (_, "OUS", _, "AXS"), (_, "OUR", _, "AOR"), (_, "OULD", _, "UHD"), ("^", "OU", "^L", "AH"),
    (_, "OUP", _, "UWP"), (_, "OU", _, "AW"), (_, "OY", _, "OY"), (_, "OING", _, "OWIHNX"), (_, "OI", _, "OY"),
    (_, "OOR", _, "AOR"), (_, "OOK", _, "UHK"), (_, "OOD", _, "UHD"), (_, "OO", _, "UW"), (_, "O", "E", "OW"),
    (_, "O", N, "OW"), (_, "OA", _, "OW"), (N, "ONLY", _, "OWNLIY"), (N, "ONCE", _, "WAHNS"),
    ("C", "O", "N", "AA"), (_, "O", "NG", "AO"), (" :^", "O", "N", "AH"), ("I", "ON", _, "AXN"),
    ("#:", "ON", N, "AXN"), ("#^", "ON", _, "AXN"), (_, "O", "ST ", "OW"), (_, "OF", "^", "AOF"),
    (_, "OTHER", _, "AHDHER"), (_, "OSS", N, "AOS"), ("#:^", "OM", _, "AHM"), (_, "O", _, "AA"),
    # P
    (_, "PH", _, "F"), (_, "PEOP", _, "PIYP"), (_, "POW", _, "PAW"), (_, "PUT", N, "PUHT"), (_, "P", _, "P"),
    # Q
    (_, "QUAR", _, "KWAOR"), (_, "QU", _, "KW"), (_, "Q", _, "K"),
    # R
    (N, "RE", "^#", "RIY"), (_, "R", _, "R"),
    # S
    (_, "SH", _, "SH"), ("#", "SION", _, "ZHAXN"), (_, "SOME", _, "SAHM"), ("#", "SUR", "#", "ZHER"),
    (_, "SUR", "#", "SHER"), ("#", "SU", "#", "ZHUW"), ("#", "SSU", "#", "SHUW"), ("#", "SED", N, "ZD"),
    ("#", "S", "#", "Z"), (_, "SAID", _, "SEHD"), ("^", "SION", _, "SHAXN"), (_, "S", "S", ""), (".", "S", N, "Z"),
    ("#:.E", "S", N, "Z"), ("#:^##", "S", N, "Z"), ("#:^#", "S", N, "S"), ("U", "S", N, "S"), (" :#", "S", N, "Z"),
    (N, "SCH", _, "SK"), (_, "S", "C+", ""), ("#", "SM", _, "ZM"), (_, "S", _, "S"),
    # T
    (N, "THE", N, "DHAX"), (_, "TO", N, "TUW"), (_, "THAT", N, "DHAET"), (N, "THIS", N, "DHIHS"),
    (N, "THEY", _, "DHEY"), (N, "THERE", _, "DHEHR"), (_, "THER", _, "DHER"), (_, "THEIR", _, "DHEHR"),
    (N, "THAN", N, "DHAEN"), (N, "THEM", N, "DHEHM"), (_, "THESE", N, "DHIYZ"), (N, "THEN", _, "DHEHN"),
    (_, "THROUGH", _, "THRUW"), (_, "THOSE", _, "DHOWZ"), (_, "THOUGH", N, "DHOW"), (N, "THUS", _, "DHAHS"),
    (_, "TH", _, "TH"), ("#:", "TED", N, "TIHD"), ("S", "TI", "#N", "CH"), (_, "TI", "O", "SH"),
    (_, "TI", "A", "SH"), (_, "TIEN", _, "SHAXN"), (_, "TUR", "#", "CHER"), (_, "TU", "A", "CHUW"),
    (N, "TWO", _, "TUW"), (_, "T", _, "T"),
    # U
    (N, "UN", "I", "YUWN"), (N, "UN", _, "AHN"), (N, "UPON", _, "AXPAON"), ("@", "UR", "#", "UHR"),
    (_, "UR", "#", "YUHR"), (_, "UR", _, "ER"), (_, "U", "^ ", "AH"), (_, "U", "^^", "AH"), (_, "UY", _, "AY"),
    (" G", "U", "#", ""), ("G", "U", "%", ""), ("G", "U", "#", "W"), ("#N", "U", _, "YUW"), ("@", "U", _, "UW"),
    (_, "U", _, "YUW"),
    # V
    (_, "VIEW", _, "VYUW"), (_, "V", _, "V"),
    # W
    (N, "WERE", _, "WER"), (_, "WA", "S", "WAA"), (_, "WA", "T", "WAA"), (_, "WHERE", _, "WHEHR"),
    (_, "WHAT", _, "WHAAT"), (_, "WHOL", _, "HHOWL"), (_, "WHO", _, "HHUW"), (_, "WH", _, "WH"),
    (_, "WAR", _, "WAOR"), (_, "WOR", "^", "WER"), (_, "WR", _, "R"), (_, "W", _, "W"),
    # X Y Z
    (_, "X", _, "KS"),
    (_, "YOUNG", _, "YAHNX"), (N, "YOU", _, "YUW"), (N, "YES", _, "YEHS"), (N, "Y", _, "Y"), ("#:^", "Y", N, "IY"),
    ("#:^", "Y", "I", "IY"), (" :", "Y", N, "AY"), (" :", "Y", "#", "AY"), (" :", "Y", "^+:#", "IH"),
    (" :", "Y", "^#", "AY"), (_, "Y", _, "IH"),
    (_, "Z", _, "Z"),
]

LETTERS = ["EY", "BIY", "SIY", "DIY", "IY", "EHF", "JHIY", "EYCH", "AY", "JHEY", "KEY", "EHL", "EHM", "EHN", "OW",
           "PIY", "KYUW", "AAR", "EHS", "TIY", "YUW", "VIY", "DAHBAXLYUW", "EHKS", "WAY", "ZIY"]
# 0..19, 20 30 .. 90, then the words tts.c builds numbers and signs with
NUMBERS = ["ZIHROW", "WAHN", "TUW", "THRIY", "FAOR", "FAYV", "SIHKS", "SEHVAXN", "EYT", "NAYN", "TEHN", "IHLEHVAXN",
           "TWEHLV", "THERTIYN", "FAORTIYN", "FIHFTIYN", "SIHKSTIYN", "SEHVAXNTIYN", "EYTIYN", "NAYNTIYN",
           "TWEHNTIY", "THERTIY", "FAORTIY", "FIHFTIY", "SIHKSTIY", "SEHVAXNTIY", "EYTIY", "NAYNTIY",
           "HHAHNDRAXD", "THAWZAXND", "MAYNAXS", "PLAHS", "POYNT", "PERSEHNT", "AEND"]


def cstr(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def main():
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[1] / "firmware/tts/tts_rules.h"
    by = {chr(65 + k): [] for k in range(26)}
    for left, m, right, p in RULES:
        if any(c in "[]=|" for c in left + m + right):
            raise SystemExit(f"gen_tts_rules: a delimiter in {m}")
        by[m[0]].append(f"{left}[{m}]{right}={ph(p)}")
    lines = ["/* SPDX-License-Identifier: MIT", " * Generated by tools/gen_tts_rules.py: do not edit. The NRL letter-to-sound",
             " * rules (US Naval Research Laboratory report 7948, 1976, public domain), letter names, number words, one",
             " * character per phoneme (tts.c TS_PH). A rule: left[MATCH]right=phonemes, rules separated by '|'. */",
             "static const char *const TS_RULES[26] = {"]
    size = 0
    for k in range(26):
        s = "|".join(by[chr(65 + k)])
        size += len(s) + 1
        lines.append(f"    {cstr(s)},")
    lines.append("};")
    for name, words in (("TS_LETTER", LETTERS), ("TS_NUMBER", NUMBERS)):
        lines.append(f"static const char *const {name}[{len(words)}] = {{")
        row = "   "
        for w in words:
            item = f" {cstr(ph(w))},"
            size += len(ph(w)) + 1
            if len(row) + len(item) > 116:
                lines.append(row)
                row = "   "
            row += item
        lines.append(row)
        lines.append("};")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
    print(f"tts rules: {len(RULES)} rules, {size} B of strings -> {out}")


if __name__ == "__main__":
    main()
