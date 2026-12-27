# Replay inputs

The [original four prefixes](../frames.md) were used during tuning. The planner and benchmark were frozen in [9d66d59](https://github.com/Micheanl/algo-sketchbook/tree/9d66d594bbe5dbe3ffd3f5a3340a71bcccc56b8c) before timing the following seven inputs.

| File stem | Source | Frame pairs | Empty | Timed | Changed rows |
| --- | --- | ---: | ---: | ---: | ---: |
| launcher_tail | [PowerToys](https://github.com/microsoft/PowerToys/blob/bc4e1883ba70751c937d0da3dc10166436ded72b/doc/devdocs/modules/launcher/plugins/system.md) | 249 | 205 | 44 | 1,828 |
| sidebar_tail | [Flameshot](https://github.com/flameshot-org/flameshot/blob/36a6cd27128ac23fdc58b96e7172e460b9682b82/docs/ReleaseNotes_0.8.md#sidebar) | 62 | 12 | 50 | 6,157 |
| suggestions_tail | [Windows Terminal prototype](https://github.com/microsoft/terminal/blob/105bb39c99541ebe0e3a52ba4e8815b6d2bac2b9/doc/specs/%231595%20-%20Suggestions%20UI/Suggestions-UI.md) | 148 | 63 | 85 | 8,112 |
| terminal_tail | [asciinema](https://github.com/asciinema/agg/blob/b27111e78b17e7c6eb4f7af89fecef25e3fa6841/README.md) | 131 | 0 | 131 | 32,907 |
| artboards | [Penpot](https://github.com/penpot/penpot/blob/e5613dd5bbf72645c6eae7a45cc6e086578217f4/docs/img/artboards-creation.gif) | 64 | 29 | 35 | 5,473 |
| grid | [virtua](https://github.com/inokawa/virtua/blob/8e49ea10ed28ba8dd1b0f66a8746d97758842b86/README.md) | 64 | 1 | 63 | 15,886 |
| sections | [JupyterLab](https://github.com/jupyterlab/jupyterlab/blob/88e8203f85997960fa3f6f0a20b7eb7e6921bf49/CHANGELOG.md) | 60 | 0 | 60 | 2,542 |

The four tails start at pair 65, comparing frame 64 with frame 65, and end at the last frame. They share a boundary image with the tuning data and contain no duplicate transition indices. They are correlated with the earlier frames. For the three additional projects the split uses the first 64 pairs, or all 60 in the shorter JupyterLab recording.

The external sample covers drawing, scrolling and panel reordering. Source selection preceded computing differences. Eligible files were publicly accessible animated demos under 10 MiB from pinned project documentation, examples or assets. Icons, test fixtures, mock illustrations and demos of other software were excluded. This convenience sample does not represent the distribution of real remote desktop sessions.

Each line in [unseen.zip](unseen.zip) is `frame y left right`. The endpoints span all changed pixels on that row, with right excluded. Every channel in the composited RGBA image participates. Empty transitions are listed in [sources.json](sources.json) and take no planning time in the study. Timing ignores frame duration. Palette quantization and dithering can change the intervals.

The [offline benchmark](../../replay.md) needs only the compressed text and manifests. To independently recreate the rows from the upstream GIFs, use `python3 bench/rebuild_unseen.py build/unseen` with Pillow 12.3.0 and network access. Source and output digests are checked. The upstream media are not included in the archive.
