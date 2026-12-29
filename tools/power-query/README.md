# Power query windows

`make_power_query.py` makes the query windows of the power buildings described in
[`docs/power-query.md`](../../docs/power-query.md), from the Maxis windows of the game. From the repository root:

```sh
python tools/power-query/make_power_query.py <SimCity_1.dat> <out_dir>
python tools/power-query/test_make_power_query.py    # tests, without the game
```

Needs Python 3.10 or later. It writes:

- `CAM_Power_Query.dat`: 9 windows and their 9 texts;
- `CAM_Power_Query_Locale_<code>.dat`, one per language: the 4 labels. Install all of them together.

`labels.json` has the labels in every language. English is the source; **all the others are machine translations**: native
speakers are welcome to correct them. Hebrew, Arabic (right to left) and Hindi (complex shaping) may not display
correctly in the game.
