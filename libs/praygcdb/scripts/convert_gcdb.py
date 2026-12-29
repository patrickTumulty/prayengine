
import sys
import os

filename = sys.argv[1]
output_dir = sys.argv[2]

text = ""

with open(filename, "r", encoding="utf-8") as fin:
    lines = fin.readlines()
    total_lines = len(lines) 
    for i, line in enumerate(lines):
        if i == total_lines - 1:
            text += f"\"{line.strip()}\\n\";\n"
        else:
            text += f"\"{line.strip()}\\n\"\n"

with open(f"{output_dir}{os.sep}gamecontroller_db_txt.h", "w", encoding="utf-8") as fout:
    fout.write("""
#ifndef GAMECONTROLLER_DB_TXT
#define GAMECONTROLLER_DB_TXT

extern const char *gamecontroller_db_txt;

#endif
""")

with open(f"{output_dir}{os.sep}gamecontroller_db_txt.c", "w", encoding="utf-8") as fout:
    fout.write(f"""
#include "gamecontroller_db_txt.h"

const char *gamecontroller_db_txt = 
    {text}

""")
