#!/bin/bash
# Holds the SDK headers of other mods in third_party against what their owners have now, on main on GitHub. Ends with 1 when one does not go with theirs any more.
# "tools/sdk.sh .." takes the owners' folders beside this one instead: planner, hand-tools, economy and power.
set -e; cd "$(dirname "$0")/.."; T=$(mktemp -d); trap 'rm -r "$T"' EXIT; bad=0; n=0
# An older copy is fine as long as all in it is still there, in the same order, and new things only came at the end of a struct: then a mod built with it goes on working
older() { python3 - "$1" "$2" <<'P'
import difflib, re, sys
def lines(f):
    s = re.sub(r'/\*.*?\*/', '', open(f, encoding='utf-8').read(), flags=re.S)
    s = [re.sub(r'\s+', ' ', re.sub(r'//.*', '', l)).strip().rstrip(',') for l in s.splitlines()]
    return [l for l in s if l and not re.match(r'#define \w+_API \d+$', l)]
a, b = lines(sys.argv[1]), lines(sys.argv[2])
inside, where = False, []
for l in b:
    if re.match(r'(typedef )?struct\b.*\{$', l): inside = True
    where.append(inside)
    if l.startswith('}'): inside = False
for op, i, j, k, m in difflib.SequenceMatcher(None, a, b, False).get_opcodes():
    if op in ('delete', 'replace'): sys.exit('gone or changed: ' + a[i])
    if op == 'insert' and where[k] and where[m - 1] and not b[k].startswith(('struct', 'typedef')) and not b[m].startswith('}') and '}' not in b[k:m][-1]: sys.exit('put in the middle: ' + b[k])
P
}
while read -r mod repo folder file; do file=${file:-$mod}
    ours=third_party/$mod/$file.h; theirs=$T/$file.h; [ -f "$ours" ] || continue
    n=$((n + 1))
    if [ -n "$1" ]; then cp "$1/$folder/sdk/$file.h" "$theirs"
    else curl -sSf --retry 3 -o "$theirs" "https://raw.githubusercontent.com/Phelms215/$repo/main/sdk/$file.h" || { echo "$file.h: could not get it from $repo"; bad=1; continue; }; fi
    if cmp -s "$ours" "$theirs"; then echo "$file.h: the same as in $repo"
    elif older "$ours" "$theirs"; then echo "$file.h: older than in $repo, and still good"
    else diff -u --label "$ours" --label "$repo/sdk/$file.h" "$ours" "$theirs" || true; echo "$file.h: does not go with $repo any more, copy it over and build again"; bad=1; fi
done <<'L'
planner DirtTown-Planner planner
hand_tools DirtTown-HandTools hand-tools
economy DirtTown-Economy economy
lines_power DirtTown-LinesPower power power
L
[ $n != 0 ] || { echo "no SDK header found in third_party"; bad=1; }; exit $bad
