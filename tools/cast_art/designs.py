"""Count-correct portrait construction plans. These are art studies, not canon assets."""
import json
import math
from pathlib import Path

SOURCE_REF = "3cd59f2c3081f55d683bb425ab02cc6b9ef15544"
FIVE_SOURCE_REF = "5a32aab2b50e450d067b7ce37c486d222b4141d4"
PALETTE = {1: "C50812", 2: "F08B16", 3: "F6D52B", 4: "65B742", 5: "21ABCA",
           6: "8651AB", 7: "9C66C5", 8: "D94C8B", 9: "A6ADB4", 10: "F4F5EE"}
RAINBOW = ["D82E43", "EF902D", "F7D63C", "70BC50", "44B8CE", "4377C4", "9464B6"]
INDIVIDUAL = set(range(1, 51)) | {54, 55, 56, 60, 63, 64, 70, 72, 80, 81, 90, 100}
PUBLISHED_COMPOSITIONS = {88: [80, 8], 98: [90, 8], 99: [90, 9]}
PROPOSED_COMPOSITIONS = {
    n: [n // 10 * 10, n % 10]
    for n in range(1,101) if n not in INDIVIDUAL and n not in PUBLISHED_COMPOSITIONS
}
COMPOSITIONS = {**PUBLISHED_COMPOSITIONS, **PROPOSED_COMPOSITIONS}


def layout(number):
    """Every returned cell represents exactly one unit, including a cube's rear cells."""
    if number == 27:
        cells = [(x, y, z) for z in range(3) for y in range(3) for x in range(3)]
        return [(x-1, y-1, z) for x, y, z in cells]
    if number in (15, 45, 55):
        side = {15: 5, 45: 9, 55: 10}[number]
        return [(x-(side-1)/2, 0, z) for x in range(side) for z in range(x+1)]
    widths = {1: 1, 2: 1, 3: 1, 4: 2, 5: 1, 6: 2, 7: 1, 8: 2, 9: 3, 10: 2}
    width = widths.get(number)
    if width is None:
        divisors = [x for x in range(2, math.isqrt(number)+1) if number % x == 0]
        width = max(divisors) if divisors else max(2, math.isqrt(number))
    return [(i % width - (width-1)/2, 0, i // width) for i in range(number)]


def cell_color(number, index):
    if number == 7:
        return RAINBOW[index % 7]
    if number <= 10:
        return PALETTE[number]
    if number == 100:
        # A clear hundred-square with subtly varied red rows, one central eye.
        return "C92F3D" if (index//10) % 2 == 0 else "DD4953"
    tens, ones = divmod(number, 10)
    if index >= tens * 10 and ones:
        return PALETTE[ones]
    family = tens if tens < 10 else 1
    if family == 1:
        return "F4EFE7"
    if family == 7:
        return RAINBOW[(index//10) % 7]
    return PALETTE[family]


def describe(number):
    cells = layout(number)
    units = [{"id": i, "x": x, "y": y, "z": z, "color": cell_color(number, i)} for i, (x,y,z) in enumerate(cells)]
    if number in COMPOSITIONS:
        a,b = COMPOSITIONS[number]
        a_cells,b_cells = layout(a),layout(b)
        aw = max(x for x,y,z in a_cells)-min(x for x,y,z in a_cells)+1
        bw = max(x for x,y,z in b_cells)-min(x for x,y,z in b_cells)+1
        units = []
        for component,(partner,partner_cells,offset) in enumerate([(a,a_cells,-(bw+.8)/2),(b,b_cells,(aw+.8)/2)]):
            for i,(x,y,z) in enumerate(partner_cells):
                units.append({"id":len(units),"x":x+offset,"y":y,"z":z,"color":cell_color(partner,i),"component":component,"partner":partner})
    status = "individual_reference" if number in INDIVIDUAL else "composition_reference" if number in PUBLISHED_COMPOSITIONS else "math_only"
    return {
        "number": number,
        "reference_status": status,
        "art_status": "authored_studio_reimport" if number <= 3 else "authored_studio_pending_review" if number == 5 else "procedural_art_study",
        "source_ref": SOURCE_REF,
        "art_source_ref": FIVE_SOURCE_REF if number == 5 else SOURCE_REF,
        "portrait": f"portraits/{number:03d}.png",
        "components": COMPOSITIONS.get(number, [number]),
        "units": units,
        "composition_status": "publisher_illustrated" if number in PUBLISHED_COMPOSITIONS else "proposed_arithmetic_pair" if number in PROPOSED_COMPOSITIONS else None,
        "five_partner_art": "prior_procedural_study; authored Five is primary 005 only" if number in COMPOSITIONS and 5 in COMPOSITIONS[number] else None,
        "note": "Re-import of owner-selected studio face; gameplay/device approval remains open." if number <= 3 else
                "Re-import of Five Study01 from the later Mac revision. Owner likeness, motion and device review are pending. Composite Five partners retain the prior procedural study in this edition." if number == 5 else
                "Separate partner bodies preserve the published sum; constituent likeness is an authored approximation." if number in PUBLISHED_COMPOSITIONS else
                "Count-correct authored interpretation. The source ledger establishes a character, not this specific 3D likeness." if number in INDIVIDUAL else
                "Proposed decades-plus-ones pair of individually referenced partners. This pairing/pose is study direction, not a verified individual design or publisher illustration."
    }


if __name__ == "__main__":
    output = Path(__file__).with_name("designs.json")
    data = [describe(n) for n in range(1, 101)]
    assert all(len(row["units"]) == row["number"] for row in data)
    output.write_text(json.dumps(data, indent=2) + "\n")
    print(output)
