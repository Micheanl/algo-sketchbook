# Second full-frame holdout

One public GIF per project. Two terminal interfaces, a desktop command sample and a mobile platform switcher form this second sample. All four repositories are distinct from the first holdout and every earlier trace. The source list was locked before pixel differencing. No solver was run during collection.

| Trace | Demo in context | GIF | Project license | Pairs | Empty | Changed rows |
| --- | --- | --- | --- | ---: | ---: | ---: |
| docker | [LazyDocker dashboard](https://github.com/jesseduffield/lazydocker/blob/596fd59df6b088bb1e38c5bb08cd4fbf28b3ebfb/README.md) | [Source](https://github.com/jesseduffield/lazydocker/blob/596fd59df6b088bb1e38c5bb08cd4fbf28b3ebfb/docs/resources/demo3.gif) | [MIT](https://github.com/jesseduffield/lazydocker/blob/596fd59df6b088bb1e38c5bb08cd4fbf28b3ebfb/LICENSE) | 142 | 0 | 69,346 |
| chat | [Bubble Tea chat](https://github.com/charmbracelet/bubbletea/blob/5fa601554ac54b88b389c6a313866229d1f07bac/examples/chat/README.md) | [Source](https://github.com/charmbracelet/bubbletea/blob/5fa601554ac54b88b389c6a313866229d1f07bac/examples/chat/chat.gif) | [MIT](https://github.com/charmbracelet/bubbletea/blob/5fa601554ac54b88b389c6a313866229d1f07bac/LICENSE) | 193 | 160 | 1,266 |
| commands | [Avalonia commands](https://github.com/AvaloniaUI/Avalonia.Samples/blob/662a89ff168d6167e75c9fb516e036ae970c40f9/src/Avalonia.Samples/MVVM/CommandSample/README.adoc) | [Source](https://github.com/AvaloniaUI/Avalonia.Samples/blob/662a89ff168d6167e75c9fb516e036ae970c40f9/src/Avalonia.Samples/MVVM/CommandSample/_docs/command_sample_result.gif) | [MIT](https://github.com/AvaloniaUI/Avalonia.Samples/blob/662a89ff168d6167e75c9fb516e036ae970c40f9/LICENSE) | 401 | 245 | 5,442 |
| platform | [Flutter platform design](https://github.com/flutter/samples/blob/6e54d9000b5d39be3e29c4938a248da570579347/platform_design/README.md) | [Source](https://github.com/flutter/samples/blob/6e54d9000b5d39be3e29c4938a248da570579347/platform_design/adaptive-overview.gif) | [BSD-3-Clause and notices](https://github.com/flutter/samples/blob/6e54d9000b5d39be3e29c4938a248da570579347/LICENSE) | 443 | 5 | 195,209 |
| Total | | | | 1,179 | 410 | 271,263 |

Each GIF was decoded once from frame zero through the final frame, without looping or skipping by delay. Pair i compares frames i - 1 and i on the complete composited RGBA canvas. Each changed row has one line in [frames.zip](frames.zip), written as `pair y left right`. The interval starts at the first changed pixel and ends one past the last. Unchanged rows leave gaps in y. The original pair IDs are preserved. Pairs with no changed pixels have no lines and are listed in `empty_pairs` in [sources.json](sources.json).

The clips are project demos selected for variety. Full frame means the full recorded canvas. It may show a single widget. Colors, frame rates and cropping are those of the upstream GIFs. The traces cannot estimate the distribution of live desktop traffic.

[selection.json](selection.json) pins the commits, download URLs and source digests. The manifest adds canvas sizes, coverage and trace digests. Only numeric traces are archived. License links identify each project's license file at the pinned revision.

From this directory, `python3 rebuild.py` verifies the archive offline with the standard library. To reconstruct the traces with Pillow 12.3.0 and network access, run `python3 rebuild.py --rebuild /tmp/full-frames-replication`. The script checks every GIF digest, re-extracts the intervals and compares the result byte for byte with the archive.
