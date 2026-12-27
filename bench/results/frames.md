# Four public UI demonstrations

The inputs are the GIFs referenced in the following project documents, pinned to the revisions in [the extractor](../extract_frames.py).

| Project and source | Size | Frames in file | Nonempty pairs | Empty pairs | Row intervals | Min / median / max rows per nonempty pair |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [PowerToys System Commands](https://github.com/microsoft/PowerToys/blob/bc4e1883ba70751c937d0da3dc10166436ded72b/doc/devdocs/modules/launcher/plugins/system.md) | 699 × 182 | 314 | 8 | 56 | 510 | 20 / 47 / 182 |
| [Flameshot sidebar](https://github.com/flameshot-org/flameshot/blob/36a6cd27128ac23fdc58b96e7172e460b9682b82/docs/ReleaseNotes_0.8.md#sidebar) | 1256 × 656 | 127 | 38 | 26 | 7,816 | 5 / 100.5 / 656 |
| [asciinema agg terminal example](https://github.com/asciinema/agg/blob/b27111e78b17e7c6eb4f7af89fecef25e3fa6841/README.md) | 1529 × 902 | 196 | 64 | 0 | 9,460 | 39 / 39 / 862 |
| [Windows Terminal recent commands prototype](https://github.com/microsoft/terminal/blob/105bb39c99541ebe0e3a52ba4e8815b6d2bac2b9/doc/specs/%231595%20-%20Suggestions%20UI/Suggestions-UI.md) | 1076 × 997 | 213 | 59 | 5 | 3,980 | 19 / 33 / 987 |

Using Python 3 and Pillow 12.3.0, run `python3 bench/extract_frames.py build/traces`. The script fetches the four pinned files from the public GitHub API, checks SHA-256 digests and decodes the first 65 composited frames in each clip. Only text data and metadata are written. The [manifest](frontier/sources.json) records both source and output digests.

Each row of text is `frame y left right`. Frame 1 compares frame 0 with frame 1. Group by file and frame. The columns cover all differences in the row from the first changed pixel through the last, with an exclusive right endpoint. Every RGBA channel participates in the comparison. Each frame pair contributes one independent input. The manifest lists all 87 unchanged pairs omitted from the text files. There are 169 nonempty inputs and 21,766 row intervals across the four clips.

The clips are demonstration artifacts. GIF palette conversion and dithering can affect measured differences. Frame times are ignored. This sample measures neither live network traffic nor graphics driver behavior. The fixed prefixes can overrepresent idle periods and startup activity.
