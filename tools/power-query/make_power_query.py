# Makes the query windows of the power buildings for a game without NEON (docs/power-query.md).
#   python make_power_query.py <SimCity_1.dat> <out_dir>
# Reads three Maxis query windows from the game, makes them wider, adds the rows of the company names, jobs and
# pollution, and writes them under the nine IDs of NEON's windows to <out_dir>/CAM_Power_Query.dat, with the texts of
# the rows. The labels of the rows go to one <out_dir>/CAM_Power_Query_Locale_<code>.dat per language (labels.json).
# The same input always gives the same files.
import json, os, re, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'power-graph'))
import dbpf2

UI, UI_GROUP, LTEXT = 0x00000000, 0x96A006B0, 0x2026960B

# Maxis windows (SimCity_1.dat) and the control that the game fills with the last value of each.
PLANT = 0xEA5655E4             # power plant: efficiency, capacities, power used, cost per MWh, funding
WASTE_TO_ENERGY = 0x6A562F56   # the same and the trash incinerated
UTILITY = 0x2A56675C           # monthly maintenance cost only

# The cost in the Maxis utility window is that of landmarks: the handler of the control 0x1049 (0x004C8DB0, source: disasm)
# asks the budget only for the purpose 0xAA59670C. The handler of 0x106C (0x004C9310) adds up all the purposes of the
# building, as NEON's windows of transformers and batteries do.
LANDMARK_COST, MONTHLY_COST = 0x00001049, 0x0000106C

# The IDs are those of NEON's windows (CAMTeam/SC4-Nex-gen-Energy-Operating-System, NEON/0 Core/UI) on purpose: a lot
# names one ID, and NEON's window replaces this one when NEON is installed and loads later.
WINDOWS = {
    0xBB353120: UTILITY,          # high voltage transformers
    0xBB353030: UTILITY,          # medium voltage transformers
    0xBB353020: UTILITY,          # low voltage transformers
    0xBB3530C0: PLANT,            # Base plants
    0xBB353160: PLANT,            # Intermediate plants
    0xBB353090: PLANT,            # Peak plants
    0xBB3531D0: WASTE_TO_ENERGY,
    0xBB353088: PLANT,            # fusion
    0xBB353040: UTILITY,          # batteries
}

# Texts of the rows. The labels are tokens too, because the game reads the text of a caption only in its base group:
# SC4SIM.dll replaces them with the LTEXT of the game's language (src/query/CompanyNameModel.h has the same IDs).
TEXT_GROUP = 0x1F8B8F87
LABEL_IDS = (0xCE63AFA9, 0x08C23FE0, 0x2D2525FB, 0xAAD764FD)  # in the order of labels.json
TEXTS = {
    0xD4B6392C: '#manufacturer_label#',
    0x82404463: '#manufacturer_name#',
    0x3595A589: '#construction_company_label#',
    0xED35B2D2: '#construction_company_name#',
    0xEF21FB9C: '#service_company_label#',
    0xBBF61FDE: '#service_company_name#',
    0x03151404: '#civic_jobs_label#',
    0x6D94E37F: '#jobs_low_wealth# / #jobs_medium_wealth# / #jobs_high_wealth#',
    0x035DD02D: '#pollution_at_center#',
}
# Rows added under the Maxis ones: label, value (None: one text as wide as the window), height.
ROWS = (
    (0x03151404, 0x6D94E37F, 18),
    (0x035DD02D, None, 18),
    (0xD4B6392C, 0x82404463, 18),
    (0x3595A589, 0xED35B2D2, 18),
    (0xEF21FB9C, 0xBBF61FDE, 18),
)

WIDER = 92               # the Maxis windows are 292 pixels wide: too narrow for a company name
LABEL_LEFT = 12          # left edge of every Maxis label
LABEL_WIDTH = 140        # of the new labels: a company name needs more than the 82 pixels of the Maxis values
TALL_BACKGROUND = '{46a006b0,1441622a}'   # Maxis background of the plant window, for the short utility window

AREA = re.compile(r'area=\((-?\d+),(-?\d+),(-?\d+),(-?\d+)\)')


def area(line):
    return [int(v) for v in AREA.search(line).groups()]


def set_area(line, values):
    return AREA.sub('area=(%d,%d,%d,%d)' % tuple(values), line, count=1)


def is_label(line):
    return 'clsid=GZWinText ' in line and 'captionres=' in line and area(line)[0] == LABEL_LEFT


def is_value(line):
    return 'clsid=GZWinText ' in line and 'align=righttop' in line


