# Changing spans

The selection is fixed before running a solver or reading its timing. A trace is admissible when the y values strictly increase, each half-open span is legal and every adjacent record has a different pair of horizontal endpoints. Movement of exactly one endpoint is enough. Nonadjacent spans may recur. No line is duplicated to reach a length target.

Use all eleven streams, each with 3,072 records, at all three fees 3, 12 and 256. Input generation is independent of the fee. Every file holds one independent problem in the four-column replay format. The initial integer is a frame ID. The three random streams use distinct fixed 32-bit xorshift states. No outlier deletion or substitution of inputs is allowed in the primary comparison.

| Stream | Prescribed behavior |
| --- | --- |
| shuttle | A horizontal band reverses direction and switches among four scroll widths and rates. |
| iris | A centered interval expands and contracts one edge at a time. |
| ledges | Reversing terraces with a small changing edge, regular steps and irregular empty-row gaps. |
| drift | Curved increasing offset with nondecreasing right edge. Width grows slowly with a ripple. |
| field | Independent uniform positions and geometrically distributed widths truncated at 11. Seed 0x9425d1c7. |
| walk | A narrow correlated random walk. Independent nonzero horizontal steps, jittering widths. Seed 0x37b804e1. |
| docks | Two distant columns. Rare jumps, occasional wide rows and vertical gaps. Seed 0xab60f32d. |
| teeth | Two nested spans, alternating which endpoint retracts. The merged envelope settles rapidly without adjacent duplicate inputs. |
| taper | A gradually narrowing envelope with alternating shaved edges and large disjoint resets each 128 rows. |
| ties | Disjoint row pairs whose two-row excess areas cycle through 3, 12 and 256. Other pairs at each fee fall above or below the threshold. |
| remote | Alternating coordinate extremes with large y gaps to exercise wide intermediate areas. |

Check full agreement with a direct dynamic program on both cost and ordered predecessor reconstruction before any measurements. Keep every disagreement in the report. Compare the same predeclared set for all methods. Report results separately by fee and by stream with equal input counts. If using an aggregate speed ratio, divide summed per-stream medians within each fee. Separate the gap cases from the contiguous cases in any discussion of causes. A speed regression on an individual stream must remain visible.

## Archived demonstrations

Use the entire remaining suffix from each of the three different-project clips in the public replay manifest. A clip contributes no suffix if it was already exhausted. Confirm each archived prefix digest before using any later pair. Compare exact composited RGBA pixels, taking the tight horizontal span of every changed row. Use all transitions beyond the archived prefix ending at the last frame, with no looping or filtering by duration.

Within a single transition, join two successive changed rows iff y increases by one and the horizontal spans differ. Take every maximal chain of at least two rows. An isolated row has no qualifying edge and is omitted. Never join different chains, transitions or clips. Retain original row coordinates. The first integer in a file identifies the chain, and an accompanying map preserves its source frame number and row range. Run each chain as a separate problem with a clean initial state. Report this sample separately from the synthetic matrix, under the same three fees. These are selected subproblems, not the full frame updates. Their boundaries may remove cuts that would have been attractive globally. Sharing projects with the existing sample limits generalization even though the transitions do not overlap.
