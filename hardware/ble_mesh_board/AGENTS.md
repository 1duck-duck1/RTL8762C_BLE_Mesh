<!-- trace-cli guide: begin -->
# Using Trace from a coding agent

Trace designs circuit boards with AI. `trace-cli` drives it from a terminal: the same agent,
tools and account as the Trace desktop app, plus free local checks and outputs.

## The project
- A Trace project is a folder with `NAME.kicad_pro`, the schematic `NAME.trace_sch` (more
  sheets are other `.trace_sch` files) and the board `NAME.trace_pcb`.
- The `.xo` and `.cache` files beside them belong to the design: never edit, move or delete
  them, and never create `.kicad_sch` / `.kicad_pcb` copies.
- Run `trace-cli` from the project folder, or pass `--project PATH` (a folder, a
  `.kicad_pro`, or a design file).

## Change the design through Trace's agent
Trace's agent knows the file formats, the part libraries, placement and routing. Ask it
rather than editing `.trace_*` text yourself:

    trace-cli chat -m "Add a 3.3 V LDO after the USB input, 1 A" --format json

- `--format json` prints one JSON event per line; the last line is
  `{"t":"result","status":"success"|"error"|"stopped","response":"...","conversation_id":"..."}`.
- Continue the same conversation with `--conversation <conversation_id>`.
- `--mode ask` only reads and answers; `--mode plan` plans first; `agent` (default) edits.
- `--model gpt-astra|gpt-sol|genie-2-flash|genie-2` picks the model.
- Questions Trace asks are answered with its recommended option when nobody is at the
  keyboard; pass `--auto-approve` only when the user said generated parts may be installed
  without review.
- Paid runs (the advanced layout engine) never start from a script unless the user allows
  it (`--allow-spend --max-minutes N`); ask them first. The free basic router also waits for
  a person's go-ahead; `--allow-route` gives it when the user has agreed.

## Free, local commands
Each finds the project, runs on this computer and costs nothing. Add `--json` for one JSON
document: `{"ok", "command", "project", "errors", "findings", "lines", "data"}` -- `findings`
is the problems in words, ready to act on; `data` is the tool's own report.

| Command | Does |
|---|---|
| `trace-cli project --json` | The project's files |
| `trace-cli check --json` | ERC and DRC (add `--exit-code-violations` to exit 5 on errors) |
| `trace-cli erc --json` / `trace-cli drc --json` | One check (`--all` lists every finding) |
| `trace-cli update-pcb` | Update the board from the schematic |
| `trace-cli refill`, `finish`, `repair`, `annotate` | Board and schematic fixes |
| `trace-cli prep`, `score`, `metrics` | Layout readiness and quality |
| `trace-cli export gerbers|drill|pos|bom|netlist|pdf|svg|step|glb|ipc2581|odb` | Outputs (`--out DIR`) |
| `trace-cli fab` | Gerbers + drill + positions + BOM, zipped, in `fabrication/` |

Exit codes: 0 done, 1 bad arguments, 2 the command could not run, 3 no project or file,
5 errors found (with `--exit-code-violations`).

## A good loop
1. `trace-cli project --json` and `trace-cli check --json` to see where things stand.
2. `trace-cli chat -m "Fix these: <findings>" --format json` to have Trace fix them.
3. `trace-cli check --json` again; repeat until clean.
4. `trace-cli fab` for the fabrication package.

## Signing in
`trace-cli auth status --json` says who is signed in. A person signs in once with
`trace-cli auth login`; CI and agents can set `TRACE_TOKEN` to an access token from the
Trace dashboard instead.
<!-- trace-cli guide: end -->


## RTL8762C Mesh board notes

- The wireless module is ITON RB8762-35A1, based on RTL8762CMF. Use `../../docs/datasheets/RB8762-35A1_datasheet_v1.0_20241231.pdf` for pin mapping, footprint, and antenna placement.
- Keep `VDD_BAT` and `VDDIO` within 1.8?3.3 V, with `VDDIO` no higher than `VDD_BAT`.
- Preserve the module defaults needed at boot. In particular, P0_3 is a boot strap and requires a pull-up for normal operation. Keep P1_0/P1_1 available for SWD and P3_0/P3_1 available for the default HCI UART unless a documented pin-mux plan replaces them.
- Follow the module vendor's recommended footprint and antenna clearance. Keep copper, routing, and nearby metal out of the antenna region as required by the datasheet.
- Treat the external function boards as separate low-voltage modules. Do not drive relays, LED loads, or other high-current loads directly from module GPIO. Keep mains power design on a separate board with its own isolation and safety review.
- The board's supply input and expansion connector pinout remain design decisions. Record the selected voltage/current budget in the schematic and project notes before finalizing the power circuit.
- The current `.trace_sch` and `.trace_pcb` files are the Trace/MCP working design. The paired `.kicad_sch` and `.kicad_pcb` are the original KiCad skeletons. Do not edit both sets in parallel. Export the Trace design to KiCad when a KiCad handoff or review copy is needed.
- Treat the Realtek Mesh SDK guide in `../../docs/mesh_docs` as a 2019 reference. Confirm the exact SDK build, Mesh features, and provisioning compatibility for the supplied module before making interoperability claims.
- After schematic or board edits, run Trace ERC/DRC and review all findings against the module datasheet before fabrication outputs are considered ready.