def text_control(model, values, instance):
    """A copy of the Maxis control `model`, not filled by the game, that shows the text `instance`."""
    line = re.sub(r' id=0x[0-9a-fA-F]+', '', model)
    line = re.sub(r' caption="[^"]*"', '', line)
    line = re.sub(r' captionres=\{[^}]*\}', '', line)
    line = set_area(line, values)
    caption = ' caption="%s" captionres={%08x,%08x}' % (TEXTS[instance], TEXT_GROUP, instance)
    return re.sub(r'( fillcolor=\([^)]*\))', lambda m: m.group(1) + caption, line, count=1)


def make_window(text):
    """The text of a Maxis query window, wider and with ROWS."""
    lines = text.split('\r\n')
    controls = [n for n, line in enumerate(lines) if '<LEGACY' in line]
    root, panel = controls[:2]
    labels = [n for n in controls if is_label(lines[n])]
    values = [n for n in controls if is_value(lines[n])]
    buttons = [n for n in controls if 'clsid=GZWinBtn ' in lines[n]]
    if not labels or not values or len(buttons) != 1:
        raise ValueError('not a Maxis query window')
    label_model, value_model = lines[labels[-1]], lines[values[-1]]
    bottom = max(area(lines[n])[3] for n in labels + values)
    taller = sum(row[2] for row in ROWS)

    for n in controls:
        a = area(lines[n])
        if n in (root, panel):
            a[2] += WIDER; a[3] += taller
            lines[n] = re.sub(r'image=\{[^}]*\}', 'image=' + TALL_BACKGROUND, lines[n])
        elif 'clsid=GZWinTextEdit ' in lines[n]:
            a[2] += WIDER                      # the name of the building
        elif n in buttons:
            a = [a[0] + WIDER, a[1] + taller, a[2] + WIDER, a[3] + taller]
        elif n not in labels:
            a[0] += WIDER; a[2] += WIDER       # values, efficiency bar, funding slider
        lines[n] = set_area(lines[n], a)

    right = area(value_model)[2] + WIDER
    rows, top = [], bottom
    for label, value, height in ROWS:
        if value is None:
            rows.append(text_control(label_model, (LABEL_LEFT, top, right, top + height), label))
        else:
            rows.append(text_control(label_model, (LABEL_LEFT, top, LABEL_LEFT + LABEL_WIDTH, top + height), label))
            rows.append(text_control(value_model, (LABEL_LEFT + LABEL_WIDTH, top, right, top + height), value))
        top += height
    at = max(labels + values) + 1
    return '\r\n'.join(lines[:at] + rows + lines[at:])


def utility_window(text):
    """The Maxis utility window with the cost of any building."""
    old, new = (' id=0x%08x ' % i for i in (LANDMARK_COST, MONTHLY_COST))
    if text.count(old) != 1:
        raise ValueError('not the Maxis utility window')
    return make_window(text.replace(old, new))


def ltext(text):
    return struct.pack('<HH', len(text.encode('utf-16-le')) // 2, 0x1000) + text.encode('utf-16-le')


def entry(t, g, i, data):
    return dict(t=t, g=g, i=i, data=data)


def build(maxis):
    """{file name: entries}, from the Maxis windows {instance: text}."""
    files = {'CAM_Power_Query.dat':
             [entry(UI, UI_GROUP, i, (utility_window if source == UTILITY else make_window)(maxis[source])
                    .encode('latin-1')) for i, source in WINDOWS.items()]
             + [entry(LTEXT, TEXT_GROUP, i, ltext(text)) for i, text in TEXTS.items()]}
    with open(os.path.join(HERE, 'labels.json'), encoding='utf-8') as f:
        languages = json.load(f)['languages']
    for code, (offset, *labels) in languages.items():
        files['CAM_Power_Query_Locale_%s.dat' % code] = [
            entry(LTEXT, TEXT_GROUP + int(offset, 16), i, ltext(text)) for i, text in zip(LABEL_IDS, labels, strict=True)]
    return files


def main():
    if len(sys.argv) != 3:
        raise SystemExit('usage: python make_power_query.py <SimCity_1.dat> <out_dir>')
    source, out_dir = sys.argv[1:]
    _, entries = dbpf2.read(source)
    maxis = {e['i']: e['data'].decode('latin-1') for e in entries if (e['t'], e['g']) == (UI, UI_GROUP)}
    missing = sorted(set(WINDOWS.values()) - set(maxis))
    if missing:
        raise SystemExit('Maxis windows not found in %s: %s' % (source, ', '.join('%08X' % i for i in missing)))
    os.makedirs(out_dir, exist_ok=True)
    for name, entries in build(maxis).items():
        path = os.path.join(out_dir, name)
        dbpf2.write(path, entries)
        # Round trip: what the game reads is what was asked.
        if [(e['t'], e['g'], e['i'], e['data']) for e in dbpf2.read(path)[1]] != \
           [(e['t'], e['g'], e['i'], e['data']) for e in entries]:
            raise SystemExit('%s: the file read back is different' % name)
        print('%s: %d entries' % (name, len(entries)))


if __name__ == '__main__':
    main()
