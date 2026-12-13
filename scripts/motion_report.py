"""Summarises a motion capture file (Saved/CCChecks/<name>-motion.txt) and compares moving frames with frames at rest.

  motion_report.py summary <file>                       prints: frames edge_width_median edge_width_max rows_median rows_max
  motion_report.py compare <rest file> <moving file> <width slack> <rows factor|-> <label>
      fails (exit 1) if a moving frame's mean edge width is over rest median x 1.15 + slack px, or (rows factor
      given) its edges per row are over rest median x factor: smeared text has wider edges, doubled text more.
"""
import statistics
import sys


def frames(path):
    out = []
    with open(path) as f:
        lines = [l.strip() for l in f]
    if "done" not in lines:
        sys.exit(f"{path}: the capture did not finish")
    for l in lines:
        if l.startswith("error|"):
            sys.exit(f"{path}: {l}")
        if l.startswith("frame|"):
            p = l.split("|")
            if int(p[6]) == 0:
                sys.exit(f"{path}: frame {p[1]} has no edges (nothing drawn in the region?)")
            out.append((float(p[2]), float(p[3])))
    if not out:
        sys.exit(f"{path}: no frames")
    return out


def main(a):
    if a[0] == "summary":
        f = frames(a[1])
        w = [x for x, _ in f]
        r = [y for _, y in f]
        print(len(f), f"{statistics.median(w):.3f}", f"{max(w):.3f}", f"{statistics.median(r):.3f}", f"{max(r):.3f}")
        return 0
    rest, moving, slack, rows, label = a[1], a[2], float(a[3]), a[4], a[5]
    r, m = frames(rest), frames(moving)
    rw = statistics.median(x for x, _ in r)
    rr = statistics.median(y for _, y in r)
    wlim = rw * 1.15 + slack
    bad = []
    for i, (w, e) in enumerate(m):
        if w > wlim:
            bad.append(f"frame {i}: edges {w:.2f} px wide (at rest {rw:.2f}, limit {wlim:.2f}): smeared")
        if rows != "-" and e > rr * float(rows):
            bad.append(f"frame {i}: {e:.2f} edges per row (at rest {rr:.2f}, limit {rr * float(rows):.2f}): doubled")
    mw = max(x for x, _ in m)
    me = max(y for _, y in m)
    if bad:
        print(f"  FAIL: {label}: " + "; ".join(bad))
        return 1
    print(f"  ok: {label}: {len(m)} moving frames, widest edges {mw:.2f} px (at rest {rw:.2f}), most edges per row {me:.2f} (at rest {rr:.2f})")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
